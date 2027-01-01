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

// A queued or resumable install holds a package ID and its game selection.
// Keep that game's manifest and every compiled package record byte-identical.
// Other games may be added, removed, or updated while the transfer runs.
function isSafeCatalogChangeDuringTransfers(current, proposed, heldPackageIds) {
  if (!Array.isArray(current?.manifest?.games) ||
      !Array.isArray(proposed?.manifest?.games) ||
      !(current.packages instanceof Map) ||
      !(proposed.packages instanceof Map) ||
      !(heldPackageIds instanceof Set)) return false;
  const currentGames = new Map(current.manifest.games.map(game => [game.id, game]));
  const nextGames = new Map(proposed.manifest.games.map(game => [game.id, game]));
  if (currentGames.size !== current.manifest.games.length ||
      nextGames.size !== proposed.manifest.games.length) return false;
  for (const id of heldPackageIds) {
    const pkg = current.packages.get(id);
    if (!pkg || !isDeepStrictEqual(pkg, proposed.packages.get(id))) return false;
    const game = currentGames.get(pkg.gameId);
    if (!game || !isDeepStrictEqual(game, nextGames.get(pkg.gameId)) ||
        !Array.isArray(game.packages)) return false;
    for (const member of game.packages)
      if (!isDeepStrictEqual(current.packages.get(member.id),
          proposed.packages.get(member.id))) return false;
  }
  return true;
}

// A changed held game must not hold unrelated new games out of the Store.
// Keep held games unchanged until their transfers finish and publish the
// remaining ready changes. The caller still compiles and runs the full
// transfer-safety check, including derived fields such as backport status.
function publishableManifestDuringTransfers(current, proposed, heldPackageIds) {
  if (!Array.isArray(current?.manifest?.games) ||
      !Array.isArray(proposed?.manifest?.games) ||
      !(current.packages instanceof Map) ||
      !(proposed.packages instanceof Map) ||
      !(heldPackageIds instanceof Set)) return null;
  const currentGames = new Map(current.manifest.games.map(game => [game.id, game]));
  const nextGames = new Map(proposed.manifest.games.map(game => [game.id, game]));
  if (currentGames.size !== current.manifest.games.length ||
      nextGames.size !== proposed.manifest.games.length) return null;
  const heldGames = new Set();
  const heldGamePackageIds = new Set();
  for (const id of heldPackageIds) {
    const pkg = current.packages.get(id);
    const game = pkg && currentGames.get(pkg.gameId);
    if (!game || !Array.isArray(game.packages)) return null;
    heldGames.add(game.id);
    for (const member of game.packages) heldGamePackageIds.add(member.id);
  }
  const selected = [];
  const selectedPackageIds = new Set();
  let deferred = false;
  function retain(game) {
    selected.push(game);
    for (const pkg of game.packages || []) selectedPackageIds.add(pkg.id);
  }
  for (const game of current.manifest.games) {
    const replacement = nextGames.get(game.id);
    nextGames.delete(game.id);
    if (heldGames.has(game.id)) {
      retain(game);
      if (!isDeepStrictEqual(game, replacement)) deferred = true;
      continue;
    }
    if (!replacement) continue;
    if (!Array.isArray(replacement.packages) || replacement.packages.some(pkg =>
        heldGamePackageIds.has(pkg.id) || selectedPackageIds.has(pkg.id))) {
      retain(game);
      deferred = true;
    } else retain(replacement);
  }
  for (const game of nextGames.values()) {
    if (!Array.isArray(game.packages) || game.packages.some(pkg =>
        heldGamePackageIds.has(pkg.id) || selectedPackageIds.has(pkg.id))) {
      deferred = true;
      continue;
    }
    retain(game);
  }
  selected.sort((a, b) => a.title.localeCompare(b.title) ||
    a.id.localeCompare(b.id));
  return { manifest: { version: proposed.manifest.version, games: selected },
    deferred };
}

module.exports = { isAdditiveCatalogChange, isSafeCatalogChangeDuringTransfers,
  publishableManifestDuringTransfers };
