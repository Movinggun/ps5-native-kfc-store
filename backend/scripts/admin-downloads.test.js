"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const { randomBytes, randomUUID } = require("node:crypto");
const { setTimeout: delay } = require("node:timers/promises");
const test = require("node:test");
const { createApp } = require("../src/server");

async function fixture(t) {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "store-admin-"));
  const packages = path.join(root, "packages");
  const catalogFile = path.join(root, "catalog.json");
  const bytes = randomBytes(1024 * 1024 + 27);
  await fs.mkdir(packages);
  await fs.writeFile(path.join(packages, "demo.pkg"), bytes);
  await fs.writeFile(catalogFile, JSON.stringify({ version: 1, games: [{
    id: "example", platform: "PS5", title: "Example", packages: [{
      type: "base", titleId: "PPSA00001", contentId: "UP0000-PPSA00001_00-EXAMPLE00000000",
      file: { directory: "packages", file: "demo.pkg" }
    }]
  }] }));
  const config = { dataDirectory: path.join(root, "data"), catalogFile,
    origin: "http://127.0.0.1:4205", adminToken: randomBytes(32).toString("hex"),
    packageDirectories: new Map([["packages", packages]]), artworkDirectories: new Map(),
    artworkEnrichment: false, campaignArtwork: false, scan: { enabled: false },
    autoApproveConsoles: true, defaultSpeedLimitMbps: 10 };
  let app, origin;
  async function open() {
    app = createApp(config);
    await new Promise(resolve => app.server.listen(0, "127.0.0.1", resolve));
    origin = "http://127.0.0.1:" + app.server.address().port;
  }
  async function close() {
    app.server.closeAllConnections();
    await new Promise(resolve => app.server.close(resolve));
  }
  await open();
  t.after(async () => {
    await close();
    await fs.rm(root, { recursive: true, force: true });
  });
  const { consoleId } = app.auth.start("test");
  const owner = () => app.auth.consoleById(consoleId);
  const packageId = [...app.catalog.read().packages.keys()][0];
  return { get app() { return app; }, consoleId, owner, bytes, packageId,
    restart: async () => { await close(); await open(); },
    request: (route, options) => fetch(origin + route, options),
    admin: (route, method = "GET", fields) => fetch(origin + "/api/admin/" + route,
      { method, headers: { Authorization: "Bearer " + config.adminToken,
        "Content-Type": "application/json" }, body: JSON.stringify(fields) }),
    start: () => app.installs.start(packageId, owner()) };
}

async function waitFor(read, condition) {
  for (let i = 0; i < 150; i++) {
    const job = read();
    if (condition(job)) return job;
    await delay(20);
  }
  assert.fail("Unexpected transfer state " + JSON.stringify(read()));
}

test("direct admin links load the app, with authenticated APIs and persistent names", async t => {
  const f = await fixture(t);
  for (const page of ["overview", "sources", "catalog", "native-store", "downloads", "consoles"]) {
    const res = await f.request("/admin/" + page);
    assert.equal(res.status, 200);
    assert.match(await res.text(), /\/admin\/assets\//);
  }
  assert.equal((await f.request("/admin/unknown")).status, 404);
  assert.equal((await f.request("/api/admin/consoles")).status, 401);
  const update = fields => f.admin("consoles/" + f.consoleId, "PATCH", fields);
  assert.equal((await f.admin("groups", "PUT", { revision: 0, items: [
    { id: "view", name: "View", permissions: ["catalog.read"] },
    { id: "transfer", name: "Transfer", permissions: ["package.download"] }
  ] })).status, 200);
  assert.equal((await update({ groups: ["view", "transfer"], permissions: [] })).status, 200);
  for (const name of [42, "x".repeat(81), "a\nb"])
    assert.equal((await update({ name })).status, 400);
  assert.equal((await update({ name: "  Lounge  " })).status, 200);
  await f.restart();
  const { items: [row] } = await (await f.admin("consoles")).json();
  assert.equal(row.name, "Lounge");
  assert.deepEqual(row.groups, ["view", "transfer"]);
  assert.deepEqual(row.permissions, []);
  assert.deepEqual(row.effectivePermissions.sort(), ["catalog.read", "package.download"]);
  assert.equal(row.speedLimitMbps, 10);
  assert.equal((await update({ speedLimitMbps: 10001 })).status, 400);
  assert.equal((await update({ speedLimitMbps: 10000 })).status, 200);
  assert.equal(f.owner().name, "Lounge");
});

test("admin cancel is explicit, authenticated and stops only the selected transfer", async t => {
  const f = await fixture(t);
  const { jobId, url } = await f.start();
  const other = await f.start();
  const route = "installs/" + jobId + "/cancel";
  const file = new URL(url).pathname;
  const read = () => f.app.installs.job(jobId, f.owner());
  assert.equal((await f.request("/api/admin/" + route, { method: "POST" })).status, 401);
  assert.equal((await f.admin(route, "POST", { all: true })).status, 400);
  assert.equal((await f.admin("installs/" + randomUUID() + "/cancel", "POST")).status, 404);
  assert.equal(f.app.installs.cancel(jobId, { consoleId: "other" }), null);
  const reader = (await f.request(file)).body.getReader();
  assert.ok((await reader.read()).value.length);
  const partial = await waitFor(read, job => job.bytes > 0);
  for (let i = 0; i < 2; i++) {
    const result = await f.admin(route, "POST", {});
    assert.equal(result.status, 200);
    const { job } = await result.json();
    assert.equal(job.consoleId, f.consoleId);
    assert.equal(job.phase, "canceled");
    assert.equal(job.canCancel, false);
  }
  await assert.rejects(async () => { while (!(await reader.read()).done) {} });
  assert.equal((await f.request(file)).status, 403);
  assert.equal(read().phase, "canceled");
  assert.ok(read().bytes >= partial.bytes && read().bytes < f.bytes.length);
  assert.equal(read().speedBytesPerSecond, 0);
  assert.equal(f.app.installs.job(other.jobId, f.owner()).phase, "queued");
  assert.equal((await f.admin("installs/" + other.jobId + "/cancel", "POST")).status, 200);
});

test("interrupted downloads retain ranges through restart and can finish", async t => {
  const f = await fixture(t);
  const { jobId, url } = await f.start();
  const file = new URL(url).pathname;
  const read = () => f.app.installs.job(jobId, f.owner());
  const reader = (await f.request(file)).body.getReader();
  const chunk = (await reader.read()).value;
  await waitFor(read, job => job.bytes > 0);
  await reader.cancel();
  const partial = await waitFor(read, job => job.stalled);
  assert.equal(partial.phase, "downloading");
  assert.ok(partial.bytes > 0 && partial.bytes < f.bytes.length);
  await f.restart();
  assert.equal(read().bytes, partial.bytes);
  assert.equal(read().stalled, true);
  const response = await f.request(file, { headers: { Range: "bytes=" + chunk.length + "-" } });
  assert.equal(response.status, 206);
  assert.deepEqual(Buffer.concat([chunk, Buffer.from(await response.arrayBuffer())]), f.bytes);
  const done = await waitFor(read, job => job.phase === "submitted");
  assert.equal(done.bytes, f.bytes.length);
  assert.equal(done.stalled, false);
  assert.equal((await f.admin("installs/" + jobId + "/cancel", "POST")).status, 409);
});

test("a folder replacement during filesystem validation cannot issue a stale ticket", async t => {
  const f = await fixture(t);
  const request = f.start();
  f.app.catalog.read().packages.delete(f.packageId);
  await assert.rejects(request, { status: 409 });
  assert.deepEqual(f.app.installs.listAll(), []);
});

test("stalled jobs remain visible to administrators beyond the history limit", async t => {
  const f = await fixture(t);
  const { jobId } = await f.start();
  f.app.state.update(data => {
    const job = data.jobs[jobId];
    job.phase = "downloading";
    job.stalled = true;
    for (let i = 1; i <= 102; i++) {
      const id = randomUUID();
      data.jobs[id] = { ...job, id, phase: "submitted", stalled: false,
        createdAt: job.createdAt + i, bytes: job.total };
    }
  });
  const { items } = await (await f.admin("installs")).json();
  assert.equal(items.length, 101);
  assert.deepEqual(items.filter(row => row.canCancel).map(row => row.id), [jobId]);
});

test("admin layout and draft previews tolerate missing artwork without changing Store data", async t => {
  const f = await fixture(t);
  const read = () => f.request("/api/store/preview").then(res => res.json());
  const original = await read();
  const layout = await f.admin("native-store/layout");
  assert.equal(layout.status, 200);
  const live = await layout.json();
  assert.ok(live.tabs.length > 0);
  assert.doesNotMatch(JSON.stringify(live), /missing-art/);
  const preview = await f.admin("native-store/layout/preview", "POST", { layout: live.layout });
  assert.equal(preview.status, 200);
  assert.deepEqual((await preview.json()).tabs, live.tabs);
  assert.deepEqual(await read(), original);
});

test("a game with no artwork gets a local PNG on each Store layout version", async t => {
  const f = await fixture(t);
  for (const version of ["1", "2"]) {
    const response = await f.request("/api/store/preview", {
      headers: { "X-KFC-Native-Layout": version }
    });
    assert.equal(response.status, 200);
    const { storeSafe } = await response.json();
    const images = storeSafe.categoryResponse.products[0].media.images;
    const route = new URL(images[0].url).pathname;
    const head = await f.request(route, { method: "HEAD" });
    assert.equal(head.status, 200);
    assert.equal(head.headers.get("content-type"), "image/png");
    assert.equal((await head.arrayBuffer()).byteLength, 0);
    const result = await f.request(route);
    assert.equal(result.status, 200);
    const png = Buffer.from(await result.arrayBuffer());
    assert.equal(png.length, Number(head.headers.get("content-length")));
    const image = await require("sharp")(png).metadata();
    assert.deepEqual([image.format, image.width, image.height], ["png", 512, 512]);
  }
  assert.equal((await f.request("/api/art/unknown.png")).status, 404);
});
