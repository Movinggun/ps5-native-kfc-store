"use strict";

const fs = require("node:fs");
const fsp = require("node:fs/promises");
const path = require("node:path");

// fs.watch is advisory: network mounts and exhausted inotify limits can miss
// events. The server keeps its periodic scan as the recovery path.
function createCatalogWatcher(config, onChange,
    { debounceMs = 250, maxWatchers = 4096,
      watchDirectory = fs.watch } = {}) {
  const roots = [...config.packageDirectories.values()].map(root => path.resolve(root));
  const maxDepth = config.scan.maxDepth;
  const watched = new Map();
  let closed = false;
  let timer = null;
  let retry = null;
  let reconciling = null;
  let running = false;
  let dirty = false;
  let events = 0;
  let errors = 0;
  let lastEventAt = null;
  let discoveredDirectories = 0;

  async function directories() {
    const found = new Set();
    // Breadth-first coverage keeps every configured root and its direct
    // children watched if the operating system limits directory watches.
    const queue = roots.map(dir => ({ dir, depth: 0 }));
    for (let index = 0; index < queue.length; index++) {
      const { dir, depth } = queue[index];
      try {
        // Match walkPkgs: a configured root may itself be a symlink to a
        // mounted volume, but symlinks encountered below it are ignored.
        const stat = depth === 0 ? await fsp.stat(dir) : await fsp.lstat(dir);
        if (!stat.isDirectory() || (depth > 0 && stat.isSymbolicLink())) continue;
        found.add(dir);
        if (depth >= maxDepth) continue;
        const entries = await fsp.readdir(dir, { withFileTypes: true });
        for (const entry of entries)
          if (entry.isDirectory() && !entry.name.startsWith("."))
            queue.push({ dir: path.join(dir, entry.name), depth: depth + 1 });
      } catch (cause) {
        // A missing/unreadable subtree is handled by the periodic scan.
        if (cause.code !== "ENOENT") errors++;
      }
    }
    return found;
  }

  function schedule(delay = debounceMs) {
    if (closed) return;
    if (timer) clearTimeout(timer);
    timer = setTimeout(() => {
      timer = null;
      void drain();
    }, Math.max(0, delay));
    timer.unref?.();
  }

  function changed(eventType, filename) {
    if (closed) return;
    // Archive extraction can write a .part file thousands of times. Only a
    // .pkg write can change the catalog; keep rename events so a new folder
    // or a completed .part -> .pkg promotion is discovered immediately.
    if (eventType === "change" && filename != null &&
        !/\.pkg$/i.test(String(filename))) return;
    events = Math.min(events + 1, Number.MAX_SAFE_INTEGER);
    lastEventAt = Date.now();
    dirty = true;
    if (retry) { clearTimeout(retry); retry = null; }
    schedule();
  }

  function resync() {
    if (closed) return Promise.resolve();
    if (reconciling) return reconciling;
    reconciling = (async () => {
      const found = await directories();
      if (closed) return;
      discoveredDirectories = found.size;
      const selected = new Set([...found].slice(0, maxWatchers));
      for (const [dir, watcher] of watched)
        if (!selected.has(dir)) { watcher.close(); watched.delete(dir); }
      for (const dir of selected) {
        if (watched.has(dir)) continue;
        try {
          const watcher = watchDirectory(dir, { persistent: false }, changed);
          watcher.on("error", () => {
            errors++;
            watcher.close();
            watched.delete(dir);
            // Retry attachment on the routine interval. Immediate retry can
            // spin forever on a mount that does not support notifications.
          });
          watched.set(dir, watcher);
        } catch { errors++; }
      }
    })().finally(() => { reconciling = null; });
    return reconciling;
  }

  function scheduleRetry(nextPendingAt) {
    if (retry) clearTimeout(retry);
    retry = null;
    if (closed || !Number.isFinite(nextPendingAt) || nextPendingAt <= 0)
      return;
    retry = setTimeout(() => {
      retry = null;
      dirty = true;
      schedule(0);
    }, Math.max(100, Math.min(2_147_483_647, nextPendingAt - Date.now() + 50)));
    retry.unref?.();
  }

  function observe(result) {
    // An initial or periodic scan can encounter a file that is still being
    // copied even when no watcher event arrived. Revisit it at settle time.
    scheduleRetry(result?.nextPendingAt);
  }

  async function drain() {
    if (closed || running || !dirty) return;
    running = true;
    dirty = false;
    try {
      await resync();
      if (closed) return;
      const result = await onChange();
      observe(result);
    } catch (cause) {
      errors++;
      console.warn("Catalog watcher refresh failed:", cause);
    } finally {
      running = false;
      if (dirty && !closed) schedule();
    }
  }

  function close() {
    closed = true;
    if (timer) clearTimeout(timer);
    if (retry) clearTimeout(retry);
    for (const watcher of watched.values()) watcher.close();
    watched.clear();
  }

  return { start: resync, resync, observe, close,
    status: () => ({ watchedDirectories: watched.size, events, errors,
      unwatchedDirectories: Math.max(0, discoveredDirectories - watched.size),
      lastEventAt }) };
}

module.exports = { createCatalogWatcher };
