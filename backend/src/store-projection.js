"use strict";

const { projectCatalog } = require("./store-ems-projection");
const { PLACEHOLDER_PATH } = require("./store-placeholder");

const PAGE_SIZE = 20;
const MAX_PACKAGES = 1000;
const MAX_NATIVE_BYTES = 128 * 1024;

// The v1 client serializes its visual snapshot as ASCII. Non-ASCII UTF-16
// code units each take six bytes (including both halves of a surrogate pair).
function fitsNativeV1(snapshot) {
  const json = JSON.stringify(snapshot);
  return json.length <= MAX_NATIVE_BYTES &&
    json.length + 5 * (json.match(/[^\x00-\x7f]/g) || []).length <= MAX_NATIVE_BYTES;
}

// Keep every product, its covers and the complete published layout when a
// growing catalog crosses the visual snapshot limit. Shorten optional game
// descriptions before falling back to ordinary art for campaign cards.
function nativeV1Snapshot(storeSafe, layout) {
  const snapshot = { ...storeSafe, nativeStoreLayout: layout };
  if (fitsNativeV1(snapshot)) return snapshot;
  for (const max of [240, 80, 0, -1]) {
    const pages = storeSafe.categoryPages.map(page => ({ ...page,
      products: page.products.map(product => {
        const item = { ...product };
        if (max <= 0) delete item.description;
        else if (item.description?.length > max)
          item.description = item.description.slice(0, max - 3).replace(/[\uD800-\uDBFF]$/, "") + "...";
        if (max < 0) {
          delete item.campaignArtwork;
          if (item.nameEn === item.name) delete item.nameEn;
          item.media = { ...item.media, images: item.media.images.filter(image =>
            !image.type.startsWith("PROMO_") && image.type !== "HERO_BANNER") };
        }
        return item;
      })
    }));
    const compact = { ...snapshot, categoryPages: pages, categoryResponse: pages[0] };
    if (fitsNativeV1(compact)) return compact;
  }
  return null;
}

// Called only after catalog.read authentication. Return the visual response
// and the selection table separately so the native caller can keep package
// IDs out of the Store executor.
function storeProjection(games, origin) {
  if (!Array.isArray(games) || !games.length) {
    throw Object.assign(new Error("No Store packages are indexed"), { status: 409 });
  }
  // The native client builds detail views for every package before showing
  // any shelf. One artless DLC otherwise aborts the entire Store layout.
  // Do not mutate scanned metadata or replace artwork a game already has.
  games = games.map(game => game.coverUrl ? game : {
    ...game,
    coverUrl: game.heroUrl || game.backgroundUrl ||
      new URL(PLACEHOLDER_PATH, origin).href
  });
  const first = projectCatalog(games, { origin, offset: 0, limit: PAGE_SIZE });
  const total = first.categoryResponse.totalNumProducts;
  if (!total || total > MAX_PACKAGES) {
    throw Object.assign(new Error("Store package count is outside the supported range"),
      { status: 409 });
  }
  const categoryPages = [first.categoryResponse];
  for (let offset = PAGE_SIZE; offset < total; offset += PAGE_SIZE) {
    const page = projectCatalog(games, { origin, offset, limit: PAGE_SIZE });
    categoryPages.push(page.categoryResponse);
  }
  return {
    version: 1,
    storeSafe: {
      view: first.view,
      categoryResponse: first.categoryResponse,
      categoryPages
    },
    packageSelections: first.packageSelections
  };
}

// A signed-out Store still needs visual products to render its account entry.
// Keep the guest envelope explicit: packageSelections and the indexed package
// IDs never leave the authenticated projection route.
function guestStoreProjection(games, origin) {
  const { storeSafe } = storeProjection(games, origin);
  return {
    version: 1,
    installEnabled: false,
    storeSafe: {
      view: storeSafe.view,
      categoryResponse: storeSafe.categoryResponse,
      categoryPages: storeSafe.categoryPages
    }
  };
}

module.exports = { storeProjection, guestStoreProjection, nativeV1Snapshot, PAGE_SIZE, MAX_PACKAGES };
