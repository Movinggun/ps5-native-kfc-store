"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { isAdditiveCatalogChange, isSafeCatalogChangeDuringTransfers } =
  require("../src/catalog-publish");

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

test("only wholly staged games may be replaced during a transfer", () => {
  const current = snapshot([game("PPSA25286",
    ".PPSA25286-Compressed.extract-123/base.pkg")]);
  const completed = game("PPSA25286", "PPSA25286-Compressed/base.pkg");
  completed.packages[0].id = "visible-package";
  const proposed = snapshot([completed]);
  assert.equal(isSafeCatalogChangeDuringTransfers(current, proposed,
    new Set(["unrelated-job"])), true);

  const mixed = game("PPSA25286", "PPSA25286-Compressed/base.pkg");
  mixed.packages.push({ ...mixed.packages[0], id: "staging-update", type: "update",
    file: { directory: "ps5", file: ".extract-123/update.pkg" } });
  assert.equal(isSafeCatalogChangeDuringTransfers(snapshot([mixed]),
    snapshot([game("PPSA25286", "PPSA25286-Compressed/base.pkg")]),
    new Set(["unrelated-job"])), false);
  assert.equal(isSafeCatalogChangeDuringTransfers(
    snapshot([game("PPSA25286", "PPSA25286-Compressed/base.pkg")]),
    snapshot([]), new Set(["unrelated-job"])), false);
});
