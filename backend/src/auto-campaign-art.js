"use strict";

const fs = require("node:fs/promises");
const path = require("node:path");
const crypto = require("node:crypto");
const sharp = require("sharp");
const { packageEntriesFor } = require("./store-ems-projection");
const { validateManifest, readCampaign, V2_SIZES } = require("./campaign-art");

const MAX_SOURCE = 16 * 1024 * 1024;
const MAX_PROMOTED = 6;
const hash = bytes => crypto.createHash("sha256").update(bytes).digest("hex");

function eligible(games) {
  const result = [];
  for (const game of games || []) {
    // A game without a base PKG can still appear in a featured section.
    // Give that game's first update the same composed art as a base game.
    const pkg = game?.base?.[0] || game?.updates?.[0];
    if (!pkg || !/^[a-f0-9]{24}$/.test(pkg.id) ||
        !["PS4", "PS5"].includes(game.platform) ||
        typeof game.title !== "string" || !game.title.trim()) continue;
    const product = packageEntriesFor(game, game)
      .find(entry => entry.packageId === pkg.id);
    if (!product) continue;
    // Match the Store's package title, but keep version text off the artwork.
    result.push({ game, productId: product.productId, title: product.title,
      displayTitle: game.title,
      kind: product.kind, addedAt: Date.parse(game.addedAt || "") || 0 });
  }
  return result;
}

function choose(games, previous, since = Infinity, prioritizedIds = []) {
  const candidates = eligible(games);
  const prior = new Map((previous?.entries || []).map((entry, index) =>
    [entry.productId, index]));
  const priority = new Map();
  for (const id of prioritizedIds) {
    if (typeof id === "string" && !priority.has(id))
      priority.set(id, priority.size);
  }
  const rank = item => {
    if (priority.has(item.productId))
      return [0, priority.get(item.productId), item.title];
    const kind = item.kind === "base" ? 0 : 1;
    // Base games take the automatic slots first; an explicitly featured
    // update can still move ahead of them through the priority list.
    if (previous && item.addedAt > since && !prior.has(item.productId))
      return [1, kind, 0, -item.addedAt, item.title];
    if (prior.has(item.productId))
      return [1, kind, 1, prior.get(item.productId), item.title];
    return [1, kind, 2, item.game.platform === "PS5" ? 0 : 1,
      -item.addedAt, item.title];
  };
  candidates.sort((a, b) => {
    const left = rank(a), right = rank(b);
    for (let i = 0; i < left.length; i++) {
      const cmp = typeof left[i] === "number" && typeof right[i] === "number" ?
        left[i] - right[i] : String(left[i]).localeCompare(String(right[i]));
      if (cmp) return cmp;
    }
    return a.productId.localeCompare(b.productId);
  });
  return candidates;
}

async function sourceFile(url, kind, origin, artDir, enrichedDir, resolveLocalArt) {
  if (typeof url !== "string") return null;
  let parsed;
  try { parsed = new URL(url, origin); } catch { return null; }
  if (parsed.origin !== origin || parsed.username || parsed.password || parsed.hash)
    return null;
  if (new RegExp(`^/api/art/[a-f0-9]{24}-${kind}\\.png$`).test(parsed.pathname) &&
      (parsed.search === "" || kind === "hero" && parsed.search === "?v=2"))
    return { url: parsed.href, file: path.join(artDir,
      path.basename(parsed.pathname)) };
  const size = kind === "hero" ? "1920x1080" : "512x512";
  if (new RegExp(`^/api/enriched-art/[a-f0-9]{64}-${size}\\.png$`)
    .test(parsed.pathname) && !parsed.search)
    return { url: parsed.href, file: path.join(enrichedDir,
      path.basename(parsed.pathname)) };
  if (new RegExp(`^/api/art/(?:PPSA|CUSA)\\d{5}\\.${kind}\\.(?:png|jpe?g|webp)$`, "i")
    .test(parsed.pathname) && !parsed.search && resolveLocalArt) {
    const file = await resolveLocalArt(path.basename(parsed.pathname));
    if (file) return { url: parsed.href, file };
  }
  return null;
}

async function verifiedSource(source) {
  if (!source) return null;
  try {
    const stat = await fs.lstat(source.file);
    if (!stat.isFile() || stat.size < 100 || stat.size > MAX_SOURCE) return null;
    const bytes = await fs.readFile(source.file);
    if (bytes.length !== stat.size) return null;
    const metadata = await sharp(bytes,
      { limitInputPixels: 16 * 1024 * 1024 }).metadata();
    const extension = path.extname(new URL(source.url).pathname).slice(1).toLowerCase();
    const expectedFormat = ["jpg", "jpeg"].includes(extension) ? "jpeg" : extension;
    if (metadata.format !== expectedFormat || metadata.pages > 1 ||
        metadata.width < 256 ||
        metadata.height < 256 || metadata.width > 8192 ||
        metadata.height > 8192) return null;
    const sha256 = hash(bytes);
    if (source.url.includes("/api/enriched-art/") &&
        path.basename(source.file).slice(0, 64) !== sha256) return null;
    return { bytes, width: metadata.width, height: metadata.height,
      sha256, url: source.url };
  } catch { return null; }
}

function sourceUrls(item, kind, enrichment, preferOperatorArt) {
  const selected = enrichment?.(item.game) || {};
  const key = kind + "Url";
  // The projected Store product gives operator art priority over remote
  // enrichment. A campaign built from different source art would not match
  // that product and could show the wrong game banner.
  const urls = preferOperatorArt?.(item.game, kind) ?
    [item.game[key]] : [selected[key], item.game[key]];
  return [...new Set(urls.filter(Boolean))];
}

async function gameSources(item, context) {
  const source = {};
  for (const kind of ["hero", "cover"]) {
    for (const url of sourceUrls(item, kind, context.enrichment,
      context.preferOperatorArt)) {
      source[kind] = await verifiedSource(await sourceFile(url, kind,
        context.origin, context.artDir, context.enrichedDir,
        context.resolveLocalArt));
      if (source[kind]) break;
    }
    if (!source[kind]) return null;
  }
  return source;
}

function sourceRecord(source) {
  return { url: source.url, width: source.width,
    height: source.height, sha256: source.sha256 };
}

function sameSource(entry, item) {
  return entry && entry.title === item.title &&
    ["hero", "cover"].every(kind =>
      entry.source?.[kind]?.url === item.source[kind].url &&
      entry.source[kind].sha256 === item.source[kind].sha256);
}

function safeStage(dir, stage) {
  const resolved = path.resolve(stage);
  return path.dirname(resolved) === path.resolve(dir) &&
    /^\.campaign-stage-[0-9]+-[0-9a-f-]{36}$/.test(path.basename(resolved));
}

function createAutoCampaignArt({ dir, origin, artDir, enrichedDir,
  campaignArt, enrichment = null, renderVariants = null,
  resolveLocalArt = null, preferOperatorArt = null } = {}) {
  if (!dir || !origin || !artDir || !enrichedDir ||
      typeof campaignArt?.reload !== "function")
    throw new TypeError("campaign output, sources and live campaign are required");
  const context = { dir: path.resolve(dir), origin: new URL(origin).origin,
    artDir: path.resolve(artDir), enrichedDir: path.resolve(enrichedDir),
    enrichment, resolveLocalArt, preferOperatorArt };
  const manifestPath = path.join(context.dir, "manifest.json");
  let inFlight = null;
  let rerun = false;
  let lastGames = null;
  let lastPriority = [];

  async function run(games, prioritizedIds) {
    if (!Array.isArray(games)) throw new TypeError("campaign games must be an array");
    await fs.mkdir(context.dir, { recursive: true });
    let previous = null, previousBytes = null, since = Infinity;
    try {
      previousBytes = await fs.readFile(manifestPath);
      if (previousBytes.length > 512 * 1024) throw new RangeError("campaign manifest too large");
      previous = JSON.parse(previousBytes);
      validateManifest(previous, context.origin);
      since = (await fs.stat(manifestPath)).mtimeMs;
    } catch { previous = null; previousBytes = null; }
    const validPrevious = previous && await campaignArt.snapshot();
    const selected = [];
    for (const item of choose(games, previous, since, prioritizedIds)) {
      const source = await gameSources(item, context);
      if (!source) continue;
      selected.push({ ...item, source });
      if (selected.length === MAX_PROMOTED) break;
    }
    if (!selected.length) return { status: "no-sources", count: 0 };
    const byId = new Map((validPrevious ? previous.entries : [])
      .map(entry => [entry.productId, entry]));
    if (validPrevious && selected.length === previous.entries.length &&
        selected.every((item, index) =>
          previous.entries[index].productId === item.productId &&
          sameSource(previous.entries[index], item)))
      return { status: "unchanged", count: selected.length };

    const stage = path.join(context.dir,
      `.campaign-stage-${process.pid}-${crypto.randomUUID()}`);
    if (!safeStage(context.dir, stage)) throw new TypeError("invalid campaign staging path");
    await fs.mkdir(stage);
    try {
      const renderer = renderVariants ||
        (await import("./campaign-renderer.mjs")).renderComposedVariants;
      const entries = [];
      for (const item of selected) {
        const old = byId.get(item.productId);
        if (old && sameSource(old, item)) {
          for (const record of Object.values(old.files))
            await fs.copyFile(path.join(context.dir, record.file),
              path.join(stage, record.file));
          entries.push(old);
          continue;
        }
        const variants = await renderer({ title: item.displayTitle,
          hero: item.source.hero, cover: item.source.cover,
          // A square logo cover loses its edges in the native portrait slot.
          // Put a bounded title over a full-bleed scene for arbitrary games.
          portraitMode: "hero-title" });
        if (Object.keys(variants).length !== Object.keys(V2_SIZES).length)
          throw new TypeError("renderer returned an incomplete Store size set");
        const files = {};
        const slug = item.title.normalize("NFKD")
          .replace(/[^A-Za-z0-9]+/g, "-").replace(/^-+|-+$/g, "")
          .toLowerCase().slice(0, 42) || "game";
        for (const [size, { width, height }] of Object.entries(V2_SIZES)) {
          const bytes = variants[size];
          if (!Buffer.isBuffer(bytes)) throw new TypeError("renderer returned no PNG");
          const sha256 = hash(bytes);
          const file = `${slug}-${item.productId.slice(-16).toLowerCase()}-` +
            `${size}-v2-${sha256.slice(0, 16)}.png`;
          await fs.writeFile(path.join(stage, file), bytes, { flag: "wx" });
          files[size] = { file, width, height, bytes: bytes.length, sha256 };
        }
        entries.push({ productId: item.productId, title: item.title,
          source: { hero: sourceRecord(item.source.hero),
            cover: sourceRecord(item.source.cover) }, files });
      }
      const fingerprint = selected.map(item => [item.productId, item.title,
        item.source.hero.sha256, item.source.cover.sha256]);
      const next = { schemaVersion: 2, style: "clean-game-art",
        projectionSha256: hash(Buffer.from(JSON.stringify(fingerprint))), entries };
      validateManifest(next, context.origin);
      await fs.writeFile(path.join(stage, "manifest.json"),
        JSON.stringify(next, null, 2) + "\n");
      await readCampaign(stage, context.origin, context.artDir,
        context.enrichedDir, context.resolveLocalArt);
      // Hash-named assets are immutable. Publish every PNG before the only
      // atomic visibility switch: manifest.json.
      for (const entry of entries) {
        for (const record of Object.values(entry.files)) {
          const target = path.join(context.dir, record.file);
          try {
            await fs.copyFile(path.join(stage, record.file), target,
              require("node:fs").constants.COPYFILE_EXCL);
          } catch (error) {
            if (error.code !== "EEXIST") throw error;
            const existing = await fs.readFile(target);
            if (existing.length !== record.bytes || hash(existing) !== record.sha256)
              throw new TypeError("existing campaign asset has changed");
          }
        }
      }
      const nextBytes = await fs.readFile(path.join(stage, "manifest.json"));
      const pending = path.join(context.dir,
        `.manifest-${process.pid}-${crypto.randomUUID()}.json`);
      await fs.writeFile(pending, nextBytes, { flag: "wx" });
      try { await fs.rename(pending, manifestPath); }
      finally { await fs.rm(pending, { force: true }); }
      if (!await campaignArt.reload()) {
        if (previousBytes) {
          const rollback = path.join(context.dir,
            `.manifest-${process.pid}-${crypto.randomUUID()}.json`);
          await fs.writeFile(rollback, previousBytes, { flag: "wx" });
          await fs.rename(rollback, manifestPath);
          await campaignArt.reload();
        } else await fs.rm(manifestPath, { force: true });
        throw new TypeError("new campaign failed live validation");
      }
      return { status: "updated", count: entries.length,
        regenerated: entries.filter(entry => !byId.has(entry.productId) ||
          !sameSource(byId.get(entry.productId),
            selected.find(item => item.productId === entry.productId))).length };
    } finally {
      if (safeStage(context.dir, stage))
        await fs.rm(stage, { recursive: true, force: true });
    }
  }

  function refresh(games, prioritizedIds = []) {
    lastGames = games;
    lastPriority = Array.isArray(prioritizedIds) ? [...prioritizedIds] : [];
    if (inFlight) { rerun = true; return inFlight; }
    inFlight = (async () => {
      let result;
      do {
        rerun = false;
        result = await run(lastGames, lastPriority);
      } while (rerun);
      return result;
    })().finally(() => { inFlight = null; });
    return inFlight;
  }
  return { refresh, choose };
}

module.exports = { createAutoCampaignArt, choose, sourceFile };
