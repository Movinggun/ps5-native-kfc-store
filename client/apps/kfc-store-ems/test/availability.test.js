"use strict";

const assert = require("node:assert/strict");
const { readFileSync } = require("node:fs");
const { test } = require("node:test");
const vm = require("node:vm");

const source = readFileSync(require.resolve("../full-overlay"), "utf8");
const account = { state: "signed_in", consoleId: "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa" };
const productId = n => "KF0000-KFCB00000_00-" + String(n).padStart(16, "0");
const ready = { state: "ready", queueOpen: true };

// Isolated display data only. No transport, credentials or package files.
function fixture({ script = source, timers = true, size = 1 } = {}) {
  let now = 10000;
  const scheduled = new Map();
  const ui = { Date: { now: () => now }, __kfcStoreAccountStateV1: { ...account } };
  if (timers) {
    ui.setTimeout = (fn, ms) => { scheduled.set(fn, now + ms); return fn; };
    ui.clearTimeout = fn => scheduled.delete(fn);
  }
  vm.runInNewContext(script, ui);
  const products = Array.from({ length: size }, (_, index) => ({
    id: productId(index), name: "Example " + index, packageKind: "base",
    media: { images: [{ url: "https://example.invalid/cover.png", type: "GAMEHUB_COVER_ART" }] }
  }));
  const catalog = { categoryResponse: { products, totalNumProducts: size, offset: 0,
    categoryId: "bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbbb" } };
  function render(state) {
    ui.__kfcStoreInstallStateV1 = state;
    const { views, confirmationViews } = ui.KfcFullOverlay.buildDetailViews(catalog);
    return products.map((_, index) => {
      const child = (page, name) => page.children.find(c => c.name === "KFC " + name);
      const detail = role => child(views[index], role);
      const progress = role => child(confirmationViews[index], "confirmation-" + role).attributes;
      return { button: detail("install-cta"), browse: detail("browse-packages"),
        message: detail("account-status-1").attributes,
        account: detail("account-status-0").attributes, heading: progress("status"),
        description: progress("detail"), hint: progress("hint") };
    });
  }
  return { ui, catalog, products, scheduled, render, advance(ms) {
    now += ms;
    for (const [fn, when] of scheduled) {
      if (when <= now) { scheduled.delete(fn); fn(); }
    }
  } };
}

function inert(page) {
  assert.equal(page.button.attributes.isFocusable, false);
  assert.equal(page.button.attributes.isButton, false);
  assert.equal(page.button.attributes.link, undefined);
  assert.equal(page.button.telemetryData.interactLink, undefined);
}

test("one deadline covers all titles and pages without granting access", () => {
  const f = fixture({ size: 46 });
  const pages = f.render({ state: "checking_availability" });
  assert.equal(f.scheduled.size, 1);
  f.advance(1999);
  for (const page of pages) {
    assert.equal(page.button.attributes.text, "Checking availability");
    assert.match(page.message.text, /console to confirm/);
    assert.equal(page.message.text, page.description.text);
    assert.doesNotMatch(page.hint.text, /installation continues/);
    inert(page);
  }
  f.advance(1);
  assert.equal(f.scheduled.size, 0);
  for (const page of pages) {
    assert.equal(page.button.attributes.text, "Console pending");
    assert.equal(page.heading.text, "Console pending");
    inert(page);
  }
  const [fresh] = f.render(ready);
  assert.equal(fresh.button.attributes.text, "Install");
  assert.equal(fresh.button.attributes.isButton, true);
  const [old] = f.render({ ...ready, untilMs: 11999 });
  inert(old);
  assert.match(old.message.text, /expired/);
});

test("changing wait stages or receiving a late update invalidates the old deadline", () => {
  const f = fixture();
  const [first] = f.render(undefined);
  const [oldTimer] = f.scheduled.keys();
  f.advance(1600);
  const [queue] = f.render({ state: "ready" });
  oldTimer();
  assert.equal(first.heading.text, "Checking availability");
  assert.equal(f.scheduled.size, 1);
  f.advance(400);
  assert.equal(queue.heading.text, "Checking availability");
  f.advance(1600);
  assert.equal(queue.heading.text, "Queue pending");
  inert(queue);
  const [closed] = f.render({ ...ready, queueOpen: false });
  inert(closed);
  assert.match(closed.message.text, /not accepting/);
  assert.doesNotMatch(closed.message.text, /denied/i);
  const [next] = f.render(undefined);
  f.render(ready);
  assert.equal(f.scheduled.size, 0);
  f.advance(4000);
  assert.equal(next.heading.text, "Checking availability");
});

test("a delayed check preserves item-specific queue state without offering a retry", () => {
  const f = fixture({ size: 3 });
  for (const [pendingPhase, expected] of [["unconfirmed", "Queue status unconfirmed"],
    ["checking", "Checking queue status"], ["submitting", "Adding to queue"]]) {
    const pages = f.render({ state: "checking_availability", pendingKind: "queue",
      pendingProductId: productId(0), pendingPhase,
      queue: [{ productId: productId(1), position: 1 }] });
    f.advance(2000);
    assert.equal(pages[0].button.attributes.text, expected);
    assert.equal(pages[0].heading.text, expected);
    assert.equal(pages[1].button.attributes.text, "Queued #1");
    assert.equal(pages[1].heading.text, "Queued #1");
    assert.equal(pages[2].heading.text, "Console pending");
    for (const page of pages) {
      inert(page);
      assert.equal(page.browse.attributes.isFocusable, true);
      assert.doesNotMatch(page.hint.text, /installation continues/);
    }
  }
});

test("account and session changes discard wait state", () => {
  const f = fixture();
  f.render(null);
  f.advance(2000);
  f.ui.__kfcStoreAccountStateV1.consoleId = "cccccccc-cccc-cccc-cccc-cccccccccccc";
  assert.equal(f.render(null)[0].heading.text, "Checking availability");
  f.ui.__kfcStoreAccountStateV1.state = "pending";
  const [pending] = f.render(ready);
  assert.match(pending.account.text, /admin/);
  assert.equal(pending.button, undefined);
  assert.equal(f.scheduled.size, 0);
  f.ui.__kfcStoreAccountStateV1.state = "signed_in";
  f.render(undefined);
  f.ui.KfcFullOverlay.uninstall();
  assert.equal(f.scheduled.size, 0);
  f.advance(5000);
  assert.equal(f.render(undefined)[0].heading.text, "Checking availability");
});

test("a speculative redraw and an unrelated rejected title cannot reset a visible wait", () => {
  for (const rejected of [0, 1]) {
    const f = fixture({ size: 2 });
    const status = { state: "ready", rejectedProductId: productId(rejected) };
    const visible = f.render(status)[1 - rejected];
    Object.freeze(visible.heading);
    f.advance(1500);
    const replacement = f.render({ ...status })[1 - rejected];
    f.advance(500);
    for (const page of [visible, replacement]) {
      inert(page);
      assert.equal(page.heading.text, "Queue pending");
      assert.equal(JSON.parse(JSON.stringify(page.button)).attributes.text, "Queue pending");
    }
  }
});

test("expired status and a closed queue take priority over missing information", () => {
  const f = fixture();
  f.ui.__kfcStoreRuntimeFamilyActionCandidateV1 = true;
  for (const flags of [{}, { queueOpen: true }]) {
    const [expired] = f.render({ state: "ready", untilMs: 9999, ...flags });
    inert(expired);
    assert.match(expired.message.text, /expired/);
  }
  const [closed] = f.render({ state: "armed", untilMs: 20000, queueOpen: false });
  assert.match(closed.description.text, /not accepting/);
  inert(closed);
  assert.equal(f.scheduled.size, 0);
  const [waiting] = f.render(ready);
  f.advance(2000);
  assert.equal(waiting.heading.text, "Controls pending");
  inert(waiting);
});

test("scheduling failure and repeated pending snapshots do not restart the deadline", () => {
  const f = fixture();
  f.ui.setTimeout = () => { throw new Error("timer unavailable"); };
  const status = { state: "checking_availability", untilMs: 0 };
  f.render(status);
  f.advance(2100);
  const [page] = f.render({ ...status });
  assert.equal(page.heading.text, "Console pending");
  inert(page);
});

test("a timer-free display recalculates on refresh and tolerates clock rollback", () => {
  const f = fixture({ timers: false });
  f.render(undefined);
  f.advance(2010);
  assert.equal(f.render(undefined)[0].heading.text, "No install status");
  f.advance(-5000);
  assert.equal(f.render(undefined)[0].heading.text, "Checking availability");
});

test("only confirmed in-progress states claim installation is continuing", () => {
  const f = fixture();
  for (const state of ["accepted", "transferring", "finalizing", "completed", "checking",
    "submitting", "uncertain", "unavailable", "failed", "ready"]) {
    const [page] = f.render({ state, productId: productId(0), queueOpen: true });
    assert.equal(page.hint.text.includes("installation continues"),
      ["accepted", "transferring", "finalizing"].includes(state), state);
  }
});

test("the offline ES5 display preserves the same deadline and recovers", async () => {
  const { compileRuntime } = require("../build-runtime");
  const f = fixture({ script: await compileRuntime() });
  const [page] = f.render(undefined);
  f.advance(2000);
  assert.equal(page.heading.text, "No install status");
  inert(page);
  assert.equal(f.render(ready)[0].button.attributes.text, "Install");
});

test("committed Store cache stays fast while late catalog pages and details remain available", () => {
  const { ui, catalog } = fixture({ size: 250 });
  ui.__kfcStoreEnableV2VisualTrialV1 = true;
  catalog.nativeStoreLayoutV2 = { version: 2, tabs: [{
    id: "browse", label: "Browse", visible: true,
    sections: [{ id: "all", type: "grid", title: "All packages",
      headline: "", summary: "", visible: true,
      layout: { width: "full", height: "standard", columns: 4 },
      featuredProductId: "", artworkMode: "auto", pool: "all",
      pinnedProductIds: [], excludedProductIds: [], includeNew: true,
      limit: null }]
  }] };
  const overlay = ui.KfcFullOverlay;
  const stock = { id: "cccccccc-cccc-cccc-cccc-cccccccccccc",
    navTree: { id: "dddddddd-dddd-dddd-dddd-dddddddddddd",
      name: "Store", slug: "store", type: "REGULAR", items: [] },
    views: [] };
  ui.__kfcStoreFetchAdapterV1 = {
    syntheticCategoryPage: (id, offset, limit) =>
      id === catalog.categoryResponse.categoryId && offset === 0 &&
      limit === 1000 ? catalog.categoryResponse : null,
    nativeStoreLayoutV2: () => catalog.nativeStoreLayoutV2
  };
  assert.equal(overlay.installDraftFromAdapter(
    catalog.categoryResponse.categoryId), true);
  assert.equal(overlay.status().detailViews, 0);
  assert.equal(overlay.status().confirmationViews, 0);
  assert.equal(overlay.status().active, false);
  assert.equal(overlay.hasCommittedUtilityViews(), false);
  const first = overlay.overlayExperience(stock);
  assert.ok(first);
  assert.equal(overlay.status().detailViews, 250);
  assert.equal(overlay.status().confirmationViews, 250);
  assert.equal(overlay.status().active, false);
  assert.equal(overlay.hasCommittedUtilityViews(), false);
  assert.equal(overlay.confirmNavigationInExperience(first), true);
  assert.equal(overlay.confirmViewsInExperience(first), true);
  assert.equal(overlay.hasCommittedUtilityViews(), true);

  const allId = overlay.syntheticUuid("all", "v2-category");
  assert.equal(overlay.categoryPage(allId, 0, 20).products.length, 20);
  assert.equal(overlay.categoryPage(allId, 240, 20).products[9].id,
    productId(249));
  assert.equal(overlay.categoryPage(allId, 250, 20).products.length, 0);
  assert.ok(overlay.categoryDefaultView(first.id, allId));
  assert.equal(overlay.accountActionCategoryDetailView(allId), null);
  const rowId = overlay.syntheticUuid("browse/all", "v2-row-view");
  assert.strictEqual(overlay.syntheticView(first.id, rowId),
    first.views.find(view => view.id === rowId));
  const loginId = overlay.loginActionCategoryId(productId(0));
  assert.equal(overlay.categoryPage(loginId, 0, 20).products.length, 0);
  assert.ok(overlay.categoryDefaultView(first.id, loginId));

  const copy = overlay.overlayExperience(first);
  assert.notStrictEqual(copy, first);
  assert.strictEqual(copy.views, first.views);
  assert.strictEqual(copy.navTree, first.navTree);
  assert.equal(overlay.confirmNavigationInExperience(copy), true);
  assert.equal(overlay.confirmViewsInExperience(copy), true);
  assert.equal(overlay.status().active, true);
  assert.equal(overlay.submitSearchQuery("Example 249").total, 1);
  const searchId = overlay.syntheticUuid("example 249", "search-category");
  assert.equal(overlay.categoryPage(searchId, 0, 20).products[0].id,
    productId(249));
  assert.ok(overlay.syntheticView(first.id, overlay.detailViewId(productId(249))));
  assert.ok(overlay.syntheticView(first.id,
    overlay.confirmationViewId(productId(249))));
  overlay.uninstall();
  assert.equal(overlay.installDraft(catalog), true);
  assert.equal(overlay.status().detailViews, 250);
  assert.equal(overlay.status().confirmationViews, 250);
  assert.equal(overlay.hasCommittedUtilityViews(), false);
  overlay.uninstall();
});
