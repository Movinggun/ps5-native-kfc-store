"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const { test } = require("node:test");
const { createCatalog } = require("../src/catalog");
const { loadConfig } = require("../src/config");
const { defaultLayout } = require("../src/native-store-layout");
const { createApp } = require("../src/server");
const { nativeV1Snapshot, storeProjection } = require("../src/store-projection");

async function fixture(t, count) {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-catalog-startup-"));
  let app;
  t.after(async () => {
    if (app) {
      app.server.closeAllConnections();
      await new Promise(resolve => app.server.close(resolve));
    }
    await fs.rm(root, { recursive: true, force: true, maxRetries: 4 });
  });
  const configFile = path.join(root, "settings.json");
  await fs.writeFile(configFile, JSON.stringify({
    listen: { host: "127.0.0.1", port: 4178 },
    publicOrigin: "http://127.0.0.1:4178",
    dataDirectory: "./data", catalogFile: "./catalog.json",
    // An offline source makes the initial scan retain the saved inventory.
    packageDirectories: [{ id: "games", path: "./offline" }],
    artworkEnrichment: false, campaignArtwork: false,
    autoApproveConsoles: true, defaultSpeedLimitMbps: 100,
    scan: { enabled: true, intervalSeconds: 3600, settleSeconds: 0 }
  }));
  const config = loadConfig(configFile);
  config.adminToken = "SyntheticAdminToken".repeat(2);
  const games = Array.from({ length: count }, (_, i) => {
    const titleId = "PPSA" + String(i + 1).padStart(5, "0");
    return { id: "game-" + i, title: `Game ${i} ${"X".repeat(160)}`,
      platform: "PS5", packages: [{ id: i.toString(16).padStart(24, "0"),
        type: "base", titleId,
        contentId: `UP0000-${titleId}_00-SYNTHETIC0000001`,
        file: { directory: "games", path: `game-${i}.pkg` } }] };
  });
  const inventory = JSON.stringify({ version: 1, games }) + "\n";
  await fs.writeFile(config.catalogFile, inventory);
  const saved = createCatalog(config);
  saved.load();
  const { storeSafe } = storeProjection(saved.read().games, config.origin);
  app = createApp(config);
  await Promise.all([app.initialScan, app.watchReady]);
  await new Promise(resolve => app.server.listen(0, "127.0.0.1", resolve));
  const origin = `http://127.0.0.1:${app.server.address().port}`;
  return { root, app, config, games, inventory, storeSafe, origin };
}

async function assertSavedInventory({ root, app, config, games, inventory, origin }) {
  const health = await (await fetch(origin + "/api/health")).json();
  assert.equal(health.games, games.length);
  assert.equal(app.catalog.read().packages.size, games.length);
  assert.equal(await fs.readFile(config.catalogFile, "utf8"), inventory);
  assert.equal((await fs.readdir(root)).some(name => name.startsWith("catalog.json.stale-")), false);
}

test("a 256 KiB capable client receives every product without clearing the saved catalog", async t => {
  const saved = await fixture(t, 250);
  const { storeSafe, games, origin } = saved;
  assert.equal(nativeV1Snapshot(storeSafe, defaultLayout()), null,
    "fixture must exceed the original 128 KiB visual snapshot limit");
  assert.ok(nativeV1Snapshot(storeSafe, defaultLayout(), { maxBytes: 256 * 1024 }),
    "fixture must fit the negotiated 256 KiB visual snapshot limit");
  const oldClient = await fetch(origin + "/api/store/preview", {
    headers: { "X-KFC-Native-Layout": "2" }
  });
  assert.equal(oldClient.status, 413);
  const extendedClient = await fetch(origin + "/api/store/preview", {
    headers: { "X-KFC-Native-Layout": "2", "X-KFC-Native-Visual-Cap": "262144" }
  });
  assert.equal(extendedClient.status, 200);
  const envelope = await extendedClient.json();
  const products = envelope.storeSafe.categoryPages.flatMap(page => page.products);
  assert.equal(products.length, games.length);
  assert.equal(new Set(products.map(product => product.id)).size, games.length);
  assert.equal(envelope.storeSafe.categoryPages.length, Math.ceil(games.length / 20));
  const guestClient = await fetch(origin + "/api/store/preview", {
    headers: { "X-KFC-Native-Layout": "1", "X-KFC-Native-Visual-Cap": "262144" }
  });
  assert.equal(guestClient.status, 200);
  const guestEnvelope = await guestClient.json();
  assert.equal(guestEnvelope.installEnabled, false);
  assert.ok(guestEnvelope.storeSafe.nativeStoreLayout);
  assert.deepEqual(guestEnvelope.storeSafe.categoryPages.flatMap(page =>
    page.products.map(product => product.id)),
    products.map(product => product.id));
  const started = await fetch(origin + "/api/store/console/start", {
    method: "POST", headers: { "Content-Type": "application/json" }, body: "{}"
  });
  assert.equal(started.status, 201);
  const identity = await started.json();
  const polled = await fetch(origin + "/api/store/console/poll", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify(identity)
  });
  assert.equal(polled.status, 200);
  const { token } = await polled.json();
  assert.ok(token);
  const privateResponse = await fetch(origin + "/api/store/projection", {
    headers: { Authorization: `Bearer ${token}`, "X-KFC-Native-Layout": "2",
      "X-KFC-Native-Visual-Cap": "262144" }
  });
  assert.equal(privateResponse.status, 200);
  const privateEnvelope = await privateResponse.json();
  assert.deepEqual(privateEnvelope.storeSafe.categoryPages.flatMap(page =>
    page.products.map(product => product.id)),
    privateEnvelope.packageSelections.map(item => item.storeProductId));
  await assertSavedInventory(saved);
});

test("an inventory above both visual limits survives startup and still reports its size error", async t => {
  const saved = await fixture(t, 450);
  const { storeSafe, origin } = saved;
  assert.equal(nativeV1Snapshot(storeSafe, defaultLayout(), { maxBytes: 256 * 1024 }), null,
    "fixture must exceed the negotiated 256 KiB visual snapshot limit");
  const response = await fetch(origin + "/api/store/preview", {
    headers: { "X-KFC-Native-Layout": "2", "X-KFC-Native-Visual-Cap": "262144" }
  });
  assert.equal(response.status, 413);
  await assertSavedInventory(saved);
});
