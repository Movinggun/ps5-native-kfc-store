"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs/promises");
const http = require("node:http");
const os = require("node:os");
const path = require("node:path");
const crypto = require("node:crypto");
const { createInstalls, transferReadChunkBytes } = require("../src/installs");

test("larger LAN chunks preserve ranged bytes and unique progress", async () => {
  assert.equal(transferReadChunkBytes(10), 64 * 1024);
  assert.equal(transferReadChunkBytes(1000), 256 * 1024);

  const directory = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-install-stream-"));
  const bytes = crypto.randomBytes(1024 * 1024 + 127);
  await fs.writeFile(path.join(directory, "game.pkg"), bytes);
  let data = { jobs: {} };
  const state = { read: () => data, save() {}, update(change) {
    const next = structuredClone(data);
    const result = change(next);
    data = next;
    return result;
  } };
  const packageId = "a".repeat(24);
  const catalog = { read: () => ({ packages: new Map([[packageId, {
    title: "Test game", platform: "PS5",
    file: { directory: "packages", file: "game.pkg",
      full: path.join(directory, "game.pkg") }
  }]]) }) };
  const config = { dataDirectory: directory, origin: "http://127.0.0.1",
    packageDirectories: new Map([["packages", directory]]) };
  const owner = { consoleId: "test-console", approved: true, revoked: false,
    permissions: ["package.download"], speedLimitMbps: 1000 };
  const installs = createInstalls(state, catalog, config);
  const server = http.createServer((req, res) => {
    const match = /^\/api\/packages\/([a-f0-9]{24})\/tickets\/([^/]+)\/file\.pkg$/
      .exec(new URL(req.url, "http://localhost").pathname);
    if (!match) { res.writeHead(404); res.end(); return; }
    installs.serve(req, res, match[1], match[2], () => owner)
      .catch(() => { if (!res.headersSent) res.writeHead(500); res.end(); });
  });
  try {
    await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
    const ticket = await installs.start(packageId, owner);
    const url = `http://127.0.0.1:${server.address().port}${new URL(ticket.url).pathname}`;
    async function getRange(start, end) {
      return new Promise((resolve, reject) => {
        http.get(url, { headers: { Range: `bytes=${start}-${end}` } }, res => {
          const chunks = [];
          res.on("data", chunk => chunks.push(chunk));
          res.on("end", () => resolve({ status: res.statusCode,
            contentRange: res.headers["content-range"],
            body: Buffer.concat(chunks) }));
          res.on("error", reject);
        }).on("error", reject);
      });
    }
    const first = await getRange(12_345, 800_000);
    assert.equal(first.status, 206);
    assert.equal(first.contentRange, `bytes 12345-800000/${bytes.length}`);
    assert.deepEqual(first.body, bytes.subarray(12_345, 800_001));
    const overlap = await getRange(750_000, 1_000_000);
    assert.equal(overlap.status, 206);
    assert.deepEqual(overlap.body, bytes.subarray(750_000, 1_000_001));
    assert.equal(state.read().jobs[ticket.jobId].bytes, 1_000_001 - 12_345);
  } finally {
    server.closeAllConnections();
    await new Promise(resolve => server.close(resolve));
    await fs.rm(directory, { recursive: true, force: true });
  }
});
