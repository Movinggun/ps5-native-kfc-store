"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs/promises");
const os = require("node:os");
const path = require("node:path");
const test = require("node:test");
const sharp = require("sharp");
const { inspectPkg, classify, parseSfo, detectPkgPlatform } = require("../src/pkg");
const { createCatalog } = require("../src/catalog");
const { createApp } = require("../src/server");

const content = titleId => "UP0001-" + titleId + "_00-SAMPLE0000000001";
const ps4 = content("CUSA12345");
const ps5 = content("PPSA12345");

// Synthetic metadata tables only. Buffers represent non-terminated binary fields.
function sfo(fields) {
  const pairs = Object.entries(fields);
  const header = Buffer.alloc(20 + pairs.length * 16);
  header.writeUInt32BE(0x00505346);
  header.writeUInt32LE(0x101, 4);
  header.writeUInt32LE(header.length, 8);
  header.writeUInt32LE(pairs.length, 16);
  let keys = "", offset = 0;
  const values = [];
  for (const [index, [name, value]] of pairs.entries()) {
    const pos = 20 + index * 16;
    const integer = typeof value === "number";
    const data = integer ? Buffer.alloc(4) : Buffer.isBuffer(value) ? value : Buffer.from(value + "\0");
    if (integer) data.writeUInt32LE(value);
    const size = Math.ceil(data.length / 4) * 4;
    header.writeUInt16LE(keys.length, pos);
    header.writeUInt16LE(integer ? 0x0404 : Buffer.isBuffer(value) ? 0x0004 : 0x0204, pos + 2);
    header.writeUInt32LE(data.length, pos + 4);
    header.writeUInt32LE(size, pos + 8);
    header.writeUInt32LE(offset, pos + 12);
    keys += name + "\0";
    values.push(data, Buffer.alloc(size - data.length));
    offset += size;
  }
  const names = Buffer.alloc(Math.ceil(keys.length / 4) * 4);
  names.write(keys);
  header.writeUInt32LE(header.length + names.length, 12);
  return Buffer.concat([header, names, ...values]);
}

function cnt(contentId, records = [], type = 0x1a) {
  const entries = records.map(([id, data, name]) => ({ id, data, name }));
  let names = "\0";
  for (const entry of entries) {
    if (!entry.name) continue;
    entry.nameOffset = names.length;
    names += entry.name + "\0";
  }
  if (names.length > 1) entries.unshift({ id: 0x200, data: Buffer.from(names) });
  const header = Buffer.alloc(0x100 + entries.length * 32);
  header.writeUInt32BE(0x7f434e54);
  header.writeUInt32BE(1, 4);
  header.writeUInt32BE(entries.length, 0x10);
  header.writeUInt32BE(0x100, 0x18);
  header.write(contentId, 0x40);
  header.writeUInt32BE(type, 0x74);
  let offset = header.length;
  for (const [index, entry] of entries.entries()) {
    const pos = 0x100 + index * 32;
    header.writeUInt32BE(entry.id, pos);
    header.writeUInt32BE(entry.nameOffset || 0, pos + 4);
    header.writeUInt32BE(offset, pos + 16);
    header.writeUInt32BE(entry.data.length, pos + 20);
    offset += entry.data.length;
  }
  return Buffer.concat([header, ...entries.map(entry => entry.data)]);
}

function fih(records = []) {
  const header = Buffer.alloc(0x100);
  header.writeUInt32BE(0x7f464948);
  header.writeBigUInt64LE(BigInt(header.length), 0x58);
  const json = { titleId: "PPSA12345", contentId: ps5, applicationCategoryType: 0,
    localizedParameters: { "en-US": { titleName: "PS5 Sample" } } };
  return Buffer.concat([header, cnt(ps5, [[0x2000, Buffer.from(JSON.stringify(json))], ...records])]);
}

function image(width, format = "png") {
  return sharp({ create: { width, height: 12, channels: 3, background: "#317d63" } })
    .toFormat(format).toBuffer();
}

async function fixture(t) {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), "kfc-metadata-"));
  const art = path.join(root, "art");
  t.after(() => fs.rm(root, { recursive: true, force: true }));
  return { root, art, async inspect(data, options) {
    const file = path.join(root, "sample.pkg");
    await fs.writeFile(file, data);
    return inspectPkg(file, "sample.pkg", await fs.stat(file), art, options);
  } };
}

test("PS4 SFO text, category, version and unnamed artwork take precedence", async t => {
  const { inspect, art } = await fixture(t);
  const meta = sfo({ TITLE_01: Buffer.from("Localized sample"), TITLE_00: "Secondary",
    CONTENT_ID: ps4, APP_VER: "01.09", VERSION: "01.00", SYSTEM_VER: 0x09000000,
    CATEGORY: "gde", RESERVED: Buffer.from([0xff, 0x80]) });
  assert.equal(parseSfo(meta).RESERVED, undefined);
  const icon = await image(18), hero = await image(24);
  const data = cnt("", [[0x1000, meta], [0x1008, Buffer.alloc(4)], [0x1201, hero],
    [0x1200, icon], [0x1220, hero], [0x1240, icon]], 0x1b);
  const parsed = await inspect(data);
  assert.equal(parsed.metadataStatus, "parsed");
  assert.equal(parsed.titleId, "CUSA12345");
  assert.equal(parsed.title, "Localized sample");
  assert.equal(parsed.kind, "base");
  assert.equal(parsed.version, "01.09");
  assert.equal(parsed.minimumFirmware, "9.00");
  assert.equal(parsed.coverUrl, "/api/art/" + parsed.id + "-cover.png");
  assert.equal(parsed.heroUrl, "/api/art/" + parsed.id + "-hero.png?v=2");
  assert.deepEqual(await fs.readFile(path.join(art, parsed.id + "-cover.png")), icon);
  assert.deepEqual(await fs.readFile(path.join(art, parsed.id + "-hero.png")), hero);
  assert.equal((await inspect(data, { includeArtwork: false })).coverUrl, "");
  assert.equal(classify("base.pkg", "PS4", { CATEGORY: "gp" }, { cntContentType: 0x1b }), "update");
  const second = await inspect(cnt(ps4, [[0x1000, sfo({ TITLE_00: "Other sample", TITLE_ID: "cusa12345",
    APP_VER: "00.00", VERSION: "02.00" })]]));
  assert.equal(second.version, "02.00");
  assert.equal(second.title, "Other sample");
  assert.equal(second.titleId, "CUSA12345");
});

test("invalid artwork falls through to localized JPEG and alternate WebP art", async t => {
  const { inspect, art } = await fixture(t);
  const bad = Buffer.from("ffd8ff0000000000", "hex");
  const truncated = Buffer.from("89504e470d0a1a0a", "hex");
  const parsed = await inspect(cnt(ps4, [[0x1000, sfo({ TITLE: "Sample" })],
    [0x1200, bad], [0x1203, await image(20, "jpeg")], [0x1220, truncated], [0x1240, await image(38, "webp")]]));
  for (const [kind, width] of [["cover", 20], ["hero", 38]]) {
    const meta = await sharp(path.join(art, parsed.id + "-" + kind + ".png")).metadata();
    assert.equal(meta.format, "png");
    assert.equal(meta.width, width);
  }
});

test("PS5 uses named artwork only and prefers pic0 over pic1", async t => {
  const { inspect, art } = await fixture(t);
  const preferred = await image(22), alternate = await image(26);
  const base = [[0x1200, preferred], [0x1220, alternate, "APP0\\sce_sys\\PIC1.PNG"]];
  const parsed = await inspect(fih([...base, [0x1241, await image(36, "jpeg"), "sce_sys/pic0.jpg"],
    [0x1240, preferred, "sce_sys/pic0.png"]]));
  assert.equal(parsed.coverUrl, "");
  const hero = path.join(art, parsed.id + "-hero.png");
  assert.deepEqual(await fs.readFile(hero), preferred);
  await inspect(fih(base));
  assert.deepEqual(await fs.readFile(hero), alternate);
});

test("only identified PS4 add-ons and patches can omit metadata", async t => {
  const { inspect } = await fixture(t);
  for (const [type, kind] of [[0x1b, "dlc"], [0x1c, "dlc"], [0x1e, "update"]]) {
    const parsed = await inspect(cnt(ps4, [], type));
    assert.equal(parsed.metadataStatus, "parsed");
    assert.equal(parsed.kind, kind);
    assert.equal(parsed.titleId, "CUSA12345");
  }
  for (const data of [cnt(ps4), cnt(ps4, [], 0xff), cnt(ps5, [], 0x1b),
    cnt(content("BREW12345"), [], 0x1b), cnt("CUSA12345", [], 0x1b),
    cnt(ps4, [[0x1000, Buffer.alloc(0)]], 0x1b), cnt(ps4, [[0x1000, Buffer.alloc(12)]], 0x1b),
    cnt(ps4, [[0x500, Buffer.alloc(12)]], 0x1b).subarray(0, -1)]) {
    assert.notEqual((await inspect(data)).metadataStatus, "parsed");
  }
});

test("source previews use file signatures and report short or unknown files", async t => {
  const { root } = await fixture(t);
  const file = path.join(root, "CUSA12345.pkg");
  assert.equal(await detectPkgPlatform(file), "unknown");
  for (const [hex, platform] of [["7f434e54", "PS4"], ["7f464948", "PS5"],
    ["7f4c4948", "PS5"], ["7f43", "unknown"], ["00000000", "unknown"]]) {
    await fs.writeFile(file, Buffer.from(hex, "hex"));
    assert.equal(await detectPkgPlatform(file), platform);
  }
});

test("manual catalogs reject ambiguous platform IDs and mismatched case", () => {
  const catalog = createCatalog({ packageDirectories: new Map([["test", "."]]) });
  function compile(platform, titleId, contentId = content(titleId)) {
    return catalog.compile({ version: 1, games: [{ id: "sample", title: "Sample", platform,
      packages: [{ type: "base", file: { directory: "test", file: "a.pkg" }, titleId, contentId }] }] });
  }
  for (const [platform, titleId] of [["PS4", "PPSA12345"], ["PS4", "WXYZ12345"],
    ["PS5", "CUSA12345"], ["PS5", "BREW12345"], ["PS4", "brew12345"]])
    assert.throws(() => compile(platform, titleId), /Title ID/);
  assert.throws(() => compile("PS4", "CUSA12345", content("cusa12345")), /content ID/);
  assert.throws(() => compile("PS4", "BREW12345", ps4), /content ID/);
});

test("authenticated admin catalog and Store preview show both platforms and exclude ambiguous IDs", async t => {
  const { root, art } = await fixture(t);
  const ps4Dir = path.join(root, "ps4"), ps5Dir = path.join(root, "ps5");
  await fs.mkdir(ps4Dir);
  await fs.mkdir(ps5Dir);
  await fs.writeFile(path.join(ps5Dir, "sample.pkg"), fih());
  await fs.writeFile(path.join(ps4Dir, "sample.pkg"), cnt(ps4, [
    [0x1000, sfo({ TITLE: "PS4 Sample", TITLE_ID: "CUSA12345", CATEGORY: "gd" })], [0x1200, await image(32)]
  ]));
  await fs.writeFile(path.join(ps4Dir, "extra.pkg"), cnt(ps4, [], 0x1b));
  for (const id of ["BREW12345", "WXYZ12345", "PPSA12345", "cusa00001"]) {
    await fs.writeFile(path.join(ps4Dir, id + ".pkg"), cnt(content(id),
      [[0x1000, sfo({ TITLE: "Example", TITLE_ID: id, CATEGORY: "gd" })]]));
  }
  await fs.writeFile(path.join(ps4Dir, "BREW00001.pkg"), cnt(content("BREW00001"),
    [[0x1000, sfo({ TITLE: "No ID" })]]));
  const adminToken = "A".repeat(32);
  const app = createApp({ dataDirectory: path.join(root, "data"), catalogFile: path.join(root, "catalog.json"),
    origin: "http://127.0.0.1:4205", adminToken, autoApproveConsoles: false, defaultSpeedLimitMbps: 1000,
    packageDirectories: new Map([["ps4", ps4Dir], ["ps5", ps5Dir]]),
    generatedArtworkDirectory: art, artworkDirectories: new Map([["scanned", art]]),
    artworkEnrichment: false, campaignArtwork: false,
    scan: { enabled: true, intervalSeconds: 300, settleSeconds: 0, maxDepth: 2 } });
  await new Promise(resolve => app.server.listen(0, "127.0.0.1", resolve));
  try {
    await Promise.all([app.watchReady, app.initialScan]);
    const url = "http://127.0.0.1:" + app.server.address().port;
    const headers = { Authorization: "Bearer " + adminToken, "X-KFC-Native-Layout": "2" };
    const admin = await fetch(url + "/api/admin/catalog", { headers });
    assert.equal(admin.status, 200);
    const { catalog } = await admin.json();
    assert.deepEqual(catalog.games.map(game => game.id).sort(), ["BREW12345", "CUSA12345", "PPSA12345"]);
    const game = catalog.games.find(game => game.id === "CUSA12345");
    assert.deepEqual(game.packages.map(pkg => pkg.type).sort(), ["base", "dlc"]);
    assert.equal(game.cover.directory, "scanned");
    const preview = await fetch(url + "/api/store/preview", { headers });
    assert.equal(preview.status, 200);
    const { storeSafe } = await preview.json();
    const products = storeSafe.categoryPages.flatMap(page => page.products);
    assert.deepEqual(products.flatMap(product => product.targetPlatforms).sort(), ["PS4", "PS4", "PS4", "PS5"]);
  } finally {
    app.server.closeAllConnections();
    await new Promise(resolve => app.server.close(resolve));
  }
});
