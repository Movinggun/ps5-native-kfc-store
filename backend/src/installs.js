"use strict";

const fs = require("node:fs");
const fsp = require("node:fs/promises");
const path = require("node:path");
const crypto = require("node:crypto");
const { performance } = require("node:perf_hooks");
const { Writable } = require("node:stream");
const { pipeline, finished } = require("node:stream/promises");
const { verifyInside } = require("./catalog");

function bad(message, status) { throw Object.assign(new Error(message), { status }); }

function parseRange(header, size) {
  if (!header) return { start: 0, end: size - 1, partial: false };
  const match = /^bytes=(\d*)-(\d*)$/.exec(header);
  if (!match || (!match[1] && !match[2])) return null;
  let start, end;
  if (!match[1]) {
    const suffix = Number(match[2]);
    if (!Number.isSafeInteger(suffix) || suffix <= 0) return null;
    start = Math.max(0, size - suffix); end = size - 1;
  } else {
    start = Number(match[1]); end = match[2] ? Number(match[2]) : size - 1;
  }
  if (!Number.isSafeInteger(start) || !Number.isSafeInteger(end) ||
      start < 0 || start >= size || end < start) return null;
  return { start, end: Math.min(end, size - 1), partial: true };
}

function mergeRange(ranges, start, end) {
  const next = []; let inserted = false;
  for (const range of ranges) {
    if (range[1] < start) next.push(range);
    else if (end < range[0]) {
      if (!inserted) { next.push([start, end]); inserted = true; }
      next.push(range);
    } else { start = Math.min(start, range[0]); end = Math.max(end, range[1]); }
  }
  if (!inserted) next.push([start, end]);
  if (next.length > 4096) bad("Too many download ranges", 409);
  return next;
}

function accountDeliveredBytes(row, offset, size) {
  row.ranges = mergeRange(row.ranges, offset, offset + size);
  row.bytes = row.ranges.reduce((sum, range) => sum + range[1] - range[0], 0);
  // A socket can close after the last write callback but before the response
  // finishes. Keep the transfer incomplete until the finish event.
  row.phase = "downloading";
}

function pending(row) {
  return row && (row.phase === "queued" || row.phase === "downloading");
}

function accountFinishedResponse(row) {
  if (pending(row) && row.bytes >= row.total)
    row.phase = "submitted";
}

// The persisted byte ranges count each delivered byte once, including resumed
// requests. Measure their change in memory so a server restart never displays
// an old transfer rate as a live one.
function createTransferRateTracker(now = () => Date.now()) {
  const windows = new Map();
  return {
    record(id, before, after) {
      const stamp = now();
      let window = windows.get(id);
      if (!window || stamp - window.lastByteAt >= 5000 || after < before) {
        window = { at: stamp, bytes: before, lastByteAt: stamp,
          speedBytesPerSecond: 0 };
        windows.set(id, window);
      }
      if (after > before) window.lastByteAt = stamp;
      const elapsed = stamp - window.at;
      if (elapsed >= 1000) {
        const added = Math.max(0, after - window.bytes);
        window.speedBytesPerSecond = Math.max(0,
          Math.round(added / elapsed * 1000));
        window.at = stamp;
        window.bytes = after;
      }
    },
    get(id) {
      const window = windows.get(id);
      return window && now() - window.lastByteAt < 5000 ?
        window.speedBytesPerSecond : 0;
    },
    clear(id) { windows.delete(id); },
  };
}

// Carry fractional milliseconds between chunks. Rounding each 64 KiB chunk
// up to one millisecond would cap a 1000 Mb/s account near 65 MB/s.
function createTransferPacer(now = () => performance.now(),
    sleep = ms => new Promise(resolve => setTimeout(resolve, ms)),
    minSleepMs = 1) {
  const reservedUntil = new Map();
  return async function pace(ownerId, speedLimitMbps, bytes) {
    const bytesPerSecond = speedLimitMbps * 1_000_000 / 8;
    const stamp = now();
    const start = Math.max(stamp, reservedUntil.get(ownerId) || stamp);
    reservedUntil.set(ownerId, start + bytes / bytesPerSecond * 1000);
    const wait = start - stamp;
    // Accumulate short delays on the per-console deadline. A Windows timer
    // may sleep for a whole tick even when asked for only one millisecond.
    if (wait >= minSleepMs) await sleep(Math.floor(wait));
  };
}

function transferReadChunkBytes(speedLimitMbps) {
  // Keep low-speed accounts responsive to cancellation and progress polling.
  // Faster LAN transfers need fewer stream callbacks, range merges, and
  // per-chunk permission checks on the Node event loop.
  return speedLimitMbps >= 100 ? 256 * 1024 : 64 * 1024;
}

function createInstalls(state, catalog, config) {
  const keyFile = path.join(config.dataDirectory, "ticket-key.bin");
  if (!fs.existsSync(keyFile)) fs.writeFileSync(keyFile, crypto.randomBytes(32),
    { flag: "wx", mode: 0o600 });
  const key = fs.readFileSync(keyFile);
  if (key.length !== 32) throw new Error("Invalid ticket signing key");
  const pace = createTransferPacer(undefined, undefined,
    process.platform === "win32" ? 20 : 1);
  const active = new Map();
  const rates = createTransferRateTracker();
  function sign(payload) {
    const encoded = Buffer.from(JSON.stringify(payload)).toString("base64url");
    return `${encoded}.${crypto.createHmac("sha256", key).update(encoded).digest("base64url")}`;
  }
  function claims(ticket) {
    if (typeof ticket !== "string" || ticket.length > 1024 ||
        !/^[A-Za-z0-9_-]+\.[A-Za-z0-9_-]+$/.test(ticket)) return null;
    const [encoded, mac] = ticket.split(".");
    const expected = crypto.createHmac("sha256", key).update(encoded).digest();
    const actual = Buffer.from(mac, "base64url");
    if (actual.length !== expected.length || !crypto.timingSafeEqual(actual, expected)) return null;
    try {
      const data = JSON.parse(Buffer.from(encoded, "base64url").toString());
      return data.exp > Date.now() && typeof data.p === "string" &&
        typeof data.u === "string" && typeof data.j === "string" ? data : null;
    } catch { return null; }
  }
  function view(row) {
    return { id: row.id, packageId: row.packageId, name: row.name,
      platform: row.platform, mode: "http-ticket", phase: row.phase,
      status: row.phase === "downloading" ? "transferring" : row.phase,
      bytes: row.bytes, total: row.total,
      speedBytesPerSecond: row.phase === "downloading" && !row.stalled ?
        rates.get(row.id) : 0,
      progress: row.total ? Math.min(100, Math.floor(row.bytes * 100 / row.total)) : 0,
      stalled: !!row.stalled, canCancel: pending(row),
      error: row.error || "" };
  }
  async function start(packageId, owner) {
    const pkg = catalog.read().packages.get(packageId);
    if (!pkg) bad("Package not found", 404);
    let verified;
    try { verified = await verifyInside(pkg.file, config.packageDirectories); }
    catch { bad("Package file is unavailable", 503); }
    // A folder change can finish while the filesystem check is in flight.
    if (catalog.read().packages.get(packageId)?.file.full !== pkg.file.full)
      bad("Package source changed. Refresh the catalog and retry.", 409);
    const total = verified.stat.size;
    if (!Number.isSafeInteger(total) || total <= 0) bad("Invalid package size", 409);
    const id = crypto.randomUUID();
    const slowestBytesPerSecond = 1_000_000 / 8;
    const ttl = Math.max(30 * 60_000,
      total / slowestBytesPerSecond * 3000 + 60 * 60_000);
    const expiresAt = Date.now() + ttl;
    state.update(data => {
      data.jobs[id] = { id, ownerId: owner.consoleId, packageId,
        name: pkg.title, platform: pkg.platform, phase: "queued", bytes: 0,
        total, mtimeMs: verified.stat.mtimeMs, ranges: [], stalled: false, error: "",
        createdAt: Date.now() };
    });
    const token = sign({ p: packageId, u: owner.consoleId, j: id,
      exp: expiresAt, nonce: crypto.randomBytes(8).toString("hex") });
    return { mode: "http_ticket", packageId, jobId: id,
      expiresAt: new Date(expiresAt).toISOString(),
      filename: path.basename(pkg.file.file),
      url: `${config.origin}/api/packages/${packageId}/tickets/${token}/file.pkg` };
  }
  function job(id, owner) {
    const row = state.read().jobs[id];
    return row && row.ownerId === owner.consoleId ? view(row) : null;
  }
  function list(owner) {
    return Object.values(state.read().jobs).filter(row =>
      row.ownerId === owner.consoleId).sort((a, b) => b.createdAt - a.createdAt)
      .slice(0, 100).map(view);
  }
  function listAll() {
    // Pending jobs can block a folder change. Keep those controls reachable
    // even after more than 100 newer transfers have finished.
    let history = 0;
    return Object.values(state.read().jobs)
      .sort((a, b) => b.createdAt - a.createdAt)
      .filter(row => pending(row) || ++history <= 100)
      .map(row => ({ ...view(row), consoleId: row.ownerId }));
  }
  function cancel(id, owner) {
    const row = state.read().jobs[id];
    if (!row || row.ownerId !== owner.consoleId) return null;
    return cancelJob(id);
  }
  function cancelAsAdmin(id) {
    const row = state.read().jobs[id];
    if (!row) return null;
    const result = row.phase === "canceled" ? view(row) : cancelJob(id);
    return { ...result, consoleId: row.ownerId };
  }
  function cancelJob(id) {
    if (!pending(state.read().jobs[id])) bad("Install cannot be canceled", 409);
    const result = state.update(data => {
      data.jobs[id].phase = "canceled";
      data.jobs[id].stalled = false;
      data.jobs[id].error = "";
      return view(data.jobs[id]);
    });
    for (const response of active.get(id) || []) response.destroy();
    rates.clear(id);
    return result;
  }
  function record(id, offset, size) {
    const row = state.read().jobs[id];
    if (row?.phase === "submitted") return; // An overlapping request finished first.
    if (!pending(row)) bad("Download is no longer active", 409);
    const before = row.bytes;
    accountDeliveredBytes(row, offset, size);
    rates.record(id, before, row.bytes);
    row.stalled = false;
    row.error = "";
    if (Date.now() - (row.lastSavedAt || 0) >= 1000) {
      row.lastSavedAt = Date.now(); state.save();
    }
  }
  async function serve(req, res, packageId, ticket, ownerById) {
    const claim = claims(ticket);
    if (!claim || claim.p !== packageId) bad("Invalid or expired package ticket", 403);
    const owner = ownerById(claim.u);
    // State updates replace the whole in-memory object. A second queued install
    // or an admin change can therefore replace this job while a transfer runs.
    const jobId = claim.j;
    const currentRow = () => state.read().jobs[jobId];
    let row = currentRow();
    if (!owner || !owner.approved || owner.revoked ||
        !owner.permissions.includes("package.download") ||
        !row || row.ownerId !== claim.u || row.packageId !== packageId ||
        row.phase === "canceled" || row.phase === "failed")
      bad("Package ticket is unavailable", 403);
    const pkg = catalog.read().packages.get(packageId);
    if (!pkg) bad("Package not found", 404);
    let media;
    try { media = await verifyInside(pkg.file, config.packageDirectories); }
    catch {
      row = currentRow();
      if (pending(row)) {
        row.phase = "failed";
        row.error = "Package file is unavailable";
      }
      state.save();
      bad("Package file is unavailable", 503);
    }
    row = currentRow();
    if (!row || row.phase === "canceled" || row.phase === "failed")
      bad("Package ticket is unavailable", 403);
    if (catalog.read().packages.get(packageId)?.file.full !== pkg.file.full)
      bad("Package source changed. Refresh the catalog and retry.", 409);
    if (media.stat.size !== row.total || media.stat.mtimeMs !== row.mtimeMs) {
      const message = "Package changed since ticket was issued";
      if (pending(row)) {
        row.phase = "failed";
        row.error = message;
        state.save();
      }
      bad(message, 409);
    }
    const range = parseRange(req.headers.range, row.total);
    if (!range) {
      res.writeHead(416, { "Content-Range": `bytes */${row.total}`, "Accept-Ranges": "bytes" });
      return res.end();
    }
    const filename = path.basename(pkg.file.file).replace(/[\r\n"]/g, "_");
    const asciiFilename = filename.normalize("NFKD").replace(/[^\x20-\x7e]/g, "_")
      .replace(/[\\"]/g, "_");
    const headers = { "Content-Type": "application/octet-stream",
      "Content-Disposition": `attachment; filename="${asciiFilename}"; filename*=UTF-8''${encodeURIComponent(filename)}`,
      "Content-Length": range.end - range.start + 1, "Accept-Ranges": "bytes",
      "Cache-Control": "private, no-store", "X-Content-Type-Options": "nosniff",
      "Last-Modified": new Date(row.mtimeMs).toUTCString(),
      ETag: `"${packageId}-${row.total}-${Math.trunc(row.mtimeMs)}"` };
    if (range.partial) headers["Content-Range"] = `bytes ${range.start}-${range.end}/${row.total}`;
    res.writeHead(range.partial ? 206 : 200, headers);
    if (req.method === "HEAD") return res.end();
    if (!active.has(row.id)) active.set(row.id, new Set());
    active.get(row.id).add(res);
    let offset = range.start;
    const sink = new Writable({ write(chunk, _encoding, callback) {
      const current = ownerById(claim.u);
      if (!current || !current.approved || current.revoked ||
          !current.permissions.includes("package.download"))
        return callback(Object.assign(new Error("Download access revoked"), { status: 403 }));
      pace(current.consoleId, current.speedLimitMbps, chunk.length).then(() => {
        if (res.destroyed) return callback(new Error("Client disconnected"));
        res.write(chunk, writeError => {
          if (writeError || res.destroyed)
            return callback(writeError || new Error("Client disconnected"));
          try { record(jobId, offset, chunk.length); offset += chunk.length; callback(); }
          catch (cause) { callback(cause); }
        });
      }, callback);
    } });
    const disconnected = () => {
      if (!res.writableFinished) {
        const current = currentRow();
        if (pending(current)) {
          current.phase = "downloading";
          current.stalled = true;
          current.error = "Transfer interrupted; the client can resume";
          state.save();
        }
        sink.destroy(new Error("Client disconnected"));
      }
    };
    res.on("close", disconnected);
    let sourceError = false;
    const source = fs.createReadStream(media.full,
      { start: range.start, end: range.end,
        highWaterMark: transferReadChunkBytes(owner.speedLimitMbps) });
    source.on("error", cause => {
      // pipeline also destroys the source after a client disconnect. Only
      // filesystem errors establish that the package itself is unreadable.
      sourceError ||= ["EIO", "ENOENT", "EACCES", "EPERM", "EBADF"].includes(cause.code);
    });
    try {
      await pipeline(source, sink);
      const flushed = finished(res);
      res.end();
      await flushed;
      const current = currentRow();
      if (pending(current)) {
        accountFinishedResponse(current);
        current.stalled = false;
        current.error = "";
      }
    } catch (cause) {
      const current = currentRow();
      if (pending(current)) {
        if (sourceError) {
          current.phase = "failed";
          current.stalled = false;
          current.error = "Package file could not be read";
        } else {
          // Range requests can resume after a client disconnect. Preserve the
          // delivered byte ranges and surface a stalled transfer to the UI.
          current.phase = "downloading";
          current.stalled = true;
          current.error = "Transfer interrupted; the client can resume";
        }
      }
      throw cause;
    } finally {
      res.off("close", disconnected);
      state.save();
      active.get(jobId)?.delete(res);
      if (!active.get(jobId)?.size) {
        active.delete(jobId);
        if (currentRow()?.phase !== "downloading" || currentRow()?.stalled)
          rates.clear(jobId);
      }
    }
  }
  return { start, job, list, listAll, cancel, cancelAsAdmin, serve };
}

module.exports = { createInstalls, parseRange, mergeRange,
  accountDeliveredBytes, accountFinishedResponse, createTransferRateTracker,
  createTransferPacer, transferReadChunkBytes };
