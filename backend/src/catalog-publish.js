"use strict";

const { isDeepStrictEqual } = require("node:util");

// An install job can retain a package ID for resuming after a network outage.
// A scan may publish newly discovered games while that job exists, provided
// every previously published game and package remains exactly as it was.
function isAdditiveCatalogChange(current, proposed) {
  if (!Array.isArray(current?.manifest?.games) ||
      !Array.isArray(proposed?.manifest?.games) ||
      !(current.packages instanceof Map) ||
      !(proposed.packages instanceof Map)) return false;

  const nextGames = new Map(proposed.manifest.games.map(game => [game.id, game]));
  if (nextGames.size !== proposed.manifest.games.length) return false;
  for (const game of current.manifest.games)
    if (!isDeepStrictEqual(game, nextGames.get(game.id))) return false;

  for (const [id, pkg] of current.packages)
    if (!isDeepStrictEqual(pkg, proposed.packages.get(id))) return false;
  return true;
}

function inStagingDirectory(pkg) {
  const file = pkg?.file?.file ?? pkg?.file?.path;
  return typeof file === "string" &&
    file.split("/").slice(0, -1).some(folder => folder.startsWith("."));
}

// A copy/extractor may briefly expose valid PKGs inside a hidden temporary
// folder. Once the scanner excludes that folder, retract those packages even
// while an unrelated install is active. Never retract a package held by a
// queued or resumable job, or change any established non-staging game.
function isSafeCatalogChangeDuringTransfers(current, proposed, heldPackageIds) {
  if (!Array.isArray(current?.manifest?.games) ||
      !Array.isArray(proposed?.manifest?.games) ||
      !(current.packages instanceof Map) ||
      !(proposed.packages instanceof Map) ||
      !(heldPackageIds instanceof Set)) return false;
  const nextGames = new Map(proposed.manifest.games.map(game => [game.id, game]));
  if (nextGames.size !== proposed.manifest.games.length) return false;
  for (const game of current.manifest.games) {
    if (isDeepStrictEqual(game, nextGames.get(game.id))) continue;
    if (!Array.isArray(game.packages) || !game.packages.length ||
        !game.packages.every(pkg =>
          inStagingDirectory(pkg) && !heldPackageIds.has(pkg.id))) return false;
  }
  for (const [id, pkg] of current.packages) {
    if (proposed.packages.has(id)) {
      if (!isDeepStrictEqual(pkg, proposed.packages.get(id))) return false;
    } else if (!inStagingDirectory(pkg) || heldPackageIds.has(id)) return false;
  }
  return true;
}

module.exports = { isAdditiveCatalogChange, isSafeCatalogChangeDuringTransfers };
