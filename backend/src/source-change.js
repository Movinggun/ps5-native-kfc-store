"use strict";

const fs = require("node:fs");
const fsp = require("node:fs/promises");
const path = require("node:path");
const crypto = require("node:crypto");
const { isDeepStrictEqual } = require("node:util");
const { parseConfig } = require("./config");
const { createCatalogWatcher } = require("./catalog-watch");
const { applyScanOverrides } = require("./catalog-overrides");
const { isSafeCatalogChangeDuringTransfers } = require("./catalog-publish");
const { sourceCounts, sourceRevision, validateSources, validateManualFolders } = require("./source-folders");

function conflict(message) { throw Object.assign(new Error(message), { status: 409 }); }

// Corrections are keyed by source ID plus relative filename. Remember their
// original folders even through a remove/save/re-add sequence. Infer the
// origin of corrections made by older versions from the current inventory.
function correctionFolders(saved, current, previous, directories) {
  const origins = { ...saved.packageOverrideSources };
  for (const game of current.manifest.games)
    for (const pkg of Array.isArray(game.packages) ? game.packages : [])
      if (pkg?.file && saved.packageOverrides?.[pkg.id] && !origins[pkg.id]) {
        const id = pkg.file.directory;
        origins[pkg.id] = { id, path: previous.get(id) };
      }
  for (const [id, origin] of Object.entries(origins)) {
    if (!saved.packageOverrides?.[id]) delete origins[id];
    else if (directories.has(origin.id) && directories.get(origin.id) !== origin.path)
      conflict("Source " + origin.id + " has package corrections. Use a different source name for the new folder.");
  }
  return origins;
}

function cleanup(file) {
  try { fs.rmSync(file, { force: true }); }
  catch (cause) { console.warn("Could not remove temporary source file:", cause); }
}

// The server continues to use the old snapshot during discovery. Keep the
// final renames and state revision synchronous so requests cannot observe a
// partial switch. On failure restore the old files before returning control.
function commitFiles(config, entries, manifest, staging, state, origins) {
  const suffix = "." + crypto.randomUUID();
  const pending = [], replaced = [];
  function stageJson(file, value) {
    const temporary = file + suffix + ".tmp";
    pending.push({ file, temporary });
    fs.writeFileSync(temporary, JSON.stringify(value, null, 2) + "\n",
      { flag: "wx", mode: 0o600 });
  }

  try {
    const settings = JSON.parse(fs.readFileSync(config.configFile, "utf8"));
    const previous = parseConfig(settings, config.configFile);
    if (sourceRevision(previous.packageDirectories) !== sourceRevision(config.packageDirectories) ||
        previous.catalogFile !== config.catalogFile || previous.scan.enabled !== !!staging)
      conflict("Store settings changed on disk. Restart the server before saving folders.");
    const candidate = { ...settings, packageDirectories: entries };
    parseConfig(candidate, config.configFile);
    stageJson(config.configFile, candidate);
    if (staging) {
      stageJson(config.catalogFile, manifest);
      for (const name of fs.readdirSync(staging)) {
        if (!/^[a-f0-9]{24}-(cover|hero)\.png$/.test(name)) continue;
        pending.push({ file: path.join(config.generatedArtworkDirectory, name),
          temporary: path.join(staging, name), artwork: true });
      }
    }
    for (const { file, temporary, artwork } of pending) {
      const stat = fs.lstatSync(file, { throwIfNoEntry: false });
      if (stat && !stat.isFile()) conflict("Store settings and media must be regular files.");
      const backup = stat ? file + suffix + ".bak" : null;
      // Artwork may be large. Move it aside on its own volume instead of
      // making a second full copy on the server's event loop.
      if (backup && artwork) fs.renameSync(file, backup);
      else if (backup) fs.copyFileSync(file, backup, fs.constants.COPYFILE_EXCL);
      replaced.push({ file, backup });
      fs.renameSync(temporary, file);
    }
    const revision = state.update(data => {
      data.packageOverrideSources = origins;
      return ++data.catalogRevision;
    });
    for (const { backup } of replaced) if (backup) cleanup(backup);
    return revision;
  } catch (cause) {
    for (const { file, backup } of replaced.reverse()) {
      try {
        if (backup) fs.renameSync(backup, file);
        else cleanup(file);
      } catch (failure) { console.error("Could not restore source file:", file, failure); }
    }
    throw cause;
  } finally {
    for (const { temporary, artwork } of pending) if (!artwork) cleanup(temporary);
  }
}

async function changeSources({ config, state, catalog, scanner, sources,
    onChange, validateProjection, publish }) {
  if (!config.configFile) conflict("A saved configuration is required to change package folders.");
  const { entries, directories, checked } = await validateSources(sources);
  const candidate = { ...config, packageDirectories: directories };
  const current = catalog.read();
  const origins = correctionFolders(state.read(), current, config.packageDirectories, directories);
  const nextScanner = scanner ? scanner.forSources(candidate) : null;
  let watcher = null, staging = null;
  try {
    let result = null;
    let manifest = current.manifest;
    if (nextScanner) {
      // Attach before discovery so files copied during a long scan trigger a
      // follow-up scan. The old watcher remains live until publication.
      watcher = createCatalogWatcher(candidate, onChange);
      await watcher.start();
      await fsp.mkdir(config.generatedArtworkDirectory, { recursive: true });
      staging = await fsp.mkdtemp(path.join(config.generatedArtworkDirectory, ".sources-"));
      result = await nextScanner.scan({ artDirectory: staging });
      if (result.stats.unavailableRoots)
        conflict("A package folder became unavailable. Check the folders and try again.");
      manifest = applyScanOverrides(result.manifest,
        state.read().catalogOverrides || {}, state.read().packageOverrides || {});
    } else {
      await validateManualFolders(manifest, directories, config.packageDirectories);
      const disk = JSON.parse(await fsp.readFile(config.catalogFile, "utf8"));
      if (!isDeepStrictEqual(disk, manifest))
        conflict("The manual catalog changed on disk. Restart the server before saving folders.");
    }
    const staged = catalog.stageSources(manifest, directories);
    if (staged.next.packages.size) validateProjection(staged.next);

    // A job may have started while the candidate scan was running. Include
    // disconnected jobs because a range retry must still address the same file.
    const held = new Set(Object.values(state.read().jobs).filter(job =>
      job.phase === "queued" || job.phase === "downloading").map(job => job.packageId));
    if (held.size && !isSafeCatalogChangeDuringTransfers(current, staged.next, held))
      conflict("Wait for downloads using these folders to finish, or cancel them before saving.");
    const rows = sourceCounts(checked, staged.next);
    const revision = commitFiles(config, entries, manifest, staging, state, origins);
    staged.publish();
    publish(nextScanner, watcher, result);
    watcher = null;
    return { sources: rows, revision: sourceRevision(directories),
      scan: result ? { ...result.stats, published: true, revision } : null };
  } finally {
    watcher?.close();
    if (staging) fsp.rm(staging, { recursive: true, force: true }).catch(cause =>
      console.warn("Could not remove temporary source artwork:", cause));
  }
}

module.exports = { changeSources };
