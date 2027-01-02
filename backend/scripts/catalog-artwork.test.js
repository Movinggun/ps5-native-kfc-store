"use strict";

const assert = require("node:assert/strict");
const test = require("node:test");
const { defaultLayout, productsForEditor, previewLayout } =
  require("../src/native-store-layout");
const shape = require("../src/native-store-stock-shape.json");
const planner = require("../src/native-store-overlay-planner");
const { storeProjection, guestStoreProjection, nativeV1Snapshot,
  MAX_NATIVE_EXTENDED_BYTES, FALLBACK_COVER_PATH } = require("../src/store-projection");

const origin = "http://example.test:4178";

function games(count) {
  return Array.from({ length: count }, (_, i) => {
    const id = i.toString(16).padStart(24, "0");
    return { id: "game" + i, title: "A slightly longer example title - " + i,
      platform: "PS5", description: "synthetic ".repeat(35),
      packages: [{ id, type: "base" }],
      coverUrl: "/api/art/" + id + "-cover.png", heroUrl: "/api/art/" + id + "-hero.png" };
  });
}

function checkDisplay(storeSafe, count) {
  const snapshot = nativeV1Snapshot(storeSafe, defaultLayout());
  assert.ok(snapshot);
  assert.equal(snapshot.categoryResponse, snapshot.categoryPages[0]);
  const data = JSON.stringify(snapshot).replace(/[^\x00-\x7f]/g, "123456");
  assert.ok(data.length <= 128 * 1024);
  const { views, confirmationViews } = planner.buildDetailViews(snapshot);
  assert.equal(views.length, count);
  assert.equal(confirmationViews.length, count);
  assert.ok(planner.buildDraftPlan(shape, snapshot).categoryResponses.length);
  return planner.productsFromStoreSafe(snapshot);
}

test("a missing cover on the first or last page does not break a 178-product Store", () => {
  const catalog = games(178);
  const baseline = storeProjection(catalog, origin);
  for (const i of [0, 177]) {
    const original = catalog[i];
    catalog[i] = { ...original, coverUrl: "", heroUrl: "" };
    const result = storeProjection(catalog, origin);
    assert.deepEqual(result.packageSelections, baseline.packageSelections);
    assert.equal(result.storeSafe.categoryPages.length, 9);
    const products = checkDisplay(result.storeSafe, 178);
    assert.equal(products[i].media.images[0].url, origin + FALLBACK_COVER_PATH);
    assert.equal(catalog[i].coverUrl, "");
    catalog[i] = original;
  }
  assert.deepEqual(storeProjection(catalog, origin), baseline);
});

test("compaction preserves the last real image even with no cover or description", () => {
  const catalog = games(178);
  catalog[177].coverUrl = "";
  const { storeSafe } = storeProjection(catalog, origin);
  const original = JSON.stringify(storeSafe);
  const products = checkDisplay(storeSafe, 178);
  // Confirm this exercises the last compaction pass, which normally strips heroes.
  assert.ok(!products[0].media.images.some(image => image.type === "HERO_BANNER"));
  assert.equal(products[177].media.images.length, 1);
  assert.equal(products[177].media.images[0].url, origin + catalog[177].heroUrl);
  assert.equal(JSON.stringify(storeSafe), original);
});

test("extended visual limit keeps all products and pages in a rich 178-package catalog", () => {
  const catalog = games(178).map((game, i) => ({ ...game,
    title: `Catalog edition ${i}: ${"Extended game title ".repeat(4)}`,
    genres: Array.from({ length: 6 }, (_, j) =>
      `Genre ${j} for catalog edition ${i}`),
    coverUrl: game.coverUrl.replace("-cover.png", `-${"cover-art-".repeat(6)}.png`),
    heroUrl: game.heroUrl.replace("-hero.png", `-${"hero-art-".repeat(6)}.png`)
  }));
  const { storeSafe, packageSelections } = storeProjection(catalog, origin);
  const layout = defaultLayout();
  assert.equal(nativeV1Snapshot(storeSafe, layout), null);
  const snapshot = nativeV1Snapshot(storeSafe, layout,
    { maxBytes: MAX_NATIVE_EXTENDED_BYTES });
  assert.ok(snapshot);
  assert.ok(Buffer.byteLength(JSON.stringify(snapshot), "utf8") <=
    MAX_NATIVE_EXTENDED_BYTES);
  assert.equal(snapshot.categoryResponse, snapshot.categoryPages[0]);
  assert.deepEqual(snapshot.categoryPages.map(page => page.offset),
    Array.from({ length: 9 }, (_, i) => i * 20));
  const products = planner.productsFromStoreSafe(snapshot);
  assert.deepEqual(products.map(product => product.id),
    packageSelections.map(selection => selection.storeProductId));
  assert.equal(planner.buildDetailViews(snapshot).views.length, 178);
  assert.ok(planner.buildDraftPlan(shape, snapshot).categoryResponses.length);
});

test("extended visual limit retains base, update and DLC entries from 47 games", () => {
  let nextPackage = 47;
  const catalog = games(47).map((game, i) => ({ ...game,
    title: `Catalog edition ${i}: ${"Extended game title ".repeat(4)}`,
    genres: Array.from({ length: 6 }, (_, j) => `Genre ${j} for edition ${i}`),
    coverUrl: game.coverUrl.replace("-cover.png", `-${"cover-art-".repeat(6)}.png`),
    heroUrl: game.heroUrl.replace("-hero.png", `-${"hero-art-".repeat(6)}.png`),
    packages: [game.packages[0], ...Array.from({ length: i < 37 ? 3 : 2 }, (_, j) => ({
      id: (nextPackage++).toString(16).padStart(24, "0"),
      type: j % 2 ? "dlc" : "update", version: `01.000.${String(j).padStart(3, "0")}`,
      title: `Additional content ${j} for edition ${i}`
    }))]
  }));
  const { storeSafe, packageSelections } = storeProjection(catalog, origin);
  assert.equal(packageSelections.length, 178);
  assert.equal(nativeV1Snapshot(storeSafe, defaultLayout()), null);
  const snapshot = nativeV1Snapshot(storeSafe, defaultLayout(),
    { maxBytes: MAX_NATIVE_EXTENDED_BYTES });
  assert.ok(snapshot);
  const products = planner.productsFromStoreSafe(snapshot);
  assert.deepEqual(products.map(product => product.id),
    packageSelections.map(selection => selection.storeProductId));
  assert.equal(products.filter(product => product.packageKind === "base").length, 47);
  assert.equal(products.filter(product => product.packageKind === "update").length, 84);
  assert.equal(products.filter(product => product.packageKind === "dlc").length, 47);
  assert.equal(planner.buildDetailViews(snapshot).views.length, 178);
});

test("large catalog keeps landing strands short and View all reaches the last game", () => {
  const { storeSafe, packageSelections } = storeProjection(games(250), origin);
  const snapshot = nativeV1Snapshot(storeSafe, defaultLayout(),
    { maxBytes: MAX_NATIVE_EXTENDED_BYTES });
  assert.ok(snapshot);
  const plan = planner.buildDraftPlan(shape, snapshot);
  const adminPreview = previewLayout(defaultLayout(), productsForEditor(snapshot));
  const latestPreview = adminPreview.find(tab => tab.id === "LATEST");
  assert.equal(latestPreview.sections.find(section =>
    section.key === "LATEST/LATESTBYP").items.length, 12);
  const stockViews = new Map(shape.views.map(view => [view.id, view]));
  for (const tab of shape.navTree.items) {
    for (const section of tab.items) {
      const view = stockViews.get(section.links[0].link.slice("EMS_VIEW:".length));
      const hasStrand = nodes => nodes.some(node => node.componentType === "STRAND" ||
        hasStrand(node.children || []));
      if (!hasStrand(view.children)) continue;
      const key = `${tab.slug}/${section.slug}`;
      for (const category of plan.sections[key].categories)
        assert.ok(category.totalNumProducts <= 12, `${key} rendered too many shelf tiles`);
    }
  }
  const row = plan.sections["LATEST/LATESTBYP"].categories[0];
  const full = plan.categoryResponses.find(category =>
    category.categoryId === row.viewAllCategoryId);
  assert.equal(row.totalNumProducts, 12);
  assert.equal(full?.pages.length, 13);
  assert.deepEqual(full.pages.flatMap(page => page.products.map(product => product.id)),
    packageSelections.map(selection => selection.storeProductId));
  assert.equal(planner.matchProducts(snapshot, "249")[0].id,
    packageSelections[249].storeProductId);
  assert.equal(planner.buildDetailViews(snapshot).views.length, 250);
  const overlaid = planner.overlayFullExperience(shape, plan,
    planner.buildDetailViews(snapshot), snapshot);
  const latest = overlaid.navTree.items.find(tab => tab.slug === "LATEST");
  const shelf = latest.items.find(section => section.slug === "LATESTBYP");
  const shelfView = overlaid.views.find(view =>
    view.id === shelf.links[0].link.slice("EMS_VIEW:".length));
  const strand = shelfView.children.find(node => node.componentType === "STRAND");
  assert.equal(strand.attributes.viewAllLink, `EMS_CATEGORY:${full.categoryId}`);
});

test("guest and signed-in displays share fallback art without disclosing selections", () => {
  const catalog = games(46).map(game => ({ ...game, coverUrl: "", heroUrl: "" }));
  const guest = guestStoreProjection(catalog, origin);
  assert.equal(guest.installEnabled, false);
  assert.equal(guest.packageSelections, undefined);
  assert.deepEqual(guest.storeSafe, storeProjection(catalog, origin).storeSafe);
  const products = checkDisplay(guest.storeSafe, 46);
  for (const product of products)
    assert.equal(product.media.images[0].url, origin + FALLBACK_COVER_PATH);
});
