"use strict";

// This is an offline response-shape experiment. It does not serve HTTP, patch
// NPXS40047, resolve Sony product details, or start a package installation.

const { createHash } = require("node:crypto");

const SAFE_ID = /^[A-Za-z0-9_-]{3,80}$/;
const PACKAGE_ID = /^[a-f0-9]{24}$/;
const UUID = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
const CONTROL = /[\u0000-\u001f\u007f-\u009f]/g;
const KFC_NAMESPACE = Buffer.from("d3ba67aa9cdd4f2d87c952e78370e9e3", "hex");
// ProductID.from in the captured Store bundle accepts content-ID-shaped
// strings. This unregistered namespace is for intercepted local data only.
const SYNTHETIC_PRODUCT_PREFIX = "KF0000-KFCB00000_00-";

function syntheticUuid(value, role) {
  const bytes = createHash("sha1").update(KFC_NAMESPACE).update(`${role}:${value}`).digest();
  bytes[6] = (bytes[6] & 0x0f) | 0x50;
  bytes[8] = (bytes[8] & 0x3f) | 0x80;
  const hex = bytes.subarray(0, 16).toString("hex");
  return `${hex.slice(0, 8)}-${hex.slice(8, 12)}-${hex.slice(12, 16)}-${hex.slice(16, 20)}-${hex.slice(20)}`;
}

function syntheticProductId(value, role) {
  const label = createHash("sha256").update(KFC_NAMESPACE).update(`${role}:${value}`)
    .digest("hex").slice(0, 16).toUpperCase();
  return `${SYNTHETIC_PRODUCT_PREFIX}${label}`;
}

function requiredText(value, label, limit) {
  if (typeof value !== "string") throw new TypeError(`${label} must be a string`);
  const cleaned = value.replace(CONTROL, " ").trim();
  if (!cleaned || cleaned.length > limit) {
    throw new RangeError(`${label} must contain 1-${limit} printable characters`);
  }
  return cleaned;
}

function safeId(value, label) {
  if (typeof value !== "string" || !SAFE_ID.test(value)) {
    throw new TypeError(`${label} must be 3-80 letters, digits, hyphens, or underscores`);
  }
  return value;
}

function requireUuid(value, label) {
  if (typeof value !== "string" || !UUID.test(value)) {
    throw new TypeError(`${label} must be a UUID`);
  }
  return value;
}

function parseOrigin(value) {
  if (value === undefined) return null;
  const url = new URL(value);
  if (!["http:", "https:"].includes(url.protocol) || url.username || url.password ||
      url.pathname !== "/" || url.search || url.hash) {
    throw new TypeError("origin must be an HTTP(S) origin without credentials or a path");
  }
  return url;
}

function artworkUrl(value, origin, label = "coverUrl") {
  if (value === undefined || value === null || value === "") return undefined;
  if (typeof value !== "string" || value.length > 2000 || value.trim() !== value) {
    throw new TypeError(`${label} must be a trimmed URL of at most 2000 characters`);
  }
  const relative = value.startsWith("/") && !value.startsWith("//");
  if (!relative && !/^https?:\/\//i.test(value)) {
    throw new TypeError(`${label} must be root-relative or an absolute HTTP(S) URL`);
  }
  if (relative && !origin) throw new TypeError(`origin is required for relative ${label}`);
  const url = new URL(value, origin || undefined);
  if (!["http:", "https:"].includes(url.protocol) || url.username || url.password || url.hash ||
      (url.protocol === "http:" && (!origin || url.origin !== origin.origin)) ||
      (relative && url.origin !== origin.origin)) {
    throw new TypeError(`${label} must be HTTPS or an HTTP URL on the KFC origin`);
  }
  if (origin && url.origin === origin.origin &&
      !/^\/api\/(?:art|metadata-art|enriched-art)\/[A-Za-z0-9._-]+$/.test(url.pathname)) {
    throw new TypeError(`${label} on the KFC origin must use an artwork route`);
  }
  return url.href;
}

function optionalText(value, limit) {
  if (typeof value !== "string") return undefined;
  const text = value.replace(CONTROL, " ").trim();
  return text ? text.slice(0, limit) : undefined;
}

function safeGenres(value) {
  if (!Array.isArray(value)) return [];
  const genres = value.slice(0, 6).map(item => optionalText(item, 60)).filter(Boolean);
  return [...new Set(genres)];
}

/** Keep only KFC fields that the observed EMS view path can consume. */
function sanitizeKfcGame(raw, { origin } = {}) {
  if (!raw || typeof raw !== "object" || Array.isArray(raw)) {
    throw new TypeError("game must be an object");
  }
  const parsedOrigin = parseOrigin(origin);
  const id = safeId(raw.id, "game.id");
  const title = requiredText(raw.title || raw.name, "game.title", 200);
  const coverUrl = artworkUrl(raw.coverUrl, parsedOrigin);
  const heroUrl = artworkUrl(raw.heroUrl || raw.backgroundUrl, parsedOrigin, "heroUrl");
  const description = optionalText(raw.description, 700);
  const genres = safeGenres(raw.genres);
  const platform = ["PS4", "PS5"].includes(raw.platform) ? raw.platform : undefined;
  return {
    id,
    title,
    ...(platform ? { platform } : {}),
    ...(coverUrl ? { coverUrl } : {}),
    ...(heroUrl ? { heroUrl } : {}),
    ...(description ? { description } : {}),
    ...(genres.length ? { genres } : {})
  };
}

function component(gameId, type, role, x, y, width, height, attributes, language,
  categoryId) {
  const zoneId = syntheticUuid(gameId, `${role}-zone`);
  const id = `${syntheticUuid(gameId, `${role}-component`)}-001-${language}`;
  return {
    id,
    name: role,
    componentType: type,
    zoneId,
    offsetX: x,
    offsetY: y,
    offsetZ: 0,
    width,
    height,
    attributes,
    telemetryData: {
      emsComponentId: id,
      emsZoneId: zoneId,
      ...(categoryId ? { emsCategoryId: categoryId } : {})
    },
    criteriaGroups: { text: "" }
  };
}

function packageDescriptionFor(pkg, game, kind) {
  const packageDescription = optionalText(pkg.description, 700);
  if (kind === "base") return packageDescription || game.description;
  const context = kind === "update" ? `Update package for ${game.title}.` :
    `Add-on package for ${game.title}.`;
  if (!packageDescription || packageDescription.replace(/\s+/g, " ") ===
      game.description?.replace(/\s+/g, " ")) return context;
  return `${context} ${packageDescription}`.slice(0, 700);
}

function packageEntriesFor(raw, game) {
  const records = Array.isArray(raw.packages) ? raw.packages.map(pkg => ({ pkg })) :
    [
      ...(Array.isArray(raw.base) ? raw.base.map(pkg => ({ pkg, kind: "base" })) : []),
      ...(Array.isArray(raw.updates) ? raw.updates.map(pkg => ({ pkg, kind: "update" })) : []),
      ...(Array.isArray(raw.dlc) ? raw.dlc.map(pkg => ({ pkg, kind: "dlc" })) : [])
    ];
  const seenKind = { base: 0, update: 0, dlc: 0 };
  const baseCount = records.filter(({ pkg, kind: groupKind }) =>
    String(pkg?.type || pkg?.kind || groupKind || "").toLowerCase() === "base").length;
  return records.map(({ pkg, kind: groupKind }) => {
    if (!pkg || typeof pkg !== "object" || Array.isArray(pkg) ||
        typeof pkg.id !== "string" || !PACKAGE_ID.test(pkg.id)) {
      throw new TypeError("each KFC package ID must be exactly 24 lowercase hex characters");
    }
    const kind = String(pkg.type || pkg.kind || groupKind || "").toLowerCase();
    if (!Object.hasOwn(seenKind, kind)) throw new TypeError(`unsupported package kind for ${pkg.id}`);
    seenKind[kind]++;
    const version = typeof pkg.version === "string" && pkg.version.trim() ?
      requiredText(pkg.version, "package.version", 40) : "";
    const packageTitle = typeof (pkg.title || pkg.name) === "string" &&
      String(pkg.title || pkg.name).trim() ?
      requiredText(pkg.title || pkg.name, "package.title", 200) : "";
    let title = game.title;
    if (kind === "base" && baseCount > 1 && seenKind.base > 1) {
      title += ` — Edition ${seenKind.base}`;
    } else if (kind === "update") {
      title += ` — Update ${version ? `v${version}` : seenKind.update}`;
    } else if (kind === "dlc") {
      title += ` — ${packageTitle && packageTitle !== game.title ?
        packageTitle : `DLC ${seenKind.dlc}`}`;
    }
    title = title.slice(0, 200);
    return {
      gameId: game.id,
      packageId: pkg.id,
      kind,
      productId: syntheticProductId(pkg.id, "package-product"),
      title,
      // A grouped title may have a PS4 and a PS5 edition. allGames reports
      // PS5 for the group, but each edition belongs in its own platform pool.
      platform: ["PS4", "PS5"].includes(pkg.platform) ? pkg.platform : game.platform,
      coverUrl: game.coverUrl,
      heroUrl: game.heroUrl,
      description: packageDescriptionFor(pkg, game, kind),
      genres: game.genres
    };
  });
}

function productFromEntry(entry, country, language) {
  // Store category tiles request MASTER; detail and game-hub views request
  // GAMEHUB_COVER_ART. Both use the same public cover file.
  const images = entry.coverUrl ? [
    { url: entry.coverUrl, type: "GAMEHUB_COVER_ART", metadata: {} },
    { url: entry.coverUrl, type: "MASTER", metadata: {} }
  ] : [];
  if (entry.heroUrl) images.push({ url: entry.heroUrl, type: "HERO_BANNER", metadata: {} });
  return {
    id: entry.productId,
    country,
    language,
    name: entry.title,
    nameEn: entry.title,
    type: entry.kind === "dlc" ? "GAME.ADD_ON_UNIFIED_ENTITLEMENT" : "GAME.FULL_GAME",
    ...(entry.platform ? { targetPlatforms: [entry.platform] } : {}),
    ...(entry.description ? { description: entry.description } : {}),
    ...(entry.genres?.length ? { genres: entry.genres } : {}),
    ...(entry.kind ? { packageKind: entry.kind } : {}),
    media: { videos: [], images }
  };
}

/** Build one page of a KFC category and its stable ordinary Store view. */
function projectCatalog(rawGames, {
  origin,
  viewId,
  categoryId,
  shelfTitle = "KFC Store",
  entryMode = "packages",
  staticCard = "none",
  includeProductDetail = false,
  country = "GB",
  language = "en-GB",
  age = 18,
  offset = 0,
  limit = 20
} = {}) {
  if (!Array.isArray(rawGames) || rawGames.length > 100000) {
    throw new TypeError("games must be an array of at most 100000 entries");
  }
  const games = rawGames.map(raw => sanitizeKfcGame(raw, { origin }));
  if (new Set(games.map(game => game.id)).size !== games.length) {
    throw new TypeError("game IDs must be unique");
  }
  if (!["packages", "games"].includes(entryMode)) {
    throw new TypeError("entryMode must be packages or games");
  }
  const entries = entryMode === "packages" ? rawGames.flatMap((raw, i) => packageEntriesFor(raw, games[i])) :
    games.map(game => ({ ...game, gameId: game.id,
      productId: syntheticProductId(game.id, "game-product") }));
  if (new Set(entries.map(entry => entry.productId)).size !== entries.length) {
    throw new TypeError("package IDs must be unique across the catalog");
  }
  viewId = requireUuid(viewId || syntheticUuid("kfc-store-catalog", "view"), "viewId");
  categoryId = requireUuid(categoryId || syntheticUuid("kfc-store-catalog", "category"), "categoryId");
  if (!/^[A-Z]{2}$/.test(country)) throw new TypeError("country must be a two-letter code");
  if (!/^[a-z]{2}-[A-Z]{2}$/.test(language)) throw new TypeError("language must be a language-region tag");
  if (!Number.isInteger(age) || age < 0 || age > 120) throw new RangeError("age must be 0-120");
  if (!Number.isSafeInteger(offset) || offset < 0) throw new RangeError("offset must be a nonnegative integer");
  if (!Number.isSafeInteger(limit) || limit < 1 || limit > 200) throw new RangeError("limit must be 1-200");
  const label = requiredText(shelfTitle, "shelfTitle", 200);
  if (!["none", "image", "lightTile"].includes(staticCard)) {
    throw new TypeError("staticCard must be none, image, or lightTile");
  }
  if (typeof includeProductDetail !== "boolean") {
    throw new TypeError("includeProductDetail must be a boolean");
  }
  const page = entries.slice(offset, offset + limit);
  const featured = page[0];
  if (staticCard !== "none" && !featured?.coverUrl) {
    throw new TypeError("staticCard requires game.coverUrl");
  }
  if (includeProductDetail && !featured) {
    throw new TypeError("includeProductDetail requires a game on this page");
  }

  const experienceId = syntheticUuid("kfc", "experience");
  const blueprintId = syntheticUuid(viewId, "blueprint");
  const children = [component(viewId, "STRAND", "kfc-shelf", 160, 120, 1600, 330, {
    strandType: "SINGLE_ROW",
    aspectRatio: "1:1",
    previewType: "NONE",
    strandTileType: "PRODUCT_TILE",
    categoryId,
    title: label,
    maxResults: limit,
    reportingName: label,
    sendAnalyticsImpression: false
  }, language, categoryId)];
  if (staticCard !== "none") {
    children.push(component(viewId, "IMAGE", "kfc-cover", 160, 520, 240, 240, {
      imageUrl: featured.coverUrl,
      altText: featured.title,
      isFocusable: staticCard === "lightTile",
      reportingName: featured.title,
      sendAnalyticsImpression: false,
      ...(staticCard === "lightTile" ? {
        isProductTile: true,
        link: `PRODUCT:${featured.productId}`
      } : {})
    }, language));
    children.push(component(viewId, "SIMPLE-TEXT", "kfc-title", 160, 780, 1000, 70, {
      text: featured.title,
      isFocusable: false,
      isButton: false,
      reportingName: featured.title,
      sendAnalyticsImpression: false
    }, language));
  }

  const products = page.map(entry => productFromEntry(entry, country, language));
  return {
    view: {
      id: viewId,
      entityType: "VIEW",
      type: "STORE_STANDARD_VIEW",
      blueprintId,
      attributes: {
        width: 1920,
        height: 1080,
        offsetX: 0,
        offsetY: 0,
        offsetZ: 0,
        reportingName: label,
        fixedExperience: false,
        fixedVC: false
      },
      extendedAttributes: { pixelDensity: 2 },
      children,
      hasExperiment: false,
      telemetryData: {
        emsExperienceId: experienceId,
        emsViewId: viewId,
        emsBlueprintId: blueprintId
      },
      criteriaGroups: { text: "" }
    },
    categoryResponse: {
      categoryId,
      reportingName: label,
      localizedName: label,
      country,
      language,
      age,
      sortField: "",
      sortDirection: "",
      appliedFacets: "",
      categoryType: "SCP_PRODUCTS",
      limit,
      offset,
      numProducts: products.length,
      ...(entries.length <= limit ? { maxResults: limit } : {}),
      totalNumProducts: entries.length,
      allSortFields: [],
      facets: [],
      products
    },
    // KFC-only mapping for a trusted native bridge. Never merge this into an
    // EMS or Catalog response sent to Store JS.
    packageSelections: entryMode === "packages" ? entries.map(entry => ({
      storeProductId: entry.productId,
      gameId: entry.gameId,
      packageId: entry.packageId,
      kind: entry.kind
    })) : [],
    ...(includeProductDetail ? {
      // The captured detail endpoint returns a raw product object. These empty
      // collections deliberately cannot express Sony purchase/download CTAs.
      productDetailResponse: {
        ...products[0],
        skus: [],
        offers: { osls: [], skuRelevancy: [] }
      }
    } : {})
  };
}

/** Backward-compatible single-game convenience wrapper. */
function projectGame(raw, options = {}) {
  return projectCatalog([raw], { ...options, entryMode: "games", offset: 0, limit: 1 });
}

module.exports = { sanitizeKfcGame, projectCatalog, projectGame,
  syntheticProductId };
