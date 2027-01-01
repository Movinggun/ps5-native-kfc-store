"use strict";

const fsp = require("node:fs/promises");
const path = require("node:path");
const { inspectPkg, walkPkgs, validTitleId, validContentId } = require("./pkg");
const { mediaRef, packageId, verifyInside } = require("./catalog");
const { compareCatalogPackages } = require("./catalog-order");
const { resolveRoots } = require("./source-folders");

const MAX_PACKAGES = 1000;

function cleanTitle(value, fallback) {
  const title = String(value || "").replace(/[\x00-\x1f\x7f]/g, " ").trim();
  return title.slice(0, 160) || fallback;
}

function validPackage(pkg) {
  return pkg.metadataStatus === "parsed" && validTitleId(pkg.platform, pkg.titleId) &&
    ["base", "update", "dlc"].includes(pkg.kind) &&
    validContentId(pkg.contentId, pkg.titleId, pkg.kind);
}

function packageRecord(ref, pkg, firstSeenAt) {
  return { id: packageId(ref), type: pkg.kind, platform: pkg.platform,
    titleId: pkg.titleId, contentId: pkg.contentId,
    title: cleanTitle(pkg.title, pkg.titleId), version: String(pkg.version || "").slice(0, 40),
    sizeBytes: pkg.size, minimumFirmware: pkg.minimumFirmware || "",
    packageType: pkg.packageType, metadataStatus: pkg.metadataStatus,
    firstSeenAt,
    file: { directory: ref.directory, path: ref.file } };
}

function artRef(item, kind) {
  if (!item.pkg[`${kind}Url`]) return null;
  return { directory: "scanned", file: `${item.record.id}-${kind}.png` };
}

async function sidecarFor(id, directory, filenames) {
  if (!directory || !filenames?.size) return {};
  let value = {};
  if (filenames.has(`${id}.json`))
    try {
      const file = path.join(directory, `${id}.json`);
      const stat = await fsp.lstat(file);
      if (stat.isFile() && stat.size <= 64 * 1024)
        value = JSON.parse(await fsp.readFile(file, "utf8"));
    } catch { /* A sidecar is optional; art files can still exist without one. */ }
  if (!value || typeof value !== "object" || Array.isArray(value)) value = {};
  const result = {};
  for (const [key, maximum] of [["title", 200], ["description", 5000]])
    if (typeof value[key] === "string" && value[key].length <= maximum &&
        !/[\x00-\x1f\x7f]/.test(value[key]))
      result[key] = value[key].trim();
  if (Array.isArray(value.genres) && value.genres.length <= 20 &&
      value.genres.every(genre => typeof genre === "string" &&
        genre.length <= 80 && !/[\x00-\x1f\x7f]/.test(genre)))
    result.genres = value.genres.map(genre => genre.trim()).filter(Boolean);
  for (const kind of ["cover", "hero"])
    for (const extension of ["png", "jpg", "jpeg", "webp"]) {
      const filename = `${id}.${kind}.${extension}`;
      if (!filenames.has(filename)) continue;
      try {
        const stat = await fsp.lstat(path.join(directory, filename));
        if (!stat.isFile() || stat.size < 1 || stat.size > 12 * 1024 * 1024)
          continue;
        result[kind] = { directory: "metadata", file: filename };
        break;
      } catch { /* An optional image is absent. */ }
    }
  return result;
}

async function manifestFrom(entries, metadataDirectory) {
  let metadataFiles = null;
  if (metadataDirectory)
    try { metadataFiles = new Set(await fsp.readdir(metadataDirectory)); }
    catch { metadataFiles = new Set(); }
  const grouped = new Map();
  for (const item of entries) {
    const key = item.record.titleId;
    if (!grouped.has(key)) grouped.set(key, []);
    grouped.get(key).push(item);
  }
  const games = [];
  for (const [id, items] of grouped) {
    items.sort((a, b) => compareCatalogPackages(a.record, b.record));
    const representative = items.find(item => item.record.type === "base") || items[0];
    const cover = items.find(item => item.record.type === "base" && artRef(item, "cover")) ||
      items.find(item => artRef(item, "cover"));
    const hero = artRef(representative, "hero") ? representative :
      items.find(item => artRef(item, "hero"));
    const game = { id, title: representative.record.title,
      platform: items.some(item => item.record.platform === "PS5") ?
        "PS5" : representative.record.platform,
      packages: items.map(item => item.record) };
    if (representative.pkg.description)
      game.description = String(representative.pkg.description).slice(0, 700);
    if (cover) game.cover = artRef(cover, "cover");
    if (hero) game.hero = artRef(hero, "hero");
    const local = await sidecarFor(id, metadataDirectory, metadataFiles);
    if (local.title) game.title = local.title;
    if (local.description) game.description = local.description;
    if (local.genres) game.genres = local.genres;
    if (local.cover) game.cover = local.cover;
    if (local.hero) game.hero = local.hero;
    const firstSeen = (items.some(item => item.record.type === "base") ?
      items.filter(item => item.record.type === "base") : items)
      .map(item => item.record.firstSeenAt).filter(Boolean).sort();
    const updates = items.filter(item => item.record.type === "update")
      .map(item => item.record.firstSeenAt).filter(Boolean).sort();
    game.addedAt = firstSeen[0] || "";
    game.hasUpdates = items.some(item => item.record.type === "update");
    game.updateAddedAt = updates.at(-1) || "";
    games.push(game);
  }
  games.sort((a, b) => a.title.localeCompare(b.title) || a.id.localeCompare(b.id));
  return { version: 1, games };
}

function createCatalogScanner(config, seedManifest = null, previous = null) {
  if (!(config.packageDirectories instanceof Map) ||
      !config.generatedArtworkDirectory || !config.artworkDirectories?.has("scanned"))
    throw new Error("Auto-scan requires named package roots and a generated artwork directory");
  const generatedArt = path.resolve(config.generatedArtworkDirectory);
  if (path.resolve(config.artworkDirectories.get("scanned")) !== generatedArt)
    throw new Error("The scanned artwork root must match generatedArtworkDirectory");
  const settleMs = Math.max(0, Number(config.scan?.settleSeconds ?? 60) * 1000);
  const maxDepth = Math.max(0, Math.min(32, Number(config.scan?.maxDepth ?? 10)));
  if (!Number.isFinite(settleMs) || settleMs > 86_400_000 ||
      !Number.isInteger(maxDepth)) throw new Error("Invalid catalog scan timing or depth");
  const roots = [...config.packageDirectories].map(([directory, root]) =>
    ({ directory, root: path.resolve(root) }));
  function seedCache(manifest) {
    const seeded = new Map();
    if (manifest?.version !== 1 || !Array.isArray(manifest.games)) return seeded;
    for (const game of manifest.games) {
      if (!Array.isArray(game?.packages)) continue;
      for (const raw of game.packages) {
        let ref;
        try { ref = mediaRef(raw?.file, config.packageDirectories, /\.pkg$/i); }
        catch { continue; }
        const id = packageId(ref);
        if (raw.id !== id || seeded.has(id)) continue;
        const pkg = { metadataStatus: "parsed", platform: raw.platform || game.platform,
          titleId: raw.titleId, contentId: raw.contentId, kind: raw.type,
          title: raw.title || game.title, version: raw.version || "",
          description: game.description || "", coverUrl: "", heroUrl: "" };
        if (!validPackage(pkg)) continue;
        for (const kind of ["cover", "hero"])
          if (game[kind]?.directory === "scanned" &&
              game[kind].file === `${id}-${kind}.png`)
            pkg[`${kind}Url`] = `/api/art/${game[kind].file}`;
        seeded.set(id, { directory: ref.directory, size: null, mtimeMs: null,
          record: packageRecord(ref, pkg,
            Number.isFinite(Date.parse(raw.firstSeenAt)) ? raw.firstSeenAt :
              new Date().toISOString()), pkg });
      }
    }
    return seeded;
  }
  let cache = previous?.cache || seedCache(seedManifest);
  let realRoots = previous?.realRoots || new Map();
  let current = null;
  let last = { status: "idle", total: 0, indexed: 0, pending: 0, skipped: 0,
    errors: 0, unavailableRoots: 0, unreadableDirectories: 0,
    packageCount: 0, gameCount: 0, truncated: 0, nextPendingAt: null,
    startedAt: null, finishedAt: null, error: "" };

  async function run(force, artDirectory) {
    const stats = { ...last, status: "scanning", total: 0, indexed: 0,
      pending: 0, skipped: 0, errors: 0, unavailableRoots: 0,
      unreadableDirectories: 0, truncated: 0, nextPendingAt: null,
      startedAt: new Date().toISOString(),
      finishedAt: null, error: "" };
    last = stats;
    function retryPendingAt(time) {
      const due = Math.max(Date.now() + 1, time);
      stats.nextPendingAt = stats.nextPendingAt === null ? due :
        Math.min(stats.nextPendingAt, due);
    }
    await fsp.mkdir(artDirectory, { recursive: true });
    const resolved = await resolveRoots(config.packageDirectories, { allowOffline: true });
    const next = new Map();
    for (const { directory, root } of roots) {
      const real = resolved.get(directory);
      const previousRoot = realRoots.get(directory);
      const canReuse = !previousRoot || !real || previousRoot === real;
      if (!real && previousRoot) resolved.set(directory, previousRoot);
      const files = [];
      let sourceFailed = false;
      try {
        for await (const full of walkPkgs(root, maxDepth, (folder, error) => {
          sourceFailed = true;
          stats.unreadableDirectories++;
          console.warn(`Catalog directory unreadable: ${folder}`, error.code || error.message);
        })) files.push(full);
      } catch (error) {
        sourceFailed = true;
        stats.unavailableRoots++;
        console.warn(`Catalog source unavailable: ${root}`, error.code || error.message);
      }
      files.sort();
      for (const full of files) {
        stats.total++;
        const relative = path.relative(root, full).replaceAll("\\", "/");
        let ref;
        try { ref = mediaRef({ directory, file: relative }, config.packageDirectories, /\.pkg$/i); }
        catch { stats.skipped++; continue; }
        if (Buffer.byteLength(path.basename(relative), "utf8") > 255) {
          stats.skipped++; continue;
        }
        const id = packageId(ref);
        const old = canReuse && cache.get(id);
        try {
          const linkStat = await fsp.lstat(full);
          if (!linkStat.isFile() || linkStat.isSymbolicLink()) {
            stats.skipped++; continue;
          }
          const { full: realFile, stat } = await verifyInside(ref, config.packageDirectories);
          if (old && !force && old.size === stat.size && old.mtimeMs === stat.mtimeMs) {
            next.set(id, old);
            stats.indexed++;
            continue;
          }
          if (Date.now() - stat.mtimeMs < settleMs) {
            if (old) next.set(id, old);
            stats.pending++;
            retryPendingAt(stat.mtimeMs + settleMs);
            continue;
          }
          const pkg = await inspectPkg(realFile, relative, stat, artDirectory, { id });
          const after = await fsp.lstat(full);
          if (!after.isFile() || after.isSymbolicLink() ||
              after.size !== stat.size || after.mtimeMs !== stat.mtimeMs ||
              after.dev !== linkStat.dev || after.ino !== linkStat.ino ||
              await fsp.realpath(full) !== realFile) {
            if (old) next.set(id, old);
            stats.pending++;
            retryPendingAt(Math.max(after.mtimeMs + settleMs, Date.now() + 1000));
            continue;
          }
          if (!validPackage(pkg)) {
            stats.skipped++;
            if (old) {
              next.set(id, old);
              // Keep the previous catalog until a changed package has valid
              // metadata again; otherwise it could be offered mid-copy.
              stats.errors++;
            }
            continue;
          }
          next.set(id, { directory, size: stat.size, mtimeMs: stat.mtimeMs,
            record: packageRecord(ref, pkg,
              old?.record.firstSeenAt || new Date().toISOString()), pkg });
          stats.indexed++;
        } catch (error) {
          sourceFailed = true;
          stats.errors++;
          if (old) next.set(id, old);
          console.warn(`Catalog package could not be read: ${full}`, error.code || error.message);
        }
      }
      // A directory outage or parse error must not erase previously indexed
      // packages in that source. Install serving rechecks the file separately.
      if (sourceFailed && canReuse)
        for (const [id, item] of cache)
          if (item.directory === directory && !next.has(id)) next.set(id, item);
    }
    const all = [...next.values()].sort((a, b) =>
      a.record.id.localeCompare(b.record.id));
    if (stats.unavailableRoots === roots.length)
      throw Object.assign(new Error("No package folder could be read; retaining the previous catalog"),
        { status: 503, expose: true });
    if (all.length > MAX_PACKAGES) {
      stats.truncated = all.length - MAX_PACKAGES;
      throw Object.assign(new Error("More than 1000 packages were found; retaining the previous catalog"),
        { status: 413 });
    }
    const manifest = await manifestFrom(all, config.metadataDirectory);
    cache = next;
    realRoots = resolved;
    stats.packageCount = all.length;
    stats.gameCount = manifest.games.length;
    stats.finishedAt = new Date().toISOString();
    stats.status = stats.unavailableRoots === roots.length ? "error" :
      stats.unavailableRoots || stats.unreadableDirectories || stats.errors ||
      stats.pending || stats.truncated ? "partial" : "ready";
    stats.error = [stats.unavailableRoots && `${stats.unavailableRoots} root(s) unavailable`,
      stats.unreadableDirectories && `${stats.unreadableDirectories} subfolder(s) unreadable`,
      stats.errors && `${stats.errors} package(s) unreadable`,
      stats.truncated && `${stats.truncated} package(s) above the 1000-package limit`]
      .filter(Boolean).join(". ");
    last = stats;
    return { manifest, stats: { ...stats } };
  }

  function scan({ force = false, artDirectory = generatedArt } = {}) {
    if (current) return current;
    current = run(!!force, artDirectory).catch(error => {
      last = { ...last, status: "error", finishedAt: new Date().toISOString(),
        error: error.message };
      throw error;
    });
    return current.finally(() => { current = null; });
  }
  function forSources(candidate) {
    // Package IDs deliberately depend on the source name and relative file.
    // A repointed source can have those same IDs for entirely different data.
    const retained = new Set(roots.filter(({ directory, root }) =>
      candidate.packageDirectories.get(directory) === root).map(item => item.directory));
    return createCatalogScanner(candidate, null, {
      cache: new Map([...cache].filter(([, item]) => retained.has(item.directory))),
      realRoots: new Map([...realRoots].filter(([id]) => retained.has(id)))
    });
  }
  return { scan, forSources, status: () => ({ ...last }) };
}

module.exports = { createCatalogScanner };
