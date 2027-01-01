"use strict";

const fs = require("node:fs");
const fsp = require("node:fs/promises");
const path = require("node:path");
const crypto = require("node:crypto");
const { validTitleId, validContentId } = require("./pkg");

const GAME_ID = /^[A-Za-z0-9_-]{3,80}$/;
const PACKAGE_ID = /^[a-f0-9]{24}$/;
const ROOT_ID = /^[a-z][a-z0-9_-]{0,39}$/;
const ART_EXT = /\.(png|jpe?g|webp)$/i;

function invalid(message) { throw Object.assign(new Error(message), { status: 400 }); }

function relativeFile(value, extension) {
  if (typeof value !== "string" || value.length > 1024 ||
      value.includes("\\") || value.startsWith("/") ||
      value.split("/").some(piece => !piece || piece === "." || piece === ".." ||
        /[\x00-\x1f\x7f:]/.test(piece)) || !extension.test(value))
    invalid("Invalid media file path");
  return value;
}

function mediaRef(value, directories, extension) {
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      Object.keys(value).some(key => key !== "directory" && key !== "file" && key !== "path"))
    invalid("Invalid media reference");
  const directory = value.directory;
  const file = relativeFile(value.file ?? value.path, extension);
  if (!ROOT_ID.test(directory || "") || !directories.has(directory))
    invalid(`Unknown media directory ${directory}`);
  return { directory, file, full: path.resolve(directories.get(directory), file) };
}

function string(value, label, max) {
  if (typeof value !== "string" || !value.trim() || value.length > max ||
      /[\x00-\x1f\x7f]/.test(value)) invalid(`Invalid ${label}`);
  return value.trim();
}

function packageId(ref) {
  return crypto.createHash("sha256").update(`${ref.directory}/${ref.file}`)
    .digest("hex").slice(0, 24);
}

function firmwareParts(value) {
  return typeof value === "string" && /^\d{1,2}(?:\.\d{1,3}){1,3}$/.test(value) ?
    value.split(".").map(Number) : null;
}

function compareFirmware(a, b) {
  const left = firmwareParts(a), right = firmwareParts(b);
  if (!left || !right) return null;
  for (let i = 0; i < Math.max(left.length, right.length); i++)
    if ((left[i] || 0) !== (right[i] || 0))
      return (left[i] || 0) < (right[i] || 0) ? -1 : 1;
  return 0;
}

function filenameBackport(relativePath) {
  const segments = String(relativePath || "").split(/[\\/]/).reverse();
  let marked = false;
  for (const name of segments) {
    const prefix = /(?:^|[^a-z0-9])(?:backport(?:ed)?|bp)[\s._:\-\[(]*(?:to[\s._-]+)?(?:fw[\s._-]*)?(\d{1,2})\.(\d{2}|xx)(\+)?(?=$|[^a-z0-9])/i.exec(name);
    const suffix = /(?:^|[^a-z0-9])(\d{1,2})\.(\d{2}|xx)(\+)?[\s._:-]+(?:backport(?:ed)?|bp)(?=$|[^a-z0-9])/i.exec(name);
    const target = prefix || suffix;
    if (target) return `${Number(target[1])}.${target[2].toLowerCase()}${target[3] || ""}`;
    marked ||= /(?:^|[^a-z0-9])(?:backport(?:ed)?|bp)(?=$|[^a-z0-9])/i.test(name);
  }
  return marked ? "" : null;
}

function comparisonKey(pkg) {
  if (!pkg.contentId || !pkg.version || !["PS4", "PS5"].includes(pkg.platform)) return "";
  return JSON.stringify([pkg.platform, pkg.contentId.toUpperCase(), pkg.version.trim(), pkg.kind]);
}

function backportForPackage(pkg, official) {
  const target = filenameBackport(pkg.file.file);
  if (target !== null) {
    const numeric = target.replace(/\+$/, "");
    return { targetFirmware: target,
      minimumFirmware: firmwareParts(numeric) ? numeric : "", source: "filename" };
  }
  if (pkg.packageType !== "fake" || !firmwareParts(pkg.minimumFirmware)) return null;
  const reference = official.get(comparisonKey(pkg));
  if (!reference || compareFirmware(pkg.minimumFirmware, reference) >= 0) return null;
  return { targetFirmware: pkg.minimumFirmware,
    minimumFirmware: pkg.minimumFirmware, source: "comparison" };
}

async function verifyInside(ref, directories) {
  const root = directories.get(ref.directory);
  const [realRoot, realFile] = await Promise.all([fsp.realpath(root), fsp.realpath(ref.full)]);
  const inside = path.relative(realRoot, realFile);
  if (!inside || inside === ".." || inside.startsWith(`..${path.sep}`) ||
      path.isAbsolute(inside)) throw Object.assign(new Error("Media file escapes its directory"), { status: 403 });
  const stat = await fsp.stat(realFile);
  if (!stat.isFile()) throw Object.assign(new Error("Media is not a file"), { status: 404 });
  return { full: realFile, stat };
}

function createCatalog(config) {
  let snapshot;
  function compile(input, packageDirectories = config.packageDirectories) {
    if (!input || input.version !== 1 || !Array.isArray(input.games) ||
        input.games.length > 1000) invalid("Catalog must have version 1 and at most 1000 games");
    const games = [], packages = new Map(), artwork = new Map(), gameIds = new Set();
    for (const raw of input.games) {
      if (!raw || typeof raw !== "object" || !GAME_ID.test(raw.id || "") ||
          gameIds.has(raw.id)) invalid("Invalid or repeated game ID");
      gameIds.add(raw.id);
      if (raw.hidden === true) continue;
      const title = string(raw.title, "game title", 200);
      const platform = raw.platform;
      if (!["PS4", "PS5"].includes(platform)) invalid(`Invalid platform for ${raw.id}`);
      if (!Array.isArray(raw.packages) || raw.packages.length < 1 || raw.packages.length > 100)
        invalid(`Invalid packages for ${raw.id}`);
      const game = { id: raw.id, titleId: "", title, name: title,
        description: typeof raw.description === "string" ? raw.description.slice(0, 700) : "",
        platform, genres: Array.isArray(raw.genres) ? raw.genres.filter(v =>
          typeof v === "string").slice(0, 6) : [], packages: [], base: [], updates: [], dlc: [] };
      for (const kind of ["cover", "hero"]) {
        if (!raw[kind]) continue;
        const ref = mediaRef(raw[kind], config.artworkDirectories, ART_EXT);
        const extension = path.extname(ref.file).toLowerCase();
        const name = `${raw.id}.${kind}${extension}`;
        artwork.set(name, ref);
        game[`${kind}Url`] = `/api/art/${name}`;
      }
      for (const rawPackage of raw.packages) {
        if (!rawPackage || !["base", "update", "dlc"].includes(rawPackage.type))
          invalid(`Invalid package type for ${raw.id}`);
        const file = mediaRef(rawPackage.file, packageDirectories, /\.pkg$/i);
        const id = rawPackage.id || packageId(file);
        if (!PACKAGE_ID.test(id) || packages.has(id)) invalid("Invalid or repeated package ID");
        const titleId = string(rawPackage.titleId, "title ID", 9);
        const contentId = string(rawPackage.contentId, "content ID", 47);
        const packagePlatform = rawPackage.platform || platform;
        if (!["PS4", "PS5"].includes(packagePlatform)) invalid("Invalid package platform");
        if (!validTitleId(packagePlatform, titleId))
          invalid("Title ID does not match package platform");
        if (!validContentId(contentId, titleId, rawPackage.type))
          invalid("Invalid or mismatched content ID");
        if (Buffer.byteLength(path.basename(file.file), "utf8") > 255)
          invalid("Package filename exceeds the native installer limit");
        if (rawPackage.sizeBytes !== undefined &&
            (!Number.isSafeInteger(rawPackage.sizeBytes) || rawPackage.sizeBytes < 0))
          invalid("Invalid package size");
        if (rawPackage.minimumFirmware !== undefined &&
            (typeof rawPackage.minimumFirmware !== "string" ||
             !/^(?:|\d{1,2}(?:\.\d{1,3}){1,3})$/.test(rawPackage.minimumFirmware)))
          invalid("Invalid minimum firmware");
        if (rawPackage.packageType !== undefined &&
            !["fake", "official", "unknown"].includes(rawPackage.packageType))
          invalid("Invalid package source type");
        if (rawPackage.metadataStatus !== undefined &&
            !["parsed", "filename", "encrypted", "unsupported", "error"].includes(rawPackage.metadataStatus))
          invalid("Invalid package metadata status");
        if (rawPackage.firstSeenAt !== undefined &&
            (typeof rawPackage.firstSeenAt !== "string" ||
             rawPackage.firstSeenAt.length > 40 ||
             !Number.isFinite(Date.parse(rawPackage.firstSeenAt))))
          invalid("Invalid package first seen time");
        const packageTitle = rawPackage.title ? string(rawPackage.title, "package title", 160) : title;
        const record = { id, kind: rawPackage.type, type: rawPackage.type,
          platform: packagePlatform, titleId, contentId, title: packageTitle,
          name: packageTitle, version: String(rawPackage.version || "").slice(0, 40),
          ...(rawPackage.sizeBytes !== undefined ? { sizeBytes: rawPackage.sizeBytes } : {}),
          ...(rawPackage.minimumFirmware ? { minimumFirmware: rawPackage.minimumFirmware } : {}),
          ...(rawPackage.packageType ? { packageType: rawPackage.packageType } : {}),
          ...(rawPackage.metadataStatus ? { metadataStatus: rawPackage.metadataStatus } : {}),
          ...(rawPackage.firstSeenAt ? { firstSeenAt: rawPackage.firstSeenAt } : {}),
          description: game.description, file, gameId: raw.id };
        packages.set(id, record);
        game.packages.push(record);
        game[rawPackage.type === "base" ? "base" : rawPackage.type === "update" ?
          "updates" : "dlc"].push(record);
        if (rawPackage.type === "base" && !game.titleId) game.titleId = titleId;
        if (rawPackage.type === "base" && !game.minimumFirmware && rawPackage.minimumFirmware)
          game.minimumFirmware = rawPackage.minimumFirmware;
      }
      if (!game.titleId) game.titleId = game.packages[0].titleId;
      const firstSeen = (game.base.length ? game.base : game.packages)
        .map(pkg => pkg.firstSeenAt).filter(Boolean).sort();
      const updates = game.updates.map(pkg => pkg.firstSeenAt).filter(Boolean).sort();
      game.addedAt = firstSeen[0] || "";
      game.hasUpdates = game.updates.length > 0;
      game.updateAddedAt = updates.at(-1) || "";
      games.push(game);
    }
    // An empty scan is a normal first-run state while a user copies packages
    // into a configured folder. Store projection reports this separately.
    if (packages.size > 1000) invalid("Catalog supports at most 1000 packages");
    const official = new Map();
    for (const pkg of packages.values()) {
      if (pkg.packageType !== "official" || !firmwareParts(pkg.minimumFirmware)) continue;
      const key = comparisonKey(pkg);
      if (!key) continue;
      const prior = official.get(key);
      if (!prior || compareFirmware(prior, pkg.minimumFirmware) > 0)
        official.set(key, pkg.minimumFirmware);
    }
    for (const pkg of packages.values()) {
      const backport = backportForPackage(pkg, official);
      if (backport) pkg.backport = backport;
    }
    for (const game of games) {
      const base = game.base.find(pkg => pkg.platform === game.platform && pkg.backport) ||
        game.base.find(pkg => pkg.backport);
      if (base) game.backport = base.backport;
    }
    games.sort((a, b) => a.title.localeCompare(b.title));
    return { manifest: input, games, packages, artwork };
  }
  function load() {
    const input = JSON.parse(fs.readFileSync(config.catalogFile, "utf8"));
    snapshot = compile(input);
    return snapshot;
  }
  function write(input) {
    const next = compile(input);
    const temporary = `${config.catalogFile}.${process.pid}.${crypto.randomBytes(4).toString("hex")}.tmp`;
    fs.writeFileSync(temporary, JSON.stringify(input, null, 2) + "\n", { flag: "w" });
    fs.renameSync(temporary, config.catalogFile);
    snapshot = next;
    return next;
  }
  function stageSources(input, directories) {
    const next = compile(input, directories);
    return { next, publish() {
      config.packageDirectories = directories;
      snapshot = next;
    } };
  }
  return { load, write, compile, stageSources, read: () => snapshot };
}

module.exports = { createCatalog, verifyInside, mediaRef, packageId };
