"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { isAdditiveCatalogChange } = require("../src/catalog-publish");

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
