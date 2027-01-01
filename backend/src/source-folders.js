"use strict";

const fsp = require("node:fs/promises");
const crypto = require("node:crypto");
const os = require("node:os");
const path = require("node:path");
const { ID } = require("./config");
const { verifyInside, mediaRef } = require("./catalog");
const { walkPkgs, detectPkgPlatform, inspectPkg } = require("./pkg");

function invalid(message) { throw Object.assign(new Error(message), { status: 400 }); }

function sourceRevision(directories) {
  return crypto.createHash("sha256").update(JSON.stringify([...directories])).digest("hex");
}

// Derive picker shortcuts from known locations without touching an unrelated
// (possibly disconnected) mapped drive. Other paths can be entered directly.
function filesystemRoots(folders) {
  if (process.platform !== "win32") return ["/"];
  const locations = [os.homedir(), process.execPath, process.cwd(), ...folders];
  return [...new Set(locations.map(location => path.parse(location).root).filter(Boolean))].sort();
}

function folderPath(input) {
  if (typeof input !== "string" || !input.trim() || input.length > 4096 ||
      input.includes("\0")) invalid("Enter a valid folder path.");
  return path.resolve(input.trim());
}

function folderError(cause) {
  return cause.code === "ENOENT" ? "Folder does not exist." :
    cause.code === "EACCES" || cause.code === "EPERM" ?
      "This server cannot read the folder. Check permissions or the network share." :
      "This server cannot open the folder.";
}

async function listSubdirectories(input) {
  const directory = folderPath(input);
  try {
    const entries = (await fsp.readdir(directory, { withFileTypes: true }))
      .filter(item => item.isDirectory()).map(item => item.name)
      .sort((a, b) => a.localeCompare(b)).slice(0, 500);
    return { path: directory, parent: path.dirname(directory), entries };
  } catch (cause) { invalid(folderError(cause)); }
}

async function inspectDirectory(input, { scanPackages = false, maxDepth = 10 } = {}) {
  if (typeof input === "string" && !input.trim())
    return { path: "", readable: false, message: "Choose a folder." };
  const directory = folderPath(input);
  try {
    const stat = await fsp.stat(directory);
    if (!stat.isDirectory()) return { path: directory, readable: false,
      message: "This path is a file, not a folder." };
    const names = await fsp.readdir(directory, { withFileTypes: true });
    const result = { path: directory, readable: true,
      pkgFilesHere: names.filter(item => item.isFile() && /\.pkg$/i.test(item.name)).length,
      message: "Folder is readable. The scanner also checks subfolders." };
    if (scanPackages) {
      const roots = new Map([["check", directory]]);
      let count = 0, ps4Packages = 0, ps5Packages = 0, unreadableDirectories = 0;
      for await (const file of walkPkgs(directory, maxDepth,
          () => { unreadableDirectories++; })) {
        if (++count > 1000) break;
        try {
          const media = await verifyInside({ directory: "check", full: file }, roots);
          const platform = await detectPkgPlatform(media.full);
          if (platform === "PS5") ps5Packages++;
          if (platform === "PS4") ps4Packages++;
        } catch { /* A file can disappear while counting. */ }
      }
      Object.assign(result, { pkgFilesTotal: Math.min(count, 1000),
        pkgFilesTruncated: count > 1000, ps4Packages, ps5Packages, unreadableDirectories });
    }
    return result;
  } catch (cause) {
    return { path: directory, readable: false, message: folderError(cause) };
  }
}

function contains(root, other) {
  const relative = path.relative(root, other);
  return !path.isAbsolute(relative) && relative !== ".." &&
    !relative.startsWith(".." + path.sep);
}

// Check both configured paths and real locations. A junction or symlink can
// otherwise give a single physical package two different catalog IDs.
async function resolveRoots(directories, { allowOffline = false } = {}) {
  const roots = new Map();
  for (const [id, folder] of directories) {
    let real;
    try { real = await fsp.realpath(folder); }
    catch (cause) {
      if (!allowOffline) invalid(id + " — " + folderError(cause));
    }
    for (const [otherId, otherReal] of roots) {
      const other = directories.get(otherId);
      if (contains(folder, other) || contains(other, folder) ||
          (real && otherReal && (contains(real, otherReal) || contains(otherReal, real))))
        invalid("Package folders overlap. Choose separate locations for " + id + " and " + otherId + ".");
    }
    roots.set(id, real);
  }
  return roots;
}

function sourceId(name) {
  if (ID.test(name)) return name;
  const value = name.toLowerCase().replace(/[^a-z0-9_-]+/g, "-").replace(/^-+|-+$/g, "");
  return (/^[a-z]/.test(value) ? value : "src-" + (value || "packages")).slice(0, 40);
}

async function validateSources(sources, reservedIds = []) {
  if (!Array.isArray(sources) || !sources.length || sources.length > 32)
    invalid("Choose between 1 and 32 package folders.");
  const used = new Set();
  const entries = sources.map(row => {
    const folder = folderPath(row?.path);
    if (row.id !== undefined && (typeof row.id !== "string" || row.id.length > 40))
      invalid("Use a source name of up to 40 characters.");
    const id = row.id?.trim() ? sourceId(row.id.trim()) : "";
    if (id && (!ID.test(id) || used.has(id))) invalid("Use a distinct name for each source.");
    if (id) used.add(id);
    return { id, path: folder };
  });
  // Reserve removed IDs when running setup over an existing inventory.
  // The next server start must not seed the new root with its old files.
  for (const id of reservedIds) used.add(id);
  for (const row of entries) {
    if (row.id) continue;
    const base = sourceId(path.basename(row.path) || "packages");
    row.id = base;
    for (let index = 2; used.has(row.id); index++) {
      const suffix = String(index);
      row.id = base.slice(0, 40 - suffix.length) + suffix;
    }
    used.add(row.id);
  }
  const directories = new Map(entries.map(row => [row.id, row.path]));
  await resolveRoots(directories);
  const checked = await inspectSources(directories);
  for (const row of checked)
    if (!row.readable) invalid(row.id + " — " + row.message);
  return { entries, directories, checked };
}

function inspectSources(directories) {
  return Promise.all([...directories].map(async ([id, folder]) =>
    ({ id, ...await inspectDirectory(folder) })));
}

function sourceCounts(checked, catalog) {
  const byId = new Map(checked.map(row => [row.id, { ...row,
    indexedPackages: 0, ps4Packages: 0, ps5Packages: 0 }]));
  for (const pkg of catalog.packages.values()) {
    const row = byId.get(pkg.file.directory);
    row.indexedPackages++;
    if (pkg.platform === "PS5") row.ps5Packages++;
    if (pkg.platform === "PS4") row.ps4Packages++;
  }
  return [...byId.values()];
}

async function validateManualFolders(manifest, directories, previous) {
  // Catalog compilation skips hidden games. Check those references too so a
  // later unhide cannot restore a package pointing to a removed folder.
  for (const game of manifest.games) {
    if (game.packages !== undefined && !Array.isArray(game.packages))
      invalid("Invalid manual package list for " + game.id + ".");
    for (const pkg of game.packages || []) {
      const ref = mediaRef(pkg?.file, directories, /\.pkg$/i);
      if (directories.get(ref.directory) === previous.get(ref.directory)) continue;
      let media;
      try { media = await verifyInside(ref, directories); }
      catch { invalid("The new source cannot supply the manual catalog file " + ref.file + "."); }
      if (pkg.sizeBytes !== undefined && pkg.sizeBytes !== media.stat.size)
        invalid("The size of " + ref.file + " does not match the manual catalog.");
      let parsed;
      try {
        parsed = await inspectPkg(media.full, ref.file, media.stat, null, { includeArtwork: false });
      } catch { invalid("Cannot verify the replacement package " + ref.file + "."); }
      if (parsed.metadataStatus !== "parsed" || parsed.titleId !== pkg.titleId ||
          parsed.contentId !== pkg.contentId || parsed.platform !== (pkg.platform || game.platform))
        invalid("The identity of " + ref.file + " does not match the manual catalog.");
    }
  }
}

module.exports = { filesystemRoots, listSubdirectories, inspectDirectory, inspectSources,
  sourceCounts, sourceRevision, resolveRoots, validateSources, validateManualFolders };
