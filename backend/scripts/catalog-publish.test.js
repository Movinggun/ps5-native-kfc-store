"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { isAdditiveCatalogChange, isSafeCatalogChangeDuringTransfers } =
  require("../src/catalog-publish");
const { publishableManifestDuringTransfers } = require("../src/catalog-publish");

function snapshot(games) {
  return {
    manifest: { version: 1, games },
    packages: new Map(games.flatMap(game =>
      game.hidden ? [] : game.packages.map(pkg => [pkg.id, { ...pkg, gameId: game.id }])))
  };
}

function game(id, file, extra = {}) {
  return { id, title: id, platform: "PS5", ...extra,
    packages: [{ id: `package-${id}`, type: "base", titleId: id,
      contentId: `EP0000-${id}_00-0000000000000000`, sizeBytes: 100,
      file: { directory: "ps5", file } }] };
}

test("a new game can publish while an older install remains resumable", () => {
  const current = snapshot([game("PPSA00001", "old.pkg")]);
  const proposed = snapshot([
    game("PPSA00001", "old.pkg"), game("PPSA04018", "new.pkg")
  ]);
  assert.equal(isAdditiveCatalogChange(current, proposed), true);
});

test("object key order does not turn an additive scan into a mutation", () => {
  const prior = game("PPSA00001", "old.pkg");
  const reordered = { packages: prior.packages.map(pkg => ({ file: pkg.file,
    sizeBytes: pkg.sizeBytes, contentId: pkg.contentId, titleId: pkg.titleId,
    type: pkg.type, id: pkg.id })), platform: prior.platform,
  title: prior.title, id: prior.id };
  assert.equal(isAdditiveCatalogChange(snapshot([prior]),
    snapshot([reordered, game("PPSA04018", "new.pkg")])), true);
});

test("an active install blocks changes to existing games or packages", () => {
  const current = snapshot([game("PPSA00001", "old.pkg")]);
  assert.equal(isAdditiveCatalogChange(current, snapshot([])), false);
  assert.equal(isAdditiveCatalogChange(current,
    snapshot([game("PPSA00001", "replacement.pkg")])), false);
  assert.equal(isAdditiveCatalogChange(current,
    snapshot([game("PPSA00001", "old.pkg", { title: "Renamed" })])), false);
  assert.equal(isAdditiveCatalogChange(current,
    snapshot([game("PPSA00001", "old.pkg", { hidden: true })])), false);
});

test("a new package cannot silently alter an existing game's install selection", () => {
  const current = snapshot([game("PPSA00001", "old.pkg")]);
  const changed = game("PPSA00001", "old.pkg");
  changed.packages.push({ ...changed.packages[0], id: "new-update", type: "update",
    file: { directory: "ps5", file: "update.pkg" } });
  assert.equal(isAdditiveCatalogChange(current, snapshot([changed])), false);
});

test("an unrelated active install does not retain hidden extraction packages", () => {
  const established = game("PPSA00001", "old.pkg");
  const staging = game("PPSA25286", ".PPSA25286-Compressed.extract-123/update.pkg");
  const current = snapshot([established, staging]);
  const proposed = snapshot([established]);
  assert.equal(isSafeCatalogChangeDuringTransfers(current, proposed,
    new Set([established.packages[0].id])), true);
  assert.equal(isSafeCatalogChangeDuringTransfers(current, proposed,
    new Set([staging.packages[0].id])), false,
  "a resumable job must keep its package record");
});

test("only the held game must remain unchanged during a transfer", () => {
  const held = game("PPSA00001", "active.pkg");
  const existing = game("PPSA25286", "old.pkg");
  const updated = game("PPSA25286", "new.pkg");
  const current = snapshot([held, existing]);
  const heldId = held.packages[0].id;
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot([held, updated]), new Set([heldId])), true);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot([held]), new Set([heldId])), true);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot([existing]), new Set([heldId])), false);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot([game("PPSA00001", "changed-active.pkg"), existing]),
    new Set([heldId])), false);
});

test("one changed existing game does not hold independent new games", () => {
  const held = game("PPSA00001", "active.pkg");
  const existing = game("PPSA19633", "planet-old.pkg");
  const updated = game("PPSA19633", "planet-old.pkg");
  updated.packages.push({ ...updated.packages[0], id: "planet-duplicate",
    file: { directory: "ps5", file: "planet-duplicate.pkg" } });
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([held, existing]);
  const proposed = snapshot([held, updated, incoming]);
  const result = publishableManifestDuringTransfers(current, proposed,
    new Set([existing.packages[0].id]));
  assert.equal(result.deferred, true);
  assert.deepEqual(result.manifest.games.map(item => item.id),
    ["PPSA00001", "PPSA01649", "PPSA19633"]);
  assert.deepEqual(result.manifest.games.at(-1), existing,
    "the held game's package choice remains byte-identical");
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot(result.manifest.games), new Set([existing.packages[0].id])), true);
});

test("an unrelated existing game update publishes while a job is stalled", () => {
  const held = game("PPSA00001", "active.pkg");
  const existing = game("PPSA19633", "planet-old.pkg");
  const updated = game("PPSA19633", "planet-new.pkg");
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([held, existing]);
  const result = publishableManifestDuringTransfers(current,
    snapshot([held, updated, incoming]), new Set([held.packages[0].id]));
  assert.equal(result.deferred, false);
  assert.deepEqual(result.manifest.games.map(item => item.id),
    ["PPSA00001", "PPSA01649", "PPSA19633"]);
  assert.deepEqual(result.manifest.games.at(-1), updated);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot(result.manifest.games), new Set([held.packages[0].id])), true);
});

test("a held staging package stays published while other games arrive", () => {
  const staged = game("PPSA25286", ".extract-123/base.pkg");
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([staged]);
  const result = publishableManifestDuringTransfers(current,
    snapshot([incoming]), new Set([staged.packages[0].id]));
  assert.equal(result.deferred, true);
  assert.deepEqual(result.manifest.games.map(item => item.id),
    ["PPSA01649", "PPSA25286"]);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot(result.manifest.games), new Set([staged.packages[0].id])), true);
});

test("unheld staging retraction can publish alongside a new game", () => {
  const held = game("PPSA00001", "active.pkg");
  const staged = game("PPSA25286", ".extract-123/base.pkg");
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([held, staged]);
  const result = publishableManifestDuringTransfers(current,
    snapshot([held, incoming]), new Set([held.packages[0].id]));
  assert.equal(result.deferred, false);
  assert.deepEqual(result.manifest.games, [held, incoming]);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot(result.manifest.games), new Set([held.packages[0].id])), true);
});

test("derived changes to a held package fail closed", () => {
  const held = game("PPSA00001", "active.pkg");
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([held]);
  const proposed = snapshot([held, incoming]);
  proposed.packages.get(held.packages[0].id).backport = "11.00";
  assert.equal(isSafeCatalogChangeDuringTransfers(current, proposed,
    new Set([held.packages[0].id])), false);
});

test("a missing held package fails closed, even with new games", () => {
  const held = game("PPSA00001", "active.pkg");
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([held]);
  const proposed = snapshot([incoming]);
  const heldIds = new Set([held.packages[0].id]);
  assert.equal(isSafeCatalogChangeDuringTransfers(current, proposed,
    heldIds), false);
  const subset = publishableManifestDuringTransfers(current, proposed,
    heldIds);
  assert.equal(subset.deferred, true);
  assert.deepEqual(subset.manifest.games, [held, incoming]);
  assert.equal(isSafeCatalogChangeDuringTransfers(current,
    snapshot(subset.manifest.games), heldIds), true);
});

test("full catalog converges after the held transfer ends", () => {
  const held = game("PPSA00001", "active.pkg");
  const changedHeld = game("PPSA00001", "replacement.pkg");
  const incoming = game("PPSA01649", "call-of-duty.pkg");
  const current = snapshot([held]);
  const discovered = snapshot([changedHeld, incoming]);
  const during = publishableManifestDuringTransfers(current, discovered,
    new Set([held.packages[0].id]));
  assert.equal(during.deferred, true);
  assert.deepEqual(during.manifest.games, [held, incoming]);
  const after = publishableManifestDuringTransfers(
    snapshot(during.manifest.games), discovered, new Set());
  assert.equal(after.deferred, false);
  assert.deepEqual(after.manifest.games, [changedHeld, incoming]);
  assert.equal(isSafeCatalogChangeDuringTransfers(
    snapshot(during.manifest.games), snapshot(after.manifest.games),
    new Set()), true);
});
