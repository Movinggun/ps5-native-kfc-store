"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const { createCatalogScanner } = require("../src/catalog-scan");

test("catalog scan reports the earliest pending package retry time", async () => {
  const temporary = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-scan-pending-"));
  try {
    const packages = path.join(temporary, "packages");
    const artwork = path.join(temporary, "artwork");
    await fs.mkdir(packages);
    const first = path.join(packages, "first.pkg");
    const second = path.join(packages, "second.pkg");
    await fs.writeFile(first, "incomplete");
    await fs.writeFile(second, "incomplete");
    const now = Date.now();
    await fs.utimes(first, new Date(now - 1000), new Date(now - 1000));
    await fs.utimes(second, new Date(now), new Date(now));
    const firstStat = await fs.stat(first);
    const scanner = createCatalogScanner({
      packageDirectories: new Map([["test", packages]]),
      generatedArtworkDirectory: artwork,
      artworkDirectories: new Map([["scanned", artwork]]),
      scan: { settleSeconds: 5, maxDepth: 2 }
    });

    const initial = await scanner.scan();
    assert.equal(initial.stats.pending, 2);
    assert.equal(initial.stats.nextPendingAt, firstStat.mtimeMs + 5000);
    assert.equal(scanner.status().nextPendingAt, initial.stats.nextPendingAt);

    await fs.rm(first);
    await fs.rm(second);
    const cleared = await scanner.scan();
    assert.equal(cleared.stats.pending, 0);
    assert.equal(cleared.stats.nextPendingAt, null);
  } finally {
    await fs.rm(temporary, { recursive: true, force: true });
  }
});
