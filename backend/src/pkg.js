"use strict";

const fsp = require("node:fs/promises");
const path = require("node:path");
const crypto = require("node:crypto");

const MAX_ENTRIES = 4096;
const MAX_METADATA = 1_000_000;
// The NAS's PS5 Home artwork is 3840x2160 PNG and can be almost 16 MB.
const MAX_ART = 16 * 1024 * 1024;
const PNG_MAGIC = Buffer.from("89504e470d0a1a0a", "hex");
const JPEG_MAGIC = Buffer.from("ffd8ff", "hex");
const PS4_ART_IDS = { icon0: 0x1200, pic1: 0x1220, pic0: 0x1240 };
const PS4_CONTENT_TYPES = new Map([[0x1b, "dlc"], [0x1c, "dlc"], [0x1e, "update"]]);
const PS4_HEADER_CONTENT_ID = /^[A-Z0-9]{6}-CUSA\d{5}_\d{2}-[A-Z0-9]{16}$/;
const ART_NAME = /^(?:(?:(?:image0|app0)\/)?sce_sys\/)?(icon0|pic0|pic1)\.(png|jpe?g|webp)$/;

function platformFromMagic(magic) {
  if (magic === "7f464948" || magic === "7f4c4948") return "PS5";
  if (magic === "7f434e54") return "PS4";
  return "unknown";
}

// Folder previews read only the signature. Full indexing also validates metadata.
async function detectPkgPlatform(fullPath) {
  let handle;
  try {
    handle = await fsp.open(fullPath, "r");
    const header = Buffer.alloc(4);
    const { bytesRead } = await handle.read(header, 0, header.length, 0);
    return platformFromMagic(header.toString("hex", 0, bytesRead));
  } catch { return "unknown"; }
  finally { await handle?.close(); }
}

function validTitleId(platform, titleId) {
  if (typeof titleId !== "string") return false;
  if (platform === "PS5") return /^PPSA\d{5}$/.test(titleId);
  return platform === "PS4" && /^(?:CUSA|BREW)\d{5}$/.test(titleId);
}

function validContentId(contentId, titleId, kind) {
  if (typeof contentId !== "string" || !/^[\x21-\x7e]{17,47}$/.test(contentId) ||
      contentId[6] !== "-" || contentId[16] !== "_") return false;
  // Some add-ons and updates refer to a different title. Require a direct
  // match for every newly supported BREW ID and all base packages.
  return (kind !== "base" && !titleId.startsWith("BREW")) || contentId.slice(7, 16) === titleId;
}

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
  if (count > 512 || 20 + count * 16 > keysOffset ||
      keysOffset > valuesOffset || valuesOffset > data.length) return {};
  const result = {};
  for (let i = 0; i < count; i++) {
    const pos = 20 + i * 16;
    const keyPos = keysOffset + data.readUInt16LE(pos);
    const format = data.readUInt16LE(pos + 2);
    const dataLength = data.readUInt32LE(pos + 4);
    const valuePos = valuesOffset + data.readUInt32LE(pos + 12);
    if (keyPos >= valuesOffset || valuePos + dataLength > data.length || dataLength > MAX_METADATA) continue;
    const keyEnd = data.indexOf(0, keyPos);
    if (keyEnd < 0 || keyEnd >= valuesOffset) continue;
    const key = data.subarray(keyPos, keyEnd).toString("utf8");
    // Some authors store text without a trailing NUL in binary fields.
    if (format === 0x0204 || (format === 0x0004 &&
        /^(?:TITLE(?:_\d\d)?|TITLE_ID|CONTENT_ID|CATEGORY|APP_VER|VERSION|DESCRIPTION)$/.test(key)))
      result[key] = nulAscii(data.subarray(valuePos, valuePos + dataLength));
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
    if (["gd", "gde", "gdc", "gdd", "gda", "gdo", "bd", "gc", "wt"].includes(category)) return "base";
    if (!category && PS4_CONTENT_TYPES.has(signals.cntContentType))
      return PS4_CONTENT_TYPES.get(signals.cntContentType);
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

function* artCandidates(entries, platform, target) {
  const stems = target === "cover" ? ["icon0"] :
    platform === "PS5" ? ["pic0", "pic1"] : ["pic1", "pic0"];
  for (const stem of stems) {
    const named = new Map();
    for (const entry of entries) {
      if (!entry.name) continue;
      const match = ART_NAME.exec(entry.name.replaceAll("\\", "/").toLowerCase());
      if (match?.[1] === stem && !named.has(match[2])) named.set(match[2], entry);
    }
    for (const ext of ["png", "jpg", "jpeg", "webp"])
      if (named.has(ext)) yield named.get(ext);
    // PS4 containers can omit the name table. Prefer the default image
    // before trying a localized variant in the same block of 32 IDs.
    if (platform !== "PS4") continue;
    const first = PS4_ART_IDS[stem];
    const primary = entries.find(entry => !entry.name && entry.id === first);
    if (primary) yield primary;
    const variant = entries.find(entry => !entry.name && entry.id > first && entry.id < first + 32);
    if (variant) yield variant;
  }
}

async function artPng(bytes) {
  if (bytes.subarray(0, 8).equals(PNG_MAGIC))
    return bytes.length >= 33 && bytes.toString("latin1", 12, 16) === "IHDR" ? bytes : null;
  const webp = bytes.toString("latin1", 0, 4) === "RIFF" && bytes.toString("latin1", 8, 12) === "WEBP";
  if (!webp && !bytes.subarray(0, 3).equals(JPEG_MAGIC)) return null;
  try {
    const sharp = require("sharp");
    const png = await sharp(bytes, { limitInputPixels: 32 * 1024 * 1024, failOn: "error" })
      .png().toBuffer();
    return png.length <= MAX_ART ? png : null;
  } catch { return null; }
}

async function extractArt(handle, entries, containerOffset, fileSize, artDir, id, platform, target) {
  let bytes;
  for (const entry of artCandidates(entries, platform, target)) {
    if (entry.size < 8 || entry.size > MAX_ART) continue;
    bytes = await artPng(await readAt(handle, containerOffset + entry.offset, entry.size, fileSize));
    if (bytes) break;
  }
  if (!bytes) return "";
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
    result.platform = platformFromMagic(magic);
    let containerOffset;
    if (magic === "7f464948") {
      result.packageType = header[5] === 0x80 ? "official" : "fake";
      containerOffset = Number(header.readBigUInt64LE(0x58));
    } else if (magic === "7f4c4948") {
      result.packageType = "fake";
      containerOffset = Number(header.readBigUInt64LE(0x30));
    } else if (result.platform === "PS4") {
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
      cntContentType: cnt.readUInt32BE(0x74),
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
      result.title = meta.TITLE || meta.TITLE_01 || meta.TITLE_00 || result.title;
      result.description = String(meta.DESCRIPTION || "").trim().slice(0, 5000);
      // Only a structured SFO title field can opt a scanned title into BREW.
      // A filename alone is never evidence of that namespace.
      const sfoTitleId = /^(?:CUSA|PPSA)\d{5}$/i.test(meta.TITLE_ID) ?
        meta.TITLE_ID.toUpperCase() : meta.TITLE_ID;
      result.titleId = sfoTitleId || titleIdFrom(meta.CONTENT_ID) || result.titleId;
      result.contentId = meta.CONTENT_ID || result.contentId;
      const preferAppVersion = String(meta.CATEGORY).toLowerCase() === "gp" ||
        (result.platform === "PS4" && meta.APP_VER !== "00.00");
      result.version = String(preferAppVersion ?
        meta.APP_VER || meta.VERSION || "" : meta.VERSION || meta.APP_VER || "");
      result.metadataStatus = Object.keys(meta).length ? "parsed" : "filename";
    } else if (!paramSfo && !paramJson && result.platform === "PS4" &&
        PS4_CONTENT_TYPES.has(signals.cntContentType) && PS4_HEADER_CONTENT_ID.test(result.contentId) &&
        entries.every(entry => entry.offset + entry.size <= stat.size)) {
      // Only recognized PS4 add-ons and patches may rely on the header alone.
      // A present but unreadable metadata entry must never use this fallback.
      result.titleId = result.contentId.slice(7, 16);
      result.metadataStatus = "parsed";
    }
    result.kind = classify(relativePath, result.platform, meta, signals);
    result.minimumFirmware = firmwareVersion(result.platform, meta);
    if (includeArtwork) {
      result.coverUrl = await extractArt(handle, entries, containerOffset, stat.size, artDir, id, result.platform, "cover");
      result.heroUrl = await extractArt(handle, entries, containerOffset, stat.size, artDir, id, result.platform, "hero");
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

module.exports = { stableId, inspectPkg, walkPkgs, detectPkgPlatform, titleIdFrom,
  validTitleId, validContentId, classify, parseSfo, firmwareVersion };
