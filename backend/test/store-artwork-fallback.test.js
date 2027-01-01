"use strict";
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { storeProjection, guestStoreProjection, nativeV1Snapshot } = require("../src/store-projection");
const { PLACEHOLDER_PATH, PLACEHOLDER_PNG } = require("../src/store-placeholder");
const origin = "http://192.168.0.102:4178";
const client = path.resolve(__dirname, "../../client/apps");

function runClient(snapshot) {
  const context = vm.createContext({ Promise, fetch() { throw new Error("unexpected network request"); } });
  vm.runInContext(fs.readFileSync(path.join(client, "store-rnps-js-hook/adapter.js"), "utf8"), context);
  vm.runInContext(fs.readFileSync(path.join(client, "kfc-store-ems/full-overlay.js"), "utf8"), context);
  assert.equal(context.__kfcStoreFetchAdapterV1.install(snapshot), true);
  return context.KfcFullOverlay.installDraftFromAdapter(snapshot.categoryResponse.categoryId);
}

test("175 packages including artless DLC install through the real client adapter", () => {
  const games = Array.from({ length: 175 }, (_, i) => ({
    id: "game-" + i, title: "Package " + i, platform: "PS5",
    ...(i < 172 ? { coverUrl: origin + "/api/art/test.png" } : {}),
    packages: [{ id: i.toString(16).padStart(24, "0"), kind: i < 172 ? "base" : "dlc" }]
  }));
  const before = JSON.stringify(games);
  const result = storeProjection(games, origin);
  assert.equal(result.storeSafe.categoryResponse.totalNumProducts, 175);
  assert.equal(result.packageSelections.length, 175);
  const products = result.storeSafe.categoryPages.flatMap(p => p.products);
  assert.equal(products.filter(p => p.media.images[0].url === origin + PLACEHOLDER_PATH).length, 3);
  const broken = JSON.parse(JSON.stringify(result.storeSafe));
  for (const page of broken.categoryPages)
    for (const product of page.products)
      if (product.packageKind === "dlc") product.media.images = [];
  assert.throws(() => runClient(broken), /has no cover art/);
  assert.equal(JSON.stringify(games), before);
  assert.equal(runClient(result.storeSafe), true);
  assert.equal(runClient(guestStoreProjection(games, origin).storeSafe), true);
  assert.ok(nativeV1Snapshot(result.storeSafe, {}));
});

test("existing artwork stays intact; hero-only metadata supplies the cover", () => {
  const games = [
    { id: "cover", title: "Cover", coverUrl: origin + "/api/art/cover.png", heroUrl: origin + "/api/art/hero.png" },
    { id: "hero", title: "Hero", heroUrl: origin + "/api/art/hero.png" }
  ].map((g, i) => ({ ...g, packages: [{ id: i.toString(16).padStart(24, "0"), kind: "base" }] }));
  const products = storeProjection(games, origin).storeSafe.categoryResponse.products;
  assert.equal(products[0].media.images[0].url, origin + "/api/art/cover.png");
  assert.equal(products[1].media.images[0].url, origin + "/api/art/hero.png");
  assert.equal(PLACEHOLDER_PNG.subarray(1, 4).toString(), "PNG");
  assert.equal(PLACEHOLDER_PNG.readUInt32BE(16), 64);
  assert.equal(PLACEHOLDER_PNG.readUInt32BE(20), 64);
});

test("fallback does not mask invalid existing artwork", () => {
  const game = { id: "invalid", title: "Invalid", coverUrl: "javascript:bad",
    packages: [{ id: "0".repeat(24), kind: "base" }] };
  assert.throws(() => storeProjection([game], origin), /coverUrl/);
});
