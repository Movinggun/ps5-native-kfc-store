"use strict";

const fs = require("node:fs/promises");
const { constants } = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");
const sharp = require("sharp");

const PRODUCT_ID = /^KF0000-KFCB00000_00-[0-9A-F]{16}$/;
const SHA256 = /^[a-f0-9]{64}$/;
const FILE = /^([a-z0-9][a-z0-9-]{0,60})-([a-f0-9]{16})-(hero|feature|thumbnail|panel|browse)\.png$/;
const FILE_V2 = /^([a-z0-9][a-z0-9-]{0,41})-([a-f0-9]{16})-([0-9]{3,4}x[0-9]{3,4})-v2-([a-f0-9]{16})\.png$/;
const PNG_SIGNATURE = Buffer.from("89504e470d0a1a0a", "hex");
const VARIANTS = Object.freeze({
  hero: { type: "PROMO_HERO", width: 1920, height: 1080 },
  feature: { type: "PROMO_FEATURE", width: 772, height: 294 },
  thumbnail: { type: "PROMO_THUMBNAIL", width: 236, height: 133 },
  panel: { type: "PROMO_PANEL", width: 1576, height: 600 },
  browse: { type: "PROMO_BROWSE", width: 370, height: 209 }
});
const LEGACY_PROMO_TYPES = new Set(Object.values(VARIANTS).map(spec => spec.type));
const V2_SIZES = Object.freeze(Object.fromEntries([
  [1920, 1080], [1920, 658], [1920, 418], [1576, 600],
  [1576, 360], [1576, 300], [877, 658], [772, 579], [772, 294],
  [520, 280], [520, 200], [504, 504], [424, 127], [418, 418],
  [370, 555], [370, 370], [370, 209], [236, 236], [236, 133]
].map(([width, height]) => [`${width}x${height}`, { width, height }])));
const MAX_FILE = 16 * 1024 * 1024;
const MAX_V2_FILE = 2 * 1024 * 1024;
const MAX_TOTAL = 64 * 1024 * 1024;

function digest(bytes) {
  return crypto.createHash("sha256").update(bytes).digest("hex");
}

async function readRegular(file, max) {
  const info = await fs.lstat(file);
  if (!info.isFile() || info.size < 1 || info.size > max) {
    throw new TypeError("campaign file is unavailable or too large");
  }
  const handle = await fs.open(file, constants.O_RDONLY | (constants.O_NOFOLLOW || 0));
  try {
    const opened = await handle.stat();
    if (!opened.isFile() || opened.size !== info.size) {
      throw new TypeError("campaign file changed while opening");
    }
    const bytes = await handle.readFile();
    if (bytes.length !== info.size) throw new TypeError("campaign file size changed");
    return bytes;
  } finally { await handle.close(); }
}

function exactKeys(object, keys) {
  return !!object && typeof object === "object" && !Array.isArray(object) &&
    Object.keys(object).length === keys.length &&
    keys.every(key => Object.hasOwn(object, key));
}

function sourceUrl(value, origin, kind = "hero") {
  if (typeof value !== "string" || value.length > 2000) return false;
  let url;
  try { url = new URL(value); } catch { return false; }
  return url.origin === origin && !url.username && !url.password && !url.hash &&
    (new RegExp(`^/api/art/[a-f0-9]{24}-${kind}\\.png$`).test(url.pathname) &&
      (url.search === "" || url.search === "?v=2") ||
      new RegExp(`^/api/art/(?:PPSA|CUSA)\\d{5}\\.${kind}\\.(?:png|jpe?g|webp)$`, "i")
        .test(url.pathname) && !url.search);
}

function validateManifest(manifest, origin) {
  if (manifest?.schemaVersion === 2) return validateManifestV2(manifest, origin);
  if (!exactKeys(manifest, ["schemaVersion", "projectionSha256", "entries"]) ||
      manifest.schemaVersion !== 1 || !SHA256.test(manifest.projectionSha256) ||
      !Array.isArray(manifest.entries) || manifest.entries.length < 1 ||
      manifest.entries.length > 24) throw new TypeError("invalid campaign manifest");
  const entries = new Map();
  const filenames = new Set();
  for (const entry of manifest.entries) {
    if (!exactKeys(entry, ["productId", "title", "source", "files"]) ||
        !PRODUCT_ID.test(entry.productId) || entries.has(entry.productId) ||
        typeof entry.title !== "string" || !entry.title.trim() ||
        entry.title.length > 200 ||
        !exactKeys(entry.source, ["url", "width", "height", "sha256"]) ||
        !sourceUrl(entry.source.url, origin) ||
        !Number.isInteger(entry.source.width) || entry.source.width < 1 ||
        entry.source.width > 8192 ||
        !Number.isInteger(entry.source.height) || entry.source.height < 1 ||
        entry.source.height > 8192 || !SHA256.test(entry.source.sha256) ||
        !exactKeys(entry.files, Object.keys(VARIANTS))) {
      throw new TypeError("invalid campaign entry");
    }
    for (const [variant, expected] of Object.entries(VARIANTS)) {
      const file = entry.files[variant];
      const match = FILE.exec(file?.file || "");
      if (!exactKeys(file, ["file", "width", "height", "bytes", "sha256"]) ||
          !match || match[2] !== entry.productId.slice(-16).toLowerCase() ||
          match[3] !== variant || filenames.has(file.file) ||
          file.width !== expected.width || file.height !== expected.height ||
          !Number.isInteger(file.bytes) || file.bytes < 100 ||
          file.bytes > MAX_FILE || !SHA256.test(file.sha256)) {
        throw new TypeError("invalid campaign image record");
      }
      filenames.add(file.file);
    }
    entries.set(entry.productId, entry);
  }
  return entries;
}

function validV2Source(source, origin, kind) {
  return exactKeys(source, ["url", "width", "height", "sha256"]) &&
    (sourceUrl(source.url, origin, kind) ||
      enrichedProjectionUrl(source.url, origin, kind)) &&
    Number.isInteger(source.width) && source.width > 0 &&
    source.width <= 8192 && Number.isInteger(source.height) &&
    source.height > 0 && source.height <= 8192 && SHA256.test(source.sha256);
}

function enrichedProjectionUrl(value, origin, kind) {
  if (typeof value !== "string") return false;
  let url;
  try { url = new URL(value); } catch { return false; }
  const size = kind === "hero" ? "1920x1080" : "512x512";
  return url.origin === origin && !url.username && !url.password &&
    !url.search && !url.hash &&
    new RegExp(`^/api/enriched-art/[a-f0-9]{64}-${size}\\.png$`).test(url.pathname);
}

function validateManifestV2(manifest, origin) {
  if (!exactKeys(manifest,
      ["schemaVersion", "style", "projectionSha256", "entries"]) ||
      manifest.style !== "clean-game-art" ||
      !SHA256.test(manifest.projectionSha256) ||
      !Array.isArray(manifest.entries) || manifest.entries.length < 1 ||
      manifest.entries.length > 24) {
    throw new TypeError("invalid clean campaign manifest");
  }
  const entries = new Map();
  const filenames = new Set();
  for (const entry of manifest.entries) {
    if (!exactKeys(entry, ["productId", "title", "source", "files"]) ||
        !PRODUCT_ID.test(entry.productId) || entries.has(entry.productId) ||
        typeof entry.title !== "string" || !entry.title.trim() ||
        entry.title.length > 200 ||
        !exactKeys(entry.source, ["hero", "cover"]) ||
        !validV2Source(entry.source.hero, origin, "hero") ||
        !validV2Source(entry.source.cover, origin, "cover") ||
        !exactKeys(entry.files, Object.keys(V2_SIZES))) {
      throw new TypeError("invalid clean campaign entry");
    }
    for (const [size, expected] of Object.entries(V2_SIZES)) {
      const file = entry.files[size];
      const match = FILE_V2.exec(file?.file || "");
      if (!exactKeys(file, ["file", "width", "height", "bytes", "sha256"]) ||
          !match || match[2] !== entry.productId.slice(-16).toLowerCase() ||
          match[3] !== size || match[4] !== file.sha256?.slice(0, 16) ||
          filenames.has(file.file) || file.width !== expected.width ||
          file.height !== expected.height || !Number.isInteger(file.bytes) ||
          file.bytes < 100 || file.bytes > MAX_V2_FILE ||
          !SHA256.test(file.sha256)) {
        throw new TypeError("invalid clean campaign image record");
      }
      filenames.add(file.file);
    }
    entries.set(entry.productId, entry);
  }
  return entries;
}

async function readCampaign(dir, origin, sourceDir, enrichedDir,
    resolveLocalArt = null) {
  const manifest = JSON.parse(await readRegular(path.join(dir, "manifest.json"), 512 * 1024));
  const entries = validateManifest(manifest, origin);
  const clean = manifest.schemaVersion === 2;
  const files = new Map();
  let total = 0;
  for (const entry of entries.values()) {
    if (sourceDir) {
      for (const sourceRecord of clean ?
        [entry.source.hero, entry.source.cover] : [entry.source]) {
        const sourcePath = new URL(sourceRecord.url).pathname;
        const enriched = sourcePath.startsWith("/api/enriched-art/");
        if (enriched && !enrichedDir)
          throw new TypeError("enriched campaign source directory is unavailable");
        const sourceName = path.basename(sourcePath);
        // Scanned package art may be stored under a configured metadata root
        // rather than the generated artwork directory. Resolve the same
        // catalog reference used by /api/art before validating its bytes.
        let sourceFile = path.join(enriched ? enrichedDir : sourceDir, sourceName);
        if (!enriched && resolveLocalArt &&
            /^(?:PPSA|CUSA)\d{5}\.(?:hero|cover)\.(?:png|jpe?g|webp)$/i.test(sourceName)) {
          sourceFile = await resolveLocalArt(sourceName);
          if (!sourceFile) throw new TypeError("campaign source art is unavailable");
        }
        const source = await readRegular(sourceFile, MAX_FILE);
        const sourceImage = await sharp(source,
          { limitInputPixels: 16 * 1024 * 1024 }).metadata();
        const extension = path.extname(sourceName).slice(1).toLowerCase();
        const expectedFormat = ["jpg", "jpeg"].includes(extension) ? "jpeg" : extension;
        if (digest(source) !== sourceRecord.sha256 ||
            sourceImage.format !== expectedFormat || sourceImage.pages > 1 ||
            sourceImage.width !== sourceRecord.width ||
            sourceImage.height !== sourceRecord.height) {
          throw new TypeError("campaign source art changed");
        }
      }
    }
    for (const [variant, expected] of Object.entries(clean ? V2_SIZES : VARIANTS)) {
      const record = entry.files[variant];
      total += record.bytes;
      if (total > MAX_TOTAL) throw new RangeError("campaign artwork exceeds total size bound");
      const bytes = await readRegular(path.join(dir, record.file),
        clean ? MAX_V2_FILE : MAX_FILE);
      if (bytes.length !== record.bytes || digest(bytes) !== record.sha256 ||
          !bytes.subarray(0, 8).equals(PNG_SIGNATURE)) {
        throw new TypeError("campaign image failed integrity check");
      }
      const image = await sharp(bytes, { limitInputPixels: 16 * 1024 * 1024 }).metadata();
      if (image.format !== "png" || image.width !== expected.width ||
          image.height !== expected.height) {
        throw new TypeError("campaign image has unexpected dimensions");
      }
      files.set(record.file, bytes);
    }
  }
  return { schemaVersion: manifest.schemaVersion, entries, files };
}

function createCampaignArt({ dir, origin, sourceDir, enrichedDir }) {
  if (typeof dir !== "string" || !dir || typeof origin !== "string") {
    throw new TypeError("campaign directory and art origin are required");
  }
  const parsed = new URL(origin);
  if (!["http:", "https:"].includes(parsed.protocol) || parsed.username ||
      parsed.password || parsed.pathname !== "/" || parsed.search || parsed.hash) {
    throw new TypeError("campaign art origin must be a plain HTTP(S) origin");
  }
  let pending;
  let loaded = null;
  const load = () => readCampaign(path.resolve(dir), parsed.origin,
    sourceDir ? path.resolve(sourceDir) : null,
    enrichedDir ? path.resolve(enrichedDir) : null);
  async function snapshot() {
    if (!pending) pending = load()
      .catch(() => null).then(current => {
        // A staged manifest may arrive after the service starts. Retry on
        // the next request without exposing a partially written campaign.
        if (!current) pending = null;
        else loaded = current;
        return current;
      });
    return pending;
  }
  async function reload() {
    // A failed replacement must leave the previous verified campaign live.
    try {
      const next = await load();
      pending = Promise.resolve(next);
      loaded = next;
      return next;
    } catch { return null; }
  }
  async function image(name) {
    if (!FILE.test(name || "") && !FILE_V2.test(name || "")) return null;
    const current = await snapshot();
    return current?.files.get(name) || null;
  }
  function apply(storeSafe) {
    const current = loaded;
    if (!current) return storeSafe;
    const pages = storeSafe?.categoryPages;
    if (!Array.isArray(pages)) return storeSafe;
    function decorate(product) {
      const entry = current.entries.get(product.id);
      if (!entry || !["base", "update"].includes(product.packageKind) ||
          product.name !== entry.title ||
          !Array.isArray(product.media?.images) ||
          !product.media.images.some(item =>
            item.type === "HERO_BANNER" && (item.url ===
              (current.schemaVersion === 2 ? entry.source.hero.url : entry.source.url) ||
              current.schemaVersion === 2 &&
                enrichedProjectionUrl(item.url, parsed.origin, "hero")))) {
        return product;
      }
      if (current.schemaVersion === 2) {
        if (!product.media.images.some(item =>
          item.type === "GAMEHUB_COVER_ART" &&
          (item.url === entry.source.cover.url ||
            enrichedProjectionUrl(item.url, parsed.origin, "cover")))) return product;
        const bySize = {};
        for (const size of Object.keys(V2_SIZES)) {
          bySize[size] = `${parsed.origin}/api/campaign-art/${entry.files[size].file}`;
        }
        const posterUrl = bySize["504x504"];
        const images = product.media.images.filter(image =>
          !LEGACY_PROMO_TYPES.has(image.type)).map(image =>
          image.type === "GAMEHUB_COVER_ART" || image.type === "MASTER" ?
            { ...image, url: posterUrl } : image);
        return { ...product, media: { ...product.media, images },
          campaignArtwork: { version: 2, bySize } };
      }
      const images = product.media.images.slice();
      for (const [variant, spec] of Object.entries(VARIANTS)) {
        images.push({
          type: spec.type,
          url: `${parsed.origin}/api/campaign-art/${entry.files[variant].file}`,
          metadata: {}
        });
      }
      if (images.length > 8) return product;
      return { ...product, media: { ...product.media, images } };
    }
    const updatedPages = pages.map(page => ({ ...page,
      products: page.products.map(decorate) }));
    return { ...storeSafe, categoryResponse: updatedPages[0],
      categoryPages: updatedPages };
  }
  return { snapshot, reload, image, apply };
}

module.exports = { createCampaignArt, validateManifest, readCampaign,
  VARIANTS, V2_SIZES };
