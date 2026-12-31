"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const { EventEmitter } = require("node:events");
const test = require("node:test");
const { createCatalogWatcher } = require("../src/catalog-watch");
const { walkPkgs } = require("../src/pkg");

async function until(predicate, timeoutMs = 5000) {
  const deadline = Date.now() + timeoutMs;
  while (!predicate()) {
    if (Date.now() >= deadline) throw new Error("Timed out waiting for catalog watcher");
    await new Promise(resolve => setTimeout(resolve, 25));
  }
}

test("new package directories become watched and file changes trigger a scan", async () => {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-watch-"));
  let scans = 0;
  const watcher = createCatalogWatcher({ packageDirectories: new Map([["pkgs", root]]),
    scan: { maxDepth: 3 } }, async () => { scans++; return {}; },
  { debounceMs: 30 });
  try {
    await watcher.start();
    assert.equal(watcher.status().watchedDirectories, 1);
    const subdir = path.join(root, "PPSA04018-Compressed");
    await fs.mkdir(subdir);
    await until(() => watcher.status().watchedDirectories === 2 && scans > 0);
    const before = scans;
    await fs.writeFile(path.join(subdir, "PPSA04018.pkg"), "test");
    await until(() => scans > before);
    assert.ok(watcher.status().events > 0);
  } finally {
    watcher.close();
    await fs.rm(root, { recursive: true, force: true });
  }
});

test("a pending file gets another scan at its settle deadline", async () => {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-watch-retry-"));
  let scans = 0;
  const watcher = createCatalogWatcher({ packageDirectories: new Map([["pkgs", root]]),
    scan: { maxDepth: 0 } }, async () => { scans++; return {}; },
  { debounceMs: 10 });
  try {
    await watcher.start();
    watcher.observe({ nextPendingAt: Date.now() + 150 });
    await until(() => scans === 1);
    assert.equal(watcher.status().events, 0);
  } finally {
    watcher.close();
    await fs.rm(root, { recursive: true, force: true });
  }
});

test("watch coverage is capped while newly mounted roots can be recovered", async () => {
  const base = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-watch-root-"));
  const root = path.join(base, "packages");
  const watcher = createCatalogWatcher({ packageDirectories: new Map([["pkgs", root]]),
    scan: { maxDepth: 2 } }, async () => ({}), { maxWatchers: 1 });
  try {
    await watcher.start();
    assert.equal(watcher.status().watchedDirectories, 0);
    await fs.mkdir(path.join(root, "subdir"), { recursive: true });
    await watcher.resync();
    assert.equal(watcher.status().watchedDirectories, 1);
    assert.equal(watcher.status().unwatchedDirectories, 1);
  } finally {
    watcher.close();
    await fs.rm(base, { recursive: true, force: true });
  }
});

test("part-file writes do not schedule scans, while PKG changes and renames do", async () => {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-watch-filter-"));
  let notify;
  let scans = 0;
  const watcher = createCatalogWatcher({ packageDirectories: new Map([["pkgs", root]]),
    scan: { maxDepth: 0 } }, async () => { scans++; return {}; }, {
    debounceMs: 10,
    watchDirectory(_dir, _options, callback) {
      notify = callback;
      const fake = new EventEmitter();
      fake.close = () => {};
      return fake;
    }
  });
  try {
    await watcher.start();
    for (let i = 0; i < 15_000; i++)
      notify("change", "PPSA25286-Compressed.7z.part");
    await new Promise(resolve => setTimeout(resolve, 50));
    assert.equal(scans, 0);
    assert.equal(watcher.status().events, 0);
    for (let i = 0; i < 1000; i++) notify("change", "PPSA04018.pkg");
    await until(() => scans === 1);
    assert.equal(scans, 1, "a burst of package writes should coalesce to one scan");
    notify("rename", "PPSA04018-Compressed");
    await until(() => scans === 2);
    assert.equal(watcher.status().events, 1001);
  } finally {
    watcher.close();
    await fs.rm(root, { recursive: true, force: true });
  }
});

test("temporary extraction folders stay out of the catalog until renamed", async () => {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-watch-extract-"));
  const hidden = path.join(root, ".PPSA25286-Compressed.extract-123");
  const visible = path.join(root, "PPSA25286-Compressed");
  const filename = "PPSA25286.pkg";
  let scans = 0;
  const watcher = createCatalogWatcher({ packageDirectories: new Map([["pkgs", root]]),
    scan: { maxDepth: 2 } }, async () => { scans++; return {}; },
  { debounceMs: 30 });
  try {
    await fs.mkdir(hidden);
    await fs.writeFile(path.join(hidden, filename), "test");
    await watcher.start();
    assert.equal(watcher.status().watchedDirectories, 1);
    const before = [];
    for await (const pkg of walkPkgs(root)) before.push(pkg);
    assert.deepEqual(before, []);

    await fs.rename(hidden, visible);
    await until(() => watcher.status().watchedDirectories === 2 && scans > 0);
    const after = [];
    for await (const pkg of walkPkgs(root)) after.push(pkg);
    assert.deepEqual(after, [path.join(visible, filename)]);
  } finally {
    watcher.close();
    await fs.rm(root, { recursive: true, force: true });
  }
});
