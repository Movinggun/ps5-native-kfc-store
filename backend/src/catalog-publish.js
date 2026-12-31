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

module.exports = { isAdditiveCatalogChange };
