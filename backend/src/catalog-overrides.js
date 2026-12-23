"use strict";

// Apply persisted editorial changes to a fresh PKG scan. The scanned identity
// and file fields remain authoritative; only presentation and grouping change.
const GAME_ID = /^[A-Za-z0-9_-]{3,80}$/;
const PACKAGE_ID = /^[a-f0-9]{24}$/;
const ROOT_ID = /^[a-z][a-z0-9_-]{0,39}$/;
const ART_FILE = /\.(png|jpe?g|webp)$/i;
const KIND_ORDER = { base: 0, update: 1, dlc: 2 };
const { compareCatalogPackages } = require("./catalog-order");

function invalid(message) {
  throw Object.assign(new Error(message), { status: 400 });
}

function record(value, label) {
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      ![Object.prototype, null].includes(Object.getPrototypeOf(value)))
    invalid(`${label} must be an object`);
  return value;
}

function keys(value, allowed, label) {
  for (const key of Object.keys(value))
    if (!allowed.includes(key)) invalid(`Unsupported ${label} field ${key}`);
}

function text(value, label, maximum, allowEmpty = true) {
  if (value === null) return null;
  if (typeof value !== "string" || value.length > maximum ||
      /[\x00-\x1f\x7f]/.test(value)) invalid(`Invalid ${label}`);
  const clean = value.trim();
  if (!allowEmpty && !clean) invalid(`Invalid ${label}`);
  return clean;
}

function art(value, label) {
  if (value === null) return null;
  record(value, label);
  keys(value, ["directory", "file", "path"], label);
  const directory = value.directory;
  const file = value.file ?? value.path;
  if (!ROOT_ID.test(directory || "") || typeof file !== "string" ||
      !file || file.length > 1024 || file.startsWith("/") ||
      file.includes("\\") || !ART_FILE.test(file) ||
      file.split("/").some(piece => !piece || piece === "." || piece === ".." ||
        /[\x00-\x1f\x7f:]/.test(piece)))
    invalid(`Invalid ${label}`);
  return { directory, file };
}

function gamePatch(value, id) {
  record(value, `game override ${id}`);
  keys(value, ["title", "description", "genres", "cover", "hero", "hidden"],
    `game override ${id}`);
  const patch = {};
  if (Object.hasOwn(value, "title"))
    patch.title = text(value.title, "game title", 200);
  if (Object.hasOwn(value, "description"))
    patch.description = text(value.description, "game description", 5000);
  if (Object.hasOwn(value, "genres")) {
    if (value.genres !== null && (!Array.isArray(value.genres) ||
        value.genres.length > 20 || value.genres.some(genre =>
          typeof genre !== "string" || genre.length > 80 ||
          /[\x00-\x1f\x7f]/.test(genre)))) invalid("Invalid game genres");
    patch.genres = value.genres === null ? null : value.genres.map(g => g.trim());
  }
  for (const kind of ["cover", "hero"])
    if (Object.hasOwn(value, kind)) patch[kind] = art(value[kind], `game ${kind}`);
  if (Object.hasOwn(value, "hidden")) {
    if (value.hidden !== null && typeof value.hidden !== "boolean")
      invalid("Invalid game visibility");
    patch.hidden = value.hidden;
  }
  return patch;
}

function packagePatch(value, id) {
  record(value, `package override ${id}`);
  keys(value, ["kind", "type", "title", "gameId"], `package override ${id}`);
  const patch = {};
  for (const field of ["kind", "type"])
    if (Object.hasOwn(value, field)) {
      const kind = text(value[field], "package kind", 20);
      if (kind && !Object.hasOwn(KIND_ORDER, kind)) invalid("Invalid package kind");
      if (Object.hasOwn(patch, "kind") && patch.kind !== kind)
        invalid("Conflicting package kind and type overrides");
      patch.kind = kind;
    }
  if (Object.hasOwn(value, "title"))
    patch.title = text(value.title, "package title", 160);
  if (Object.hasOwn(value, "gameId")) {
    const gameId = text(value.gameId, "package game ID", 80);
    if (gameId && !GAME_ID.test(gameId)) invalid("Invalid package game ID");
    patch.gameId = gameId;
  }
  return patch;
}

function comparePackages(a, b) {
  return compareCatalogPackages(a.package, b.package);
}

function applyScanOverrides(discoveredManifest, gameOverrides = {}, packageOverrides = {}) {
  record(discoveredManifest, "discovered catalog");
  if (discoveredManifest.version !== 1 || !Array.isArray(discoveredManifest.games))
    invalid("Discovered catalog must have version 1 and games");
  record(gameOverrides, "game overrides");
  record(packageOverrides, "package overrides");

  const gamePatches = new Map();
  for (const [id, value] of Object.entries(gameOverrides)) {
    if (!GAME_ID.test(id)) invalid("Invalid game override ID");
    gamePatches.set(id, gamePatch(value, id));
  }
  const packagePatches = new Map();
  for (const [id, value] of Object.entries(packageOverrides)) {
    if (!PACKAGE_ID.test(id)) invalid("Invalid package override ID");
    packagePatches.set(id, packagePatch(value, id));
  }

  const groups = new Map();
  const seenPackages = new Set();
  for (const source of discoveredManifest.games) {
    record(source, "discovered game");
    if (!GAME_ID.test(source.id || "") || !Array.isArray(source.packages))
      invalid("Invalid discovered game");
    for (const original of source.packages) {
      record(original, "discovered package");
      if (!PACKAGE_ID.test(original.id || "") || seenPackages.has(original.id) ||
          !Object.hasOwn(KIND_ORDER, original.type))
        invalid("Invalid or repeated discovered package");
      seenPackages.add(original.id);
      const patch = packagePatches.get(original.id) || {};
      const type = patch.kind || original.type;
      const title = patch.title || original.title;
      const gameId = patch.gameId || source.id;
      const pkg = { ...original, type, title,
        file: { ...record(original.file, "discovered package file") } };
      if (!groups.has(gameId)) groups.set(gameId, []);
      groups.get(gameId).push({ package: pkg, source });
    }
  }

  const games = [];
  for (const [id, items] of groups) {
    items.sort(comparePackages);
    const representative = items.find(item => item.package.type === "base") || items[0];
    const source = representative.source;
    const game = { id, title: representative.package.title || source.title,
      platform: items.some(item => item.package.platform === "PS5") ? "PS5" : source.platform,
      packages: items.map(item => item.package) };
    const firstSeen = (items.some(item => item.package.type === "base") ?
      items.filter(item => item.package.type === "base") : items)
      .map(item => item.package.firstSeenAt).filter(Boolean).sort();
    const updates = items.filter(item => item.package.type === "update")
      .map(item => item.package.firstSeenAt).filter(Boolean).sort();
    game.addedAt = firstSeen[0] || "";
    game.hasUpdates = items.some(item => item.package.type === "update");
    game.updateAddedAt = updates.at(-1) || "";
    if (Object.hasOwn(source, "description")) game.description = source.description;
    if (Array.isArray(source.genres)) game.genres = [...source.genres];
    for (const kind of ["cover", "hero"])
      if (source[kind]) game[kind] = art(source[kind], `discovered ${kind}`);
    if (source.hidden === true) game.hidden = true;

    const patch = gamePatches.get(id);
    if (patch) {
      if (patch.title) game.title = patch.title;
      if (patch.description !== undefined && patch.description !== null)
        game.description = patch.description;
      if (patch.genres !== undefined && patch.genres !== null)
        game.genres = [...patch.genres];
      for (const kind of ["cover", "hero"])
        if (Object.hasOwn(patch, kind)) {
          if (patch[kind] === null) delete game[kind];
          else game[kind] = { ...patch[kind] };
        }
      if (patch.hidden !== undefined && patch.hidden !== null)
        game.hidden = patch.hidden;
    }
    games.push(game);
  }
  games.sort((a, b) => a.title.localeCompare(b.title) || a.id.localeCompare(b.id));
  return { version: 1, games };
}

module.exports = { applyScanOverrides };
