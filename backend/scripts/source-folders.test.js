"use strict";

const assert = require("node:assert/strict");
const { once } = require("node:events");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const { test } = require("node:test");
const { setTimeout: delay } = require("node:timers/promises");
const sharp = require("sharp");
const { createApp } = require("../src/server");
const { createCatalog } = require("../src/catalog");
const { loadConfig } = require("../src/config");
const { filesystemRoots, validateSources } = require("../src/source-folders");

const token = "SyntheticAdminToken".repeat(2);
let originalCover, replacementCover;
test.before(async () => {
  const pixel = background => sharp({ create: {
    width: 1, height: 1, channels: 3, background } }).png().toBuffer();
  originalCover = await pixel("red");
  replacementCover = await pixel("blue");
});

// Small synthetic files, with just the metadata needed for the scanner.
function ps5(titleId = "PPSA00001") {
  const fih = Buffer.alloc(256);
  fih.write("7f464948", "hex");
  fih.writeBigUInt64LE(256n, 0x58);
  const table = Buffer.alloc(256 + 3 * 32);
  table.write("7f434e54", "hex");
  table.writeUInt32BE(3, 0x10);
  table.writeUInt32BE(256, 0x18);
  const entries = [[512, Buffer.from("\0icon0.png\0")], [8192, Buffer.from(JSON.stringify({
    titleId, contentId: "UP0000-" + titleId + "_00-SYNTHETIC0000001",
    localizedParameters: { "en-US": { titleName: "Sample " + titleId } }
  }))], [0x1200, titleId === "PPSA00001" ? originalCover : replacementCover]];
  let cursor = table.length;
  for (const [i, [id, data]] of entries.entries()) {
    const offset = 256 + 32 * i;
    table.writeUInt32BE(id, offset);
    if (id === 0x1200) table.writeUInt32BE(1, offset + 4);
    table.writeUInt32BE(cursor, offset + 16);
    table.writeUInt32BE(data.length, offset + 20);
    cursor += data.length;
  }
  return Buffer.concat([fih, table, ...entries.map(([, bytes]) => bytes)]);
}

function ps4() {
  const bytes = Buffer.alloc(256);
  bytes.write("7f434e54", "hex");
  bytes.write("UP0000-CUSA00002_00-SYNTHETIC0000002", 0x40);
  bytes.writeUInt32BE(0x1b, 0x74);
  return bytes;
}

async function until(predicate) {
  const deadline = Date.now() + 5000;
  while (!predicate()) {
    if (Date.now() > deadline) assert.fail("Timed out waiting for a watcher scan");
    await delay(20);
  }
}

// Filesystem timestamps can lead Date.now() even with a zero settling
// interval. Only backdate fixtures meant to be ready on the first scan.
async function writeSettledPackage(file, bytes) {
  await fs.writeFile(file, bytes);
  await fs.utimes(file, new Date(0), new Date(0));
}

async function fixture(t, { manual = false, settleSeconds = 0 } = {}) {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-source-api-"));
  const first = { id: "games", path: path.join(root, "one") };
  const second = { id: "extra", path: path.join(root, "two") };
  const configFile = path.join(root, "server-settings.json");
  let app;
  t.after(async () => {
    if (app) {
      app.server.closeAllConnections();
      await new Promise(resolve => app.server.close(resolve));
    }
    await fs.rm(root, { recursive: true, force: true, maxRetries: 4 });
  });
  await Promise.all([first, second].map(row => fs.mkdir(row.path)));
  const file = path.join(first.path, "game.pkg");
  await writeSettledPackage(file, ps5());
  await fs.writeFile(configFile, JSON.stringify({
    listen: { host: "127.0.0.1", port: 4178 }, publicOrigin: "http://127.0.0.1:4178",
    dataDirectory: "./data", catalogFile: "./inventory.json",
    packageDirectories: [{ id: first.id, path: "./one" }],
    artworkEnrichment: false, campaignArtwork: false, autoApproveConsoles: true,
    scan: { enabled: !manual, intervalSeconds: 3600, settleSeconds, maxDepth: 4 },
    defaultSpeedLimitMbps: 133, customSetting: "preserve this"
  }));
  const config = loadConfig(configFile);
  config.adminToken = token;
  if (manual)
    await fs.writeFile(config.catalogFile, JSON.stringify({ version: 1, games: [{
      id: "PPSA00001", title: "Manual", platform: "PS5",
      packages: [{ titleId: "PPSA00001", contentId: "UP0000-PPSA00001_00-SYNTHETIC0000001",
        type: "base", sizeBytes: ps5().length, file: { directory: first.id, path: "game.pkg" } }]
    }] }));
  app = createApp(config);
  await Promise.all([app.initialScan, app.watchReady]);
  assert.equal(app.catalog.read().packages.size, 1);
  await new Promise(resolve => app.server.listen(0, "127.0.0.1", resolve));
  config.origin = "http://127.0.0.1:" + app.server.address().port;
  async function api(route, method = "GET", data, expected = 200, auth = token) {
    const response = await fetch(config.origin + "/api/admin/" + route, {
      method, headers: { "Content-Type": "application/json",
        ...(auth ? { Authorization: "Bearer " + auth } : {}) },
      body: JSON.stringify(data)
    });
    const body = await response.json();
    assert.equal(response.status, expected, JSON.stringify(body));
    return body;
  }
  let revision = (await api("sources")).revision;
  async function save(sources, expected) {
    const result = await api("sources", "PUT", { sources, revision }, expected);
    if (result.revision) revision = result.revision;
    return result;
  }
  return { app, root, config, first, second, api, save };
}

test("editing a different title preserves hidden and renamed games from a removed folder", async t => {
  const { first, second, api, save } = await fixture(t);
  await writeSettledPackage(path.join(second.path, "sample.pkg"), ps4());
  await save([first, second]);
  const edit = async (id, fields) => {
    const { catalog, revision } = await api("catalog");
    Object.assign(catalog.games.find(game => game.id === id), fields);
    await api("catalog", "PUT", { catalog, revision });
  };
  await edit("CUSA00002", { title: "Custom title", hidden: true });
  await save([first]);
  await edit("PPSA00001", { description: "Survives a rescan" });
  await save([first, second]);
  const { catalog } = await api("catalog");
  const restored = catalog.games.find(game => game.id === "CUSA00002");
  assert.equal(restored.hidden, true);
  assert.equal(restored.title, "Custom title");
  assert.equal(catalog.games.find(game => game.id === "PPSA00001").description, "Survives a rescan");
});

test("only admins can browse, inspect, read and save package folders", async t => {
  const { app, root, api, first, second } = await fixture(t);
  const { consoleId, consoleSecret } = app.auth.start("127.0.0.1");
  const paired = app.auth.poll(consoleId, consoleSecret);
  for (const auth of ["", paired.token]) {
    await api("sources", "GET", undefined, 401, auth);
    await api("sources", "PUT", { sources: [second] }, 401, auth);
    await api("sources/list-directories", "POST", { path: root }, 401, auth);
    await api("sources/check-directory", "POST", { path: first.path }, 401, auth);
  }
  const listed = await api("sources/list-directories", "POST", { path: root });
  assert.deepEqual(listed.entries, ["data", "one", "two"]);
  await api("sources/list-directories", "POST", { path: path.join(root, "absent") }, 400);
  await api("sources/check-directory", "POST", { path: 42 }, 400);
  const initial = await api("sources");
  assert.equal(initial.sources[0].ps5Packages, 1);
  assert.ok(initial.roots.length);
  assert.ok(initial.homeDirectory);
  assert.ok(initial.scanEnabled);
});

test("reject duplicate, nested and aliased roots without changing settings", async t => {
  const { root, config, first, second, save } = await fixture(t);
  const nested = path.join(first.path, "nested");
  const alias = path.join(root, "alias");
  await fs.mkdir(nested);
  await fs.symlink(nested, alias, process.platform === "win32" ? "junction" : "dir");
  const before = await fs.readFile(config.configFile);
  for (const sources of [[], [first, first], [first, { ...second, id: first.id }],
    [first, { path: first.path }], [{ path: nested }, first], [first, { path: alias }],
    [{ path: nested }, { path: alias }], [{ path: path.join(first.path, "game.pkg") }],
    [first, { path: path.join(root, "missing") }], Array(33).fill(first)])
    await save(sources, 400);
  assert.deepEqual(await fs.readFile(config.configFile), before);
});

test("setup reserves prior IDs and the picker includes configured roots without probing drives", async t => {
  const { first, second } = await fixture(t);
  const preserved = "a".repeat(39) + "-";
  const { entries } = await validateSources([{ id: preserved, path: first.path },
    { path: second.path }], ["two"]);
  assert.deepEqual(entries.map(row => row.id), [preserved, "two2"]);
  if (process.platform === "win32")
    assert.ok(filesystemRoots(["Z:\\unmounted\\games"]).includes("Z:\\"));
  else assert.deepEqual(filesystemRoots([first.path]), ["/"]);
});

test("ordered folder revisions reject stale tabs and remain valid through catalog scans", async t => {
  const { app, api, first, second, save } = await fixture(t);
  await api("sources", "PUT", { sources: [first] }, 400);
  const initial = await save([first, second]);
  await app.refreshCatalog(true);
  assert.equal((await api("sources")).revision, initial.revision);
  const reordered = await save([second, first]);
  assert.notEqual(reordered.revision, initial.revision);
  const stale = await api("sources", "PUT", { sources: [first], revision: initial.revision }, 409);
  assert.match(stale.error, /Reload/);
  assert.equal((await api("sources")).revision, reordered.revision);
});

test("saving an empty folder watches the first file, counts platforms and persists a removal", async t => {
  const { app, api, config, first, second, save } = await fixture(t);
  const original = app.catalogWatcher;
  const added = await save([first, { path: second.path }]);
  assert.equal(added.sources[1].id, "two");
  assert.equal(added.sources[1].indexedPackages, 0);
  assert.equal(original.status().watchedDirectories, 0);
  assert.equal(app.catalogWatcher.status().watchedDirectories, 2);
  await fs.writeFile(path.join(second.path, "sample.pkg"), ps4());
  await until(() => app.catalog.read().packages.size === 2);
  const status = await api("setup/status");
  assert.equal(status.packages, 2);
  assert.equal(status.ps4Packages, 1);
  assert.equal(status.ps5Packages, 1);
  assert.equal(status.directories[1].ps4Packages, 1);
  const check = await api("sources/check-directory", "POST",
    { path: second.path, scanPackages: true });
  assert.equal(check.pkgFilesTotal, 1);
  assert.equal(check.ps4Packages, 1);
  const removed = await save([added.sources[1]]);
  assert.equal(removed.scan.indexed, 1);
  assert.equal(app.catalogWatcher.status().watchedDirectories, 1);
  const disk = JSON.parse(await fs.readFile(config.configFile, "utf8"));
  assert.equal(disk.customSetting, "preserve this");
  assert.equal(disk.defaultSpeedLimitMbps, 133);
  const restarted = loadConfig(config.configFile);
  assert.deepEqual([...restarted.packageDirectories], [["two", second.path]]);
  assert.equal(createCatalog(restarted).load().games[0].platform, "PS4");
});

test("same name in a replacement root never inherits stale metadata while settling", async t => {
  const { app, config, first, second, save } = await fixture(t, { settleSeconds: 60 });
  await fs.writeFile(path.join(second.path, "game.pkg"), "incomplete");
  const result = await save([{ ...first, path: second.path }]);
  assert.equal(result.scan.pending, 1);
  assert.equal(result.sources[0].indexedPackages, 0);
  assert.equal(app.catalog.read().games.length, 0);
  assert.equal(createCatalog(loadConfig(config.configFile)).load().packages.size, 0);
  await app.refreshCatalog();
  assert.equal(app.catalog.read().packages.size, 0);
});

test("manual catalogs reject broken source edits and recompile valid moved files", async t => {
  const { app, config, first, second, save } = await fixture(t, { manual: true });
  const moved = { ...first, path: second.path };
  const disk = await fs.readFile(config.catalogFile);
  await save([second], 400);
  await save([moved], 400);
  const file = path.join(second.path, "game.pkg");
  await fs.writeFile(file, "wrong size");
  await save([moved], 400);
  await fs.writeFile(file, ps5("PPSA00002"));
  await save([moved], 400);
  assert.equal(createCatalog(loadConfig(config.configFile)).load().packages.size, 1);
  await fs.writeFile(file, ps5());
  const result = await save([moved]);
  assert.equal(result.scan, null);
  assert.equal([...app.catalog.read().packages.values()][0].file.full, file);
  assert.deepEqual(await fs.readFile(config.catalogFile), disk);
  assert.equal([...createCatalog(loadConfig(config.configFile)).load().packages.values()][0].file.full, file);
});

test("a failed revision write rolls back the config, catalog, artwork, scanner and watcher", async t => {
  const { app, first, second, config, save } = await fixture(t);
  const previous = app.catalog.read();
  const files = [config.configFile, config.catalogFile, [...previous.artwork.values()][0].full];
  const before = await Promise.all(files.map(file => fs.readFile(file)));
  const { scanner, catalogWatcher } = app;
  await writeSettledPackage(path.join(second.path, "game.pkg"), ps5("PPSA00002"));
  const update = app.state.update;
  app.state.update = () => { throw Object.assign(new Error("Simulated failed save"), { status: 409 }); };
  try { await save([{ ...first, path: second.path }], 409); }
  finally { app.state.update = update; }
  assert.equal(app.catalog.read(), previous);
  assert.equal(app.scanner, scanner);
  assert.equal(app.catalogWatcher, catalogWatcher);
  assert.equal(config.packageDirectories.get(first.id), first.path);
  assert.deepEqual(await Promise.all(files.map(file => fs.readFile(file))), before);
  await fs.writeFile(path.join(first.path, "another.pkg"), ps5("PPSA00003"));
  await until(() => app.catalog.read().packages.size === 2);
});

test("a folder save waits for the old scan and rejects competing changes", async t => {
  const { app, first, second, api, save } = await fixture(t);
  await writeSettledPackage(path.join(second.path, "game.pkg"), ps5("PPSA00002"));
  const scanned = Promise.withResolvers(), gate = Promise.withResolvers();
  const scan = app.scanner.scan;
  app.scanner.scan = async options => {
    const result = await scan(options);
    scanned.resolve();
    await gate.promise;
    return result;
  };
  const oldRefresh = app.refreshCatalog();
  await scanned.promise;
  const received = once(app.server, "request");
  const pending = save([second]);
  try {
    await received;
    await save([first], 409);
    assert.equal((await api("sources")).sources[0].id, first.id);
  } finally { gate.resolve(); }
  await Promise.all([oldRefresh, pending]);
  assert.equal(app.catalog.read().games[0].id, "PPSA00002");
  assert.equal((await api("sources")).sources[0].id, second.id);
});

test("a job queued during candidate discovery is rechecked immediately before publication", async t => {
  const { app, config, first, second, api, save } = await fixture(t);
  const scanned = Promise.withResolvers(), gate = Promise.withResolvers();
  const fork = app.scanner.forSources;
  app.scanner.forSources = candidate => {
    const worker = fork(candidate);
    const scan = worker.scan;
    worker.scan = async options => {
      const result = await scan(options);
      scanned.resolve();
      await gate.promise;
      return result;
    };
    return worker;
  };
  const pending = save([second], 409);
  await scanned.promise;
  try {
    const owner = app.auth.start("127.0.0.1");
    await app.installs.start([...app.catalog.read().packages.keys()][0], owner);
    const current = await api("catalog");
    await api("catalog", "PUT", current, 409);
  } finally { gate.resolve(); }
  const failed = await pending;
  assert.match(failed.error, /downloads/);
  assert.equal(loadConfig(config.configFile).packageDirectories.get(first.id), first.path);
});

test("unrelated additions publish during a job while held paths and retries stay safe", async t => {
  const { app, first, second, save } = await fixture(t);
  const owner = app.auth.start("127.0.0.1");
  const [packageId] = app.catalog.read().packages.keys();
  const ticket = await app.installs.start(packageId, owner);
  await writeSettledPackage(path.join(second.path, "other.pkg"), ps5("PPSA00002"));
  await save([first, second]);
  assert.equal(app.catalog.read().packages.size, 2);
  await save([second], 409);
  app.state.update(data => {
    Object.assign(data.jobs[ticket.jobId], { phase: "downloading", stalled: true });
  });
  await save([{ ...first, path: second.path }], 409);
  const retry = await fetch(ticket.url, { headers: { Range: "bytes=10-200" } });
  assert.equal(retry.status, 206);
  assert.deepEqual(Buffer.from(await retry.arrayBuffer()), ps5().subarray(10, 201));
  app.installs.cancel(ticket.jobId, owner);
  await save([second]);
  assert.equal(app.catalog.read().games[0].id, "PPSA00002");
});

test("corrections stay with the original source even after removal and re-addition", async t => {
  const { app, first, second, save, api } = await fixture(t);
  const [id] = app.catalog.read().packages.keys();
  await api("packages/" + id, "PATCH", { title: "Edited sample" });
  await writeSettledPackage(path.join(second.path, "game.pkg"), ps5("PPSA00002"));
  const reassigned = { ...first, path: second.path };
  assert.match((await save([reassigned], 409)).error, /different source name/);
  await save([second]);
  assert.match((await save([reassigned], 409)).error, /different source name/);
  await save([first, second]);
  assert.equal(app.catalog.read().packages.get(id).title, "Edited sample");
});
