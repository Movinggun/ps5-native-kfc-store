"use strict";

const fsp = require("node:fs/promises");
const path = require("node:path");
const crypto = require("node:crypto");

const MAX_ENTRIES = 4096;
const MAX_METADATA = 1_000_000;
// The NAS's PS5 Home artwork is 3840x2160 PNG and can be almost 16 MB.
const MAX_ART = 16 * 1024 * 1024;
const PNG_MAGIC = Buffer.from("89504e470d0a1a0a", "hex");

function stableId(relativePath) {
  return crypto.createHash("sha256").update(relativePath.replaceAll("\\", "/").toLowerCase()).digest("hex").slice(0, 24);
}

async function readAt(handle, offset, length, fileSize) {
  if (!Number.isSafeInteger(offset) || !Number.isSafeInteger(length) ||
      offset < 0 || length < 0 || offset + length > fileSize) {
    throw new Error("Package metadata offset is outside file");
  }
  const output = Buffer.alloc(length);
  let done = 0;
  while (done < length) {
    const { bytesRead } = await handle.read(output, done, length - done, offset + done);
    if (!bytesRead) throw new Error("Package metadata ended early");
    done += bytesRead;
  }
  return output;
}

function nulAscii(value) {
  return value.toString("utf8").split("\0", 1)[0].trim();
}

function titleIdFrom(value) {
  const match = String(value || "").match(/(?:PPSA|CUSA)\d{5}/i);
  return match ? match[0].toUpperCase() : "";
}

function cleanFilename(name) {
  return path.basename(name, ".pkg")
    .replace(/(?:[A-Z]{2}\d{4}-)?(?:PPSA|CUSA)\d{5}[_\w-]*/gi, " ")
    .replace(/\[[^\]]*\]/g, " ")
    .replace(/[._-]+/g, " ")
    .replace(/\b(?:DUPLEX|FPKG|PS5|PS4|PKG)\b/gi, " ")
    .replace(/\s+/g, " ").trim() || path.basename(name, ".pkg");
}

function parseSfo(data) {
  if (data.subarray(0, 4).toString("hex") !== "00505346" || data.length < 20) return {};
  const keysOffset = data.readUInt32LE(8);
  const valuesOffset = data.readUInt32LE(12);
  const count = data.readUInt32LE(16);
  if (count > 512 || 20 + count * 16 > data.length) return {};
  const result = {};
  for (let i = 0; i < count; i++) {
    const pos = 20 + i * 16;
    const keyPos = keysOffset + data.readUInt16LE(pos);
    const format = data.readUInt16LE(pos + 2);
    const dataLength = data.readUInt32LE(pos + 4);
    const valuePos = valuesOffset + data.readUInt32LE(pos + 12);
    if (keyPos >= data.length || valuePos + dataLength > data.length || dataLength > MAX_METADATA) continue;
    const keyEnd = data.indexOf(0, keyPos);
    if (keyEnd < 0) continue;
    const key = data.subarray(keyPos, keyEnd).toString("utf8");
    if (format === 0x0204) result[key] = nulAscii(data.subarray(valuePos, valuePos + dataLength));
    else if (format === 0x0404 && dataLength >= 4) result[key] = data.readUInt32LE(valuePos);
  }
  return result;
}

function preferredTitle(meta) {
  const local = meta.localizedParameters || {};
  const language = local.defaultLanguage || "en-US";
  return (local[language] || local["en-US"] || Object.values(local).find(v => v && v.titleName) || {}).titleName || "";
}

function firmwareVersion(platform, meta) {
  const isPS5 = platform === "PS5";
  const value = isPS5 ? meta.requiredSystemSoftwareVersion : meta.SYSTEM_VER;
  let parts;
  if (typeof value === "number" && Number.isInteger(value) && value > 0 && value <= 0xffffffff) {
    parts = value.toString(16).padStart(8, "0").slice(0, 4).match(/../g);
  } else if (typeof value === "string") {
    const text = value.trim();
    const encoded = /^0x([\da-f]{8}|[\da-f]{16})$/i.exec(text);
    if (encoded) {
      const bytes = encoded[1];
      if (!isPS5 && bytes.length !== 8) return "";
      parts = bytes.slice(0, isPS5 && bytes.length === 16 ? 8 : 4).match(/../g);
    } else if (/^\d{1,2}(?:\.\d{1,2}){1,3}$/.test(text)) {
      parts = text.split(".");
    }
  }
  if (!parts || parts.some(part => !/^\d+$/.test(part)) || Number(parts[0]) === 0) return "";
  while (parts.length > 2 && Number(parts.at(-1)) === 0) parts.pop();
  return [String(Number(parts[0])), ...parts.slice(1).map(part => part.padStart(2, "0"))].join(".");
}

function classify(relativePath, platform, meta, signals = {}) {
  const category = String(meta.CATEGORY || meta.category || "").toLowerCase();
  // PS4 param.sfo CATEGORY describes the package itself. Bundled base games can
  // also carry patch-looking CNT flags and app/playgo-chunk.dat (for example a
  // base package with an included update), so those signals cannot override it.
  if (platform === "PS4") {
    if (category === "gp") return "update";
    if (category === "ac" || category === "al" || category === "addcont") return "dlc";
    if (["gd", "bd", "gc", "wt"].includes(category)) return "base";
  }
  if (signals.isLih || (signals.contentFlags & 0x40100000) ||
      signals.hasPlaygoPatch || signals.hasDeltaPatch ||
      (signals.cntType & 0xff) === 0x1e ||
      (signals.cntType & 0xff000000) === 0x41000000 ||
      category === "gp") return "update";
  const name = relativePath.replaceAll("\\", "/").toLowerCase();
  if (/(^|\/)dlc\//.test(name)) return "dlc";
  if (platform === "PS5" && meta.applicationCategoryType !== undefined &&
      Number(meta.applicationCategoryType) !== 0) return "dlc";
  if (platform === "PS5" && (signals.cntType & 0xff) === 1 && !signals.hasBaseAppMetadata)
    return "dlc";
  if (/(^|[\/._\s-])(dlc|addon|add-on|unlocker|expansion)([\/._\s-]|$)/.test(name) &&
      !signals.hasBaseAppMetadata) return "dlc";
  if (/(^|[\/._\s-])(update|patch)([\/._\s-]|$)/.test(name)) return "update";
  return "base";
}

async function extractArt(handle, entries, containerOffset, fileSize, artDir, id, filename, target) {
  const entry = entries.find(e => {
    const name = e.name.replaceAll("\\", "/").toLowerCase();
    return name === filename || name === `sce_sys/${filename}` ||
      name === `image0/sce_sys/${filename}` || name === `app0/sce_sys/${filename}`;
  });
  if (!entry || entry.size < 8 || entry.size > MAX_ART) return "";
  const bytes = await readAt(handle, containerOffset + entry.offset, entry.size, fileSize);
  if (!bytes.subarray(0, 8).equals(PNG_MAGIC)) return "";
  await fsp.mkdir(artDir, { recursive: true });
  const name = `${id}-${target}.png`;
  const destination = path.join(artDir, name);
  const temporary = `${destination}.${crypto.randomUUID()}.tmp`;
  try {
    await fsp.writeFile(temporary, bytes, { flag: "wx" });
    await fsp.rename(temporary, destination);
  } finally { await fsp.rm(temporary, { force: true }); }
  // The path remains stable for existing clients, while the revision query
  // invalidates cached launch-splash artwork from older catalog scans.
  return `/api/art/${name}${target === "hero" ? "?v=2" : ""}`;
}

async function inspectPkg(fullPath, relativePath, stat, artDir, {
  includeArtwork = true, id = stableId(relativePath)
} = {}) {
  const result = {
    id, path: fullPath, relativePath, size: stat.size, mtimeMs: stat.mtimeMs,
    platform: "unknown", titleId: titleIdFrom(relativePath),
    contentId: "", title: cleanFilename(relativePath), description: "", version: "", minimumFirmware: "",
    kind: "base", packageType: "unknown", coverUrl: "", heroUrl: "",
    metadataStatus: "filename"
  };
  const handle = await fsp.open(fullPath, "r");
  try {
    const header = await readAt(handle, 0, Math.min(256, stat.size), stat.size);
    const magic = header.subarray(0, 4).toString("hex");
    let containerOffset;
    if (magic === "7f464948") {
      result.platform = "PS5";
      result.packageType = header[5] === 0x80 ? "official" : "fake";
      containerOffset = Number(header.readBigUInt64LE(0x58));
    } else if (magic === "7f4c4948") {
      result.platform = "PS5";
      result.packageType = "fake";
      containerOffset = Number(header.readBigUInt64LE(0x30));
    } else if (magic === "7f434e54") {
      result.platform = "PS4";
      result.packageType = (header.readUInt32BE(4) & 0x80000000) ? "official" : "fake";
      containerOffset = 0;
    } else {
      result.metadataStatus = "unsupported";
      return result;
    }
    const cnt = await readAt(handle, containerOffset, 128, stat.size);
    if (cnt.subarray(0, 4).toString("hex") !== "7f434e54") {
      result.metadataStatus = "encrypted";
      return result;
    }
    const count = cnt.readUInt32BE(0x10);
    const tableOffset = cnt.readUInt32BE(0x18);
    if (count > MAX_ENTRIES || tableOffset > 64 * 1024 * 1024) throw new Error("Invalid package entry table");
    result.contentId = nulAscii(cnt.subarray(0x40, 0x70));
    result.titleId = titleIdFrom(result.contentId) || result.titleId;
    const table = await readAt(handle, containerOffset + tableOffset, count * 32, stat.size);
    const entries = [];
    for (let i = 0; i < count; i++) {
      const p = i * 32;
      entries.push({
        id: table.readUInt32BE(p), nameOffset: table.readUInt32BE(p + 4),
        offset: table.readUInt32BE(p + 16), size: table.readUInt32BE(p + 20),
        name: ""
      });
    }
    const nameEntry = entries.find(e => e.id === 512);
    let names = Buffer.alloc(0);
    if (nameEntry && nameEntry.size <= MAX_METADATA)
      names = await readAt(handle, containerOffset + nameEntry.offset, nameEntry.size, stat.size);
    for (const entry of entries) {
      if (entry.nameOffset >= names.length) continue;
      const end = names.indexOf(0, entry.nameOffset);
      if (end >= 0) entry.name = names.subarray(entry.nameOffset, end).toString("utf8");
    }
    const signals = {
      isLih: magic === "7f4c4948",
      cntType: cnt.readUInt32BE(4),
      contentFlags: cnt.readUInt32BE(0x78),
      hasPlaygoPatch: entries.some(e => e.id === 0x1008 || e.name === "app/playgo-chunk.dat"),
      hasDeltaPatch: entries.some(e => e.id === 0x0407 || e.id === 0x0408 ||
        e.name === "target-deltainfo.dat" || e.name === "origin-deltainfo.dat"),
      hasBaseAppMetadata: false
    };
    const paramJson = entries.find(e => e.id === 8192) || entries.find(e => e.name === "param.json");
    const paramSfo = entries.find(e => e.id === 4096) || entries.find(e => e.name === "param.sfo");
    let meta = {};
    if (paramJson && paramJson.size > 0 && paramJson.size <= MAX_METADATA) {
      const data = await readAt(handle, containerOffset + paramJson.offset, paramJson.size, stat.size);
      meta = JSON.parse(data.toString("utf8"));
      signals.hasBaseAppMetadata = ["applicationDrmType", "applicationCategoryType", "contentBadgeType"]
        .some(key => Object.hasOwn(meta, key));
      result.title = preferredTitle(meta) || result.title;
      const localized = meta.localizedParameters || {};
      const localizedValue = localized[localized.defaultLanguage] || localized["en-US"] || {};
      result.description = String(localizedValue.description || localizedValue.shortDescription ||
        meta.description || meta.shortDescription || "").trim().slice(0, 5000);
      result.titleId = titleIdFrom(meta.titleId) || result.titleId;
      result.contentId = meta.contentId || result.contentId;
      result.version = String(meta.contentVersion || "");
      result.metadataStatus = "parsed";
    } else if (paramSfo && paramSfo.size > 0 && paramSfo.size <= MAX_METADATA) {
      const data = await readAt(handle, containerOffset + paramSfo.offset, paramSfo.size, stat.size);
      meta = parseSfo(data);
      result.title = meta.TITLE || result.title;
      result.description = String(meta.DESCRIPTION || "").trim().slice(0, 5000);
      result.titleId = titleIdFrom(meta.TITLE_ID) || result.titleId;
      result.contentId = meta.CONTENT_ID || result.contentId;
      result.version = String(String(meta.CATEGORY).toLowerCase() === "gp" ?
        meta.APP_VER || meta.VERSION || "" : meta.VERSION || meta.APP_VER || "");
      result.metadataStatus = Object.keys(meta).length ? "parsed" : "filename";
    }
    result.kind = classify(relativePath, result.platform, meta, signals);
    result.minimumFirmware = firmwareVersion(result.platform, meta);
    if (includeArtwork) {
      result.coverUrl = await extractArt(handle, entries, containerOffset, stat.size, artDir, id, "icon0.png", "cover");
      result.heroUrl = await extractArt(handle, entries, containerOffset, stat.size, artDir, id,
        result.platform === "PS5" ? "pic0.png" : "pic1.png", "hero");
    }
    return result;
  } finally {
    await handle.close();
  }
}

async function* walkPkgs(root, maxDepth = 10, onDirectoryError) {
  async function* visit(dir, depth) {
    if (depth > maxDepth) return;
    let entries;
    try { entries = await fsp.readdir(dir, { withFileTypes: true }); }
    catch (error) {
      if (depth === 0 || !onDirectoryError) throw error;
      onDirectoryError(dir, error);
      return;
    }
    for (const entry of entries) {
      const full = path.join(dir, entry.name);
      // Downloaders commonly extract into hidden temporary directories and
      // rename the completed directory into place. Never index a PKG there.
      if (entry.isDirectory() && !entry.name.startsWith("."))
        yield* visit(full, depth + 1);
      else if (entry.isFile() && /\.pkg$/i.test(entry.name)) yield full;
    }
  }
  yield* visit(root, 0);
}

module.exports = { stableId, inspectPkg, walkPkgs, titleIdFrom, classify, parseSfo,
  firmwareVersion };
