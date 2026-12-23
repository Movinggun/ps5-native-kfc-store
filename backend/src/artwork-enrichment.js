"use strict";

// Optional public artwork enrichment. The catalog never waits for a provider:
// a scan starts refresh in the background and selection reads only this cache.
const fs = require("node:fs/promises");
const fsSync = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");
const { EventEmitter } = require("node:events");
const sharp = require("sharp");

const SCHEMA = 1;
const MAX_IMAGE_BYTES = 12 * 1024 * 1024;
const MAX_PIXELS = 32 * 1024 * 1024;
const CHECK_MS = 30 * 24 * 60 * 60 * 1000;
const RETRY_MS = 24 * 60 * 60 * 1000;
const VARIANTS = Object.freeze({ cover: { width: 512, height: 512 },
  hero: { width: 1920, height: 1080 } });
const FILE = /^[a-f0-9]{64}-(?:512x512|1920x1080)\.png$/;
const TITLE_ID = /^(?:PPSA\d{5}|CUSA\d{5})$/;

function hash(value) {
  return crypto.createHash("sha256").update(value).digest("hex");
}
function canonicalTitle(value) {
  return String(value || "").normalize("NFKC").replace(/[®™©]/g, "")
    .replace(/\b(?:PS4|PS5)\b$/i, "").replace(/[^\p{L}\p{N}]+/gu, " ")
    .trim().replace(/\s+/g, " ").toLowerCase();
}
function edition(value) {
  const text = canonicalTitle(value);
  const match = /\b(?:complete|gold|deluxe|ultimate|enhanced|remastered|definitive|game of the year|goty) edition\b/.exec(text);
  return match?.[0] || "base";
}
function baseContentIds(game) {
  return [...new Set((game.base || [])
    .filter(pkg => pkg.platform === game.platform)
    .map(pkg => String(pkg.contentId || "").toUpperCase())
    .filter(Boolean))].sort();
}
function identity(game) {
  return hash(JSON.stringify({ id: game.id, titleId: game.titleId || game.id,
    title: canonicalTitle(game.title), platform: game.platform,
    edition: edition(game.title), contentIds: baseContentIds(game) }));
}
function officialHost(hostname) {
  return hostname === "playstation.com" || hostname.endsWith(".playstation.com") ||
    hostname === "image.api.playstation.com" || hostname === "gmedia.playstation.com";
}
function safeUrl(raw, { page = false } = {}) {
  try {
    const url = new URL(raw);
    if (url.protocol !== "https:" || url.username || url.password || url.hash ||
        !officialHost(url.hostname.toLowerCase())) return null;
    if (page && !/(?:^|\.)playstation\.com$/i.test(url.hostname)) return null;
    return url.href;
  } catch { return null; }
}
function candidateStatus(game, item) {
  if (!item || typeof item !== "object") return "invalid";
  const titleId = game.titleId || game.id;
  if (!TITLE_ID.test(titleId) || item.titleId !== titleId ||
      item.platform !== game.platform || item.confidence !== "exact" ||
      !["title-id", "content-id"].includes(item.matchBasis)) return "identity";
  if (item.matchBasis === "content-id" &&
      (!item.contentId || !baseContentIds(game).includes(item.contentId))) return "identity";
  if (canonicalTitle(item.title) !== canonicalTitle(game.title) ||
      edition(item.title) !== edition(game.title) ||
      (item.edition && canonicalTitle(item.edition) !== canonicalTitle(edition(game.title))))
    return "title";
  if (!["square", "wide"].includes(item.kind) ||
      !safeUrl(item.url) || !safeUrl(item.sourcePage, { page: true })) return "source";
  return "exact";
}
function selectCandidates(game, candidates) {
  const exact = (Array.isArray(candidates) ? candidates : candidates ? [candidates] : [])
    .filter(candidate => candidateStatus(game, candidate) === "exact");
  const selected = {};
  const ambiguous = [];
  for (const [kind, type] of [["cover", "square"], ["hero", "wide"]]) {
    const choices = [...new Map(exact.filter(c => c.kind === type).map(c => [c.url, c])).values()];
    if (choices.length === 1) selected[kind] = choices[0];
    else if (choices.length > 1) ambiguous.push(kind);
  }
  return { selected, ambiguous };
}
async function fetchBounded(url, fetcher, timeoutMs) {
  let current = url;
  for (let hop = 0; hop < 4; hop++) {
    const signal = AbortSignal.timeout(timeoutMs);
    const response = await fetcher(current, { redirect: "manual", signal,
      headers: { Accept: "image/png,image/jpeg,image/webp" } });
    if ([301, 302, 303, 307, 308].includes(response.status)) {
      current = safeUrl(new URL(response.headers.get("location") || "", current).href);
      if (!current) throw new Error("Artwork redirected outside official hosts");
      continue;
    }
    const contentType = (response.headers.get("content-type") || "").split(";", 1)[0].trim();
    if (!response.ok || !/^image\/(?:png|jpe?g|webp)$/i.test(contentType))
      throw new Error("Official artwork did not return a supported image");
    const length = Number(response.headers.get("content-length") || 0);
    if (length > MAX_IMAGE_BYTES) throw new Error("Official artwork exceeds byte limit");
    const chunks = [];
    let total = 0;
    for await (const chunk of response.body) {
      total += chunk.length;
      if (total > MAX_IMAGE_BYTES) throw new Error("Official artwork exceeds byte limit");
      chunks.push(chunk);
    }
    return Buffer.concat(chunks);
  }
  throw new Error("Too many official artwork redirects");
}
async function writeImmutable(file, bytes, digest) {
  try { await fs.writeFile(file, bytes, { flag: "wx" }); }
  catch (error) {
    if (error.code !== "EEXIST") throw error;
    const existing = await fs.readFile(file);
    if (hash(existing) !== digest) throw new Error("Artwork cache hash mismatch");
  }
}
async function materialize(dir, kind, item, fetcher, timeoutMs) {
  const bytes = await fetchBounded(item.url, fetcher, timeoutMs);
  const metadata = await sharp(bytes, { limitInputPixels: MAX_PIXELS,
    failOn: "error" }).metadata();
  if (metadata.pages && metadata.pages > 1 || !["png", "jpeg", "webp"].includes(metadata.format))
    throw new Error("Unsupported official artwork encoding");
  const { width, height } = metadata;
  if (!width || !height || width * height > MAX_PIXELS) throw new Error("Official artwork has invalid dimensions");
  const ratio = width / height;
  if (kind === "cover" && (width < 500 || height < 500 || ratio < 0.98 || ratio > 1.02))
    throw new Error("Official cover is not a high-resolution square");
  if (kind === "hero" && (width < 1280 || height < 720 || ratio < 1.75 || ratio > 1.80))
    throw new Error("Official hero is not a high-resolution 16:9 image");
  const sourceSha256 = hash(bytes);
  const ext = metadata.format === "jpeg" ? "jpg" : metadata.format;
  const sourceFile = `${sourceSha256}.${ext}`;
  await fs.mkdir(path.join(dir, "sources"), { recursive: true });
  await writeImmutable(path.join(dir, "sources", sourceFile), bytes, sourceSha256);
  const size = VARIANTS[kind];
  const output = await sharp(bytes, { limitInputPixels: MAX_PIXELS, failOn: "error" })
    .resize(size.width, size.height, { fit: "cover" })
    .png({ compressionLevel: 9 }).toBuffer();
  const variantSha256 = hash(output);
  const file = `${variantSha256}-${size.width}x${size.height}.png`;
  await fs.mkdir(path.join(dir, "variants"), { recursive: true });
  await writeImmutable(path.join(dir, "variants", file), output, variantSha256);
  return { provider: item.provider, sourcePage: item.sourcePage, url: item.url,
    titleId: item.titleId, contentId: item.contentId || "",
    title: item.title, platform: item.platform,
    edition: edition(item.title), matchBasis: item.matchBasis,
    sourceSha256, sourceFile, sourceWidth: width, sourceHeight: height,
    variant: { file, sha256: variantSha256, width: size.width,
      height: size.height, bytes: output.length } };
}
function readIndex(file) {
  try {
    const parsed = JSON.parse(fsSync.readFileSync(file, "utf8"));
    return parsed.schemaVersion === SCHEMA && parsed.entries &&
      typeof parsed.entries === "object" && !Array.isArray(parsed.entries) ? parsed :
      { schemaVersion: SCHEMA, entries: {} };
  } catch { return { schemaVersion: SCHEMA, entries: {} }; }
}
function createArtworkEnrichment({ dir, origin, resolve, fetcher = fetch,
  now = Date.now, timeoutMs = 8000 } = {}) {
  if (!dir || typeof resolve !== "function") throw new TypeError("Artwork directory and resolver required");
  const base = new URL(origin);
  if (!["http:", "https:"].includes(base.protocol) ||
      base.pathname !== "/" || base.search || base.hash)
    throw new TypeError("Invalid artwork origin");
  const file = path.join(dir, "index.json");
  let index = readIndex(file);
  const verifiedFiles = new Set();
  // Recheck the persisted cache at startup before any URL reaches a client.
  for (const entry of Object.values(index.entries)) {
    for (const asset of Object.values(entry.assets || {})) {
      const variant = asset?.variant;
      if (!variant || !FILE.test(variant.file) ||
          variant.file.slice(0, 64) !== variant.sha256) continue;
      try {
        const bytes = fsSync.readFileSync(path.join(dir, "variants", variant.file));
        if (bytes.length === variant.bytes && hash(bytes) === variant.sha256)
          verifiedFiles.add(variant.file);
      } catch { /* Missing or altered assets use the package fallback. */ }
    }
  }
  let inFlight = null;
  let queued = null;
  const events = new EventEmitter();
  const selection = game => {
    const entry = index.entries[game.id];
    if (!entry || entry.identity !== identity(game)) return {};
    const result = {};
    for (const kind of ["cover", "hero"]) {
      const art = entry.assets?.[kind];
      if (art?.variant && verifiedFiles.has(art.variant.file) &&
          fsSync.existsSync(path.join(dir, "variants", art.variant.file)))
        result[kind + "Url"] = new URL(`/api/enriched-art/${art.variant.file}`, base).href;
    }
    return result;
  };
  const image = async name => {
    if (!FILE.test(name)) return null;
    // Old hash URLs remain valid after a refresh so immutable client caches do
    // not turn into 404s when a source is superseded.
    const bytes = await fs.readFile(path.join(dir, "variants", name)).catch(() => null);
    return bytes && hash(bytes) === name.slice(0, 64) ? bytes : null;
  };
  const run = async (games, { force = false } = {}) => {
    const summary = { total: games.length, checked: 0, matched: 0,
      fallback: 0, skipped: 0, review: 0, errors: 0 };
    const entries = { ...index.entries };
    for (const game of games) {
      if (!game?.id || !game.title || !["PS4", "PS5"].includes(game.platform)) continue;
      const key = identity(game);
      const previous = entries[game.id];
      if (!force && previous?.identity === key && previous.nextCheckAt > now()) {
        summary.skipped++;
        continue;
      }
      summary.checked++;
      const current = { identity: key, title: game.title,
        titleId: game.titleId || game.id, platform: game.platform,
        packageFallback: { coverUrl: game.coverUrl || "", heroUrl: game.heroUrl || "" },
        checkedAt: now(), nextCheckAt: now() + RETRY_MS, assets: {} };
      try {
        const { selected, ambiguous } = selectCandidates(game, await resolve(game));
        current.ambiguous = ambiguous;
        for (const kind of ["cover", "hero"]) {
          if (!selected[kind]) continue;
          try {
            current.assets[kind] = await materialize(dir, kind, selected[kind], fetcher, timeoutMs);
            verifiedFiles.add(current.assets[kind].variant.file);
          }
          catch (error) { current[kind + "Error"] = error.message; summary.errors++; }
        }
        current.status = Object.keys(current.assets).length ? "matched" :
          ambiguous.length ? "review" : "package-fallback";
        current.nextCheckAt = now() + (current.assets.cover && current.assets.hero ? CHECK_MS : RETRY_MS);
        if (current.status === "matched") summary.matched++;
        else if (current.status === "review") summary.review++;
        else summary.fallback++;
      } catch (error) {
        current.status = "provider-error";
        current.error = String(error.message || error).slice(0, 240);
        // Keep a verified asset during a temporary provider outage.
        if (previous?.identity === key && previous.assets) current.assets = previous.assets;
        summary.errors++;
      }
      entries[game.id] = current;
      index = { schemaVersion: SCHEMA, updatedAt: now(), entries };
      await fs.mkdir(dir, { recursive: true });
      const pending = path.join(dir, `.index-${process.pid}-${crypto.randomUUID()}.json`);
      await fs.writeFile(pending, JSON.stringify(index, null, 2));
      await fs.rename(pending, file);
      events.emit("updated", { gameId: game.id, status: current.status, assets: current.assets });
    }
    return summary;
  };
  return { selection, image, manifest: () => structuredClone(index),
    on: (event, listener) => events.on(event, listener),
    refresh(games, options) {
      // A later scan or metadata edit can arrive while a slow provider probe
      // is running. Coalesce to the latest catalog and process it next.
      if (inFlight) {
        queued = { games, options };
        return inFlight;
      }
      inFlight = (async () => {
        let next = { games, options };
        let summary;
        try {
          while (next) {
            summary = await run(next.games, next.options);
            next = queued;
            queued = null;
          }
          return summary;
        } finally { inFlight = null; }
      })();
      return inFlight;
    } };
}

module.exports = { createArtworkEnrichment, canonicalTitle, candidateStatus,
  selectCandidates, identity, edition, VARIANTS };
