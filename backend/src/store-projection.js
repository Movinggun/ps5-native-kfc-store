"use strict";

const { projectCatalog } = require("./store-ems-projection");

const PAGE_SIZE = 20;
const MAX_PACKAGES = 1000;
const MAX_NATIVE_BYTES = 128 * 1024;
const MAX_NATIVE_EXTENDED_BYTES = 256 * 1024;
const FALLBACK_COVER_PATH = "/api/art/store-cover-v1.png";

// The native visual loader reads the UTF-8 JSON, then embeds it in bounded
// ASCII JavaScript string stages. Account for both sizes before publication.
function fitsNativeV1(snapshot, maxBytes) {
  const json = JSON.stringify(snapshot);
  if (Buffer.byteLength(json, "utf8") > maxBytes) return false;
  let encoded = 0;
  for (let i = 0; i < json.length; ++i) {
    const code = json.charCodeAt(i);
    encoded += code === 34 || code === 92 ? 2 :
      code < 32 || code === 127 || code >= 128 ? 6 : 1;
    if (encoded > maxBytes) return false;
  }
  return true;
}

// Keep every product, its covers and the complete published layout when a
// growing catalog crosses the visual snapshot limit. Shorten optional game
// descriptions before falling back to ordinary art for campaign cards.
function nativeV1Snapshot(storeSafe, layout, { maxBytes = MAX_NATIVE_BYTES } = {}) {
  if (maxBytes !== MAX_NATIVE_BYTES && maxBytes !== MAX_NATIVE_EXTENDED_BYTES)
    throw new RangeError("unsupported native Store visual size limit");
  const snapshot = { ...storeSafe, nativeStoreLayout: layout };
  if (fitsNativeV1(snapshot, maxBytes)) return snapshot;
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
          const images = item.media.images;
          const covers = images.filter(image =>
            !image.type.startsWith("PROMO_") && image.type !== "HERO_BANNER");
          // A hero may be the only artwork. The Store builds detail pages
          // for every product, including titles outside the visible shelves.
          item.media = { ...item.media, images: covers.length ? covers :
            [images.find(image => image.type === "HERO_BANNER") || images[0]].filter(Boolean) };
        }
        return item;
      })
    }));
    const compact = { ...snapshot, categoryPages: pages, categoryResponse: pages[0] };
    if (fitsNativeV1(compact, maxBytes)) return compact;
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
  // Keep the fallback out of the saved inventory and artwork enrichment.
  // Real artwork automatically takes its place on the next projection.
  const displayGames = games.map(game =>
    game && !game.coverUrl && !game.heroUrl && !game.backgroundUrl ?
      { ...game, coverUrl: FALLBACK_COVER_PATH } : game);
  const first = projectCatalog(displayGames, { origin, offset: 0, limit: PAGE_SIZE });
  const total = first.categoryResponse.totalNumProducts;
  if (!total || total > MAX_PACKAGES) {
    throw Object.assign(new Error("Store package count is outside the supported range"),
      { status: 409 });
  }
  const categoryPages = [first.categoryResponse];
  for (let offset = PAGE_SIZE; offset < total; offset += PAGE_SIZE) {
    const page = projectCatalog(displayGames, { origin, offset, limit: PAGE_SIZE });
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

module.exports = { storeProjection, guestStoreProjection, nativeV1Snapshot,
  PAGE_SIZE, MAX_PACKAGES, MAX_NATIVE_BYTES, MAX_NATIVE_EXTENDED_BYTES,
  FALLBACK_COVER_PATH };
