"use strict";

// The stock Store supplies the component geometry. These are the tab and
// section slots that the native overlay can safely curate within it.
const TAB_SLOTS = [
  ["LATEST", "Latest", [
    ["LATESTNAVMUSTSEE", "KFC highlights"], ["LATESTBILLBOARDAD", "Featured game"],
    ["LATESTTOP10", "Featured games"], ["LATESTNAVWHATSHOT", "Explore games"],
    ["LATESTBYP", "PS5 games"], ["LATESTNAVFEATURED", "Selected games"],
    ["LATESTCOLLAPLTV", "Browse KFC Store"], ["LATESTUPSELLRECS", "More games to explore"],
    ["LATESTNAVNEW", "Game library"], ["PRE-ORDERS", "PS5 packages"],
    ["LATESTNAVEXPAND", "Game add-ons"], ["LATESTNAVTRENDING", "PS4 games"],
    ["LATESTNAVLINKS", "Browse all"]
  ]],
  ["CLLCTNS", "Collections", [
    ["CLLCTNSNAVFEAT", "KFC collections"], ["CLLCTNSNAVCURTDPS", "Game collections"],
    ["CLLCTNSNAVEDIT", "Spotlight"], ["CLLCTNSNAVSOON", "More PS5 games"],
    ["CLLCTNSNAVFTP", "Explore games"], ["GAME_DEMO", "Additional content"],
    ["CLLCTNSNAVLINKS", "Browse all"]
  ]],
  ["DEALS", "Deals", [
    ["DEALSNAVFEATURED", "Featured games"], ["DEALSNAVTOP", "KFC picks"],
    ["DEALSCOLLAPLTV", "More packages"], ["DEALSNAVPLUS", "Game updates"],
    ["ALL_DEALS", "All KFC packages"], ["DEALSNAVLINKS", "Browse all"]
  ]],
  ["SUBSCRIPTIONS", "Subscriptions", [
    ["SUBSPLUSINTRO", "KFC Store"], ["UBISOFT+", "PS5 packages"],
    ["GTA+", "PS4 games"], ["SUBSEAINTRO", "Expand your library"],
    ["SUBSGAMECAT", "PS5 game library"], ["SUBSMONTHLY", "Game add-ons"],
    ["SUBSNAVLINKS", "Browse all"]
  ]],
  ["BROWSE", "Browse", [
    ["BROWSEBYMOODGENRE", "Discover games"], ["BROWSE", "All KFC packages"]
  ]]
];
const POOLS = new Set(["auto", "all", "base", "ps5", "ps4", "update", "dlc", "extras"]);
const ARTWORK_MODES = new Set(["auto", "campaign", "hero", "cover"]);
const PRODUCT_ID = /^KF0000-KFCB00000_00-[A-F0-9]{16}$/;
// Mirror the native overlay's automatic shelf recipes for a useful admin
// preview. The console still owns the exact section geometry and artwork slots.
const PREVIEW_SHELVES = {
  "LATEST/LATESTTOP10": { pool: "base", limit: 12 },
  "LATEST/LATESTBYP": { pool: "ps5" },
  "LATEST/LATESTUPSELLRECS": { pool: "base", offset: 7, limit: 12 },
  "LATEST/LATESTNAVNEW": { pool: "base" },
  "LATEST/PRE-ORDERS": { pool: "ps5", offset: 11, limit: 12 },
  "LATEST/LATESTNAVEXPAND": { pool: "dlc" },
  "LATEST/LATESTNAVTRENDING": { pool: "ps4" },
  "CLLCTNS/CLLCTNSNAVSOON": { pool: "ps5", offset: 9, limit: 12 },
  "CLLCTNS/GAME_DEMO": { pool: "extras" },
  "DEALS/DEALSNAVPLUS": { pool: "update" },
  "DEALS/ALL_DEALS": { pool: "all" },
  "SUBSCRIPTIONS/UBISOFT+": { pool: "ps5", offset: 3, limit: 8 },
  "SUBSCRIPTIONS/GTA+": { pool: "ps4" },
  "SUBSCRIPTIONS/SUBSGAMECAT": { pool: "ps5" },
  "SUBSCRIPTIONS/SUBSMONTHLY": { pool: "dlc" },
  "BROWSE/BROWSE": { pool: "all" }
};

function problem(message, status = 400) {
  return Object.assign(new Error(message), { status });
}

function defaultLayout() {
  return {
    version: 1,
    tabs: TAB_SLOTS.map(([id, label]) => ({ id, label, visible: true })),
    sections: TAB_SLOTS.flatMap(([tabId, , slots]) => slots.map(([slug, title]) => ({
      key: `${tabId}/${slug}`, title, visible: true,
      featuredProductId: "", headline: "", summary: "", artworkMode: "auto",
      pool: "auto", pinnedProductIds: [], excludedProductIds: [],
      includeNew: true, limit: null
    })))
  };
}

function checkKeys(value, allowed, label) {
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      Object.keys(value).some(key => !allowed.includes(key)))
    throw problem(`Invalid ${label}`);
}

function label(value, name, max) {
  if (typeof value !== "string" || value !== value.trim() ||
      !value || value.length > max || /[\u0000-\u001f\u007f-\u009f]/.test(value))
    throw problem(`${name} must be 1-${max} printable characters`);
  return value;
}

function validateLayout(input, availableIds) {
  checkKeys(input, ["version", "tabs", "sections"], "native Store layout");
  if (input.version !== 1) throw problem("Unsupported native Store layout version");
  if (!Array.isArray(input.tabs) || input.tabs.length !== TAB_SLOTS.length ||
      !Array.isArray(input.sections) || input.sections.length !==
        TAB_SLOTS.reduce((n, tab) => n + tab[2].length, 0))
    throw problem("Native Store layout must include every tab and section slot");
  const expectedTabs = new Set(TAB_SLOTS.map(tab => tab[0]));
  const expectedSections = new Set(TAB_SLOTS.flatMap(([id, , slots]) =>
    slots.map(([slug]) => `${id}/${slug}`)));
  const tabs = input.tabs.map(tab => {
    checkKeys(tab, ["id", "label", "visible"], "Store tab");
    if (!expectedTabs.delete(tab.id) || typeof tab.visible !== "boolean")
      throw problem("Unknown or repeated Store tab");
    return { id: tab.id, label: label(tab.label, "Tab label", 40), visible: tab.visible };
  });
  if (!tabs.some(tab => tab.visible)) throw problem("At least one tab must remain visible");
  const sections = input.sections.map(section => {
    checkKeys(section, ["key", "title", "visible", "featuredProductId",
      "headline", "summary", "artworkMode", "pool",
      "pinnedProductIds", "excludedProductIds", "includeNew", "limit"], "Store section");
    if (!expectedSections.delete(section.key) || typeof section.visible !== "boolean" ||
        typeof section.includeNew !== "boolean" || !POOLS.has(section.pool) ||
        !ARTWORK_MODES.has(section.artworkMode))
      throw problem("Unknown or repeated Store section");
    if (typeof section.headline !== "string" || section.headline.length > 80 ||
        typeof section.summary !== "string" || section.summary.length > 280 ||
        /[\u0000-\u001f\u007f-\u009f]/.test(section.headline + section.summary))
      throw problem(`Invalid banner text in ${section.key}`);
    const tabId = section.key.split("/")[0];
    if (tabs.find(tab => tab.id === tabId)?.visible && section.visible &&
        !section.includeNew && !section.pinnedProductIds?.length)
      throw problem(`${section.key} needs a pinned game when automatic games are off`);
    const productId = section.featuredProductId || "";
    if (productId && (!PRODUCT_ID.test(productId) ||
        (availableIds && !availableIds.has(productId))))
      throw problem(`Unknown featured package in ${section.key}`);
    if (!Array.isArray(section.pinnedProductIds) || section.pinnedProductIds.length > 12 ||
        new Set(section.pinnedProductIds).size !== section.pinnedProductIds.length ||
        section.pinnedProductIds.some(id => !PRODUCT_ID.test(id) ||
          (availableIds && !availableIds.has(id))))
      throw problem(`Invalid pinned packages in ${section.key}`);
    const excludedProductIds = section.excludedProductIds ?? [];
    if (!Array.isArray(excludedProductIds) || excludedProductIds.length > 50 ||
        new Set(excludedProductIds).size !== excludedProductIds.length ||
        excludedProductIds.some(id => !PRODUCT_ID.test(id) ||
          (availableIds && !availableIds.has(id)) ||
          id === productId || section.pinnedProductIds.includes(id)) ||
        (availableIds?.size && excludedProductIds.length >= availableIds.size))
      throw problem(`Invalid excluded packages in ${section.key}`);
    if (section.limit !== null && (!Number.isInteger(section.limit) ||
        section.limit < 1 || section.limit > 100))
      throw problem(`Invalid package limit in ${section.key}`);
    return {
      key: section.key, title: label(section.title, "Section title", 80),
      visible: section.visible, featuredProductId: productId,
      headline: section.headline.trim(), summary: section.summary.trim(),
      artworkMode: section.artworkMode,
      pool: section.pool, pinnedProductIds: section.pinnedProductIds,
      excludedProductIds,
      includeNew: section.includeNew, limit: section.limit
    };
  });
  for (const tab of tabs.filter(item => item.visible)) {
    if (!sections.some(section => section.visible && section.key.startsWith(`${tab.id}/`)))
      throw problem(`${tab.label} needs at least one visible section`);
  }
  const layout = { version: 1, tabs, sections };
  if (Buffer.byteLength(JSON.stringify(layout)) > 24 * 1024)
    throw problem("Native Store layout exceeds the console transport limit", 413);
  return layout;
}

// Saved layouts and their history must survive catalog changes. Remove stale
// references only in the live copy. A missing last pin must not turn a manual
// shelf into a recommendation for unrelated products.
function reconcileSectionProducts(section, availableIds, missing) {
  function present(id) {
    if (!id || availableIds.has(id)) return true;
    missing.add(id);
    return false;
  }
  const featuredProductId = present(section.featuredProductId) ?
    section.featuredProductId : "";
  const pinnedProductIds = section.pinnedProductIds.filter(present);
  const excludedProductIds = section.excludedProductIds.filter(present);
  const allExcluded = availableIds.size > 0 && excludedProductIds.length >= availableIds.size;
  const emptyManual = !section.includeNew && !pinnedProductIds.length;
  return { ...section, featuredProductId, pinnedProductIds,
    excludedProductIds: allExcluded ? [] : excludedProductIds,
    visible: section.visible && !emptyManual && !allExcluded };
}

function reconcileV1LayoutToCatalog(input, availableIds) {
  const saved = validateLayout(input);
  const missing = new Set();
  const sections = saved.sections.map(section =>
    reconcileSectionProducts(section, availableIds, missing));
  const tabs = saved.tabs.map(tab => ({ ...tab,
    visible: tab.visible && sections.some(section => section.visible &&
      section.key.startsWith(`${tab.id}/`)) }));
  // The Store requires a visible landing page. If the last curated title was
  // removed, offer a clearly labelled Browse page until its pins return.
  if (!tabs.some(tab => tab.visible)) {
    const defaults = defaultLayout();
    Object.assign(tabs.find(tab => tab.id === "BROWSE"),
      defaults.tabs.find(tab => tab.id === "BROWSE"));
    for (const section of sections) {
      if (section.key === "BROWSE/BROWSE")
        Object.assign(section, defaults.sections.find(item => item.key === section.key));
      else if (section.key.startsWith("BROWSE/")) section.visible = false;
    }
  }
  return { layout: validateLayout({ version: 1, tabs, sections }, availableIds),
    missingProductIds: [...missing] };
}

function createNativeStoreLayout(db) {
  db.exec(`CREATE TABLE IF NOT EXISTS native_store_layout (
    id INTEGER PRIMARY KEY CHECK(id=1), revision INTEGER NOT NULL,
    value_json TEXT NOT NULL, updated_at INTEGER NOT NULL
  )`);
  db.exec(`CREATE TABLE IF NOT EXISTS native_store_layout_history (
    revision INTEGER PRIMARY KEY, value_json TEXT NOT NULL,
    updated_at INTEGER
  )`);
  function read() {
    const row = db.prepare("SELECT revision,value_json,updated_at FROM native_store_layout WHERE id=1").get();
    return row ? { revision: row.revision, updatedAt: row.updated_at,
      layout: validateLayout(JSON.parse(row.value_json)) } :
      { revision: 0, updatedAt: null, layout: defaultLayout() };
  }
  function write(expectedRevision, input, availableIds) {
    if (!Number.isInteger(expectedRevision) || expectedRevision < 0)
      throw problem("A valid layout revision is required");
    const layout = validateLayout(input, availableIds);
    db.exec("BEGIN IMMEDIATE");
    try {
      const current = db.prepare(`SELECT revision,value_json,updated_at
        FROM native_store_layout WHERE id=1`).get();
      const revision = current?.revision || 0;
      if (expectedRevision !== revision) throw problem("Native Store layout changed; reload before saving", 409);
      // Preserve the prior published layout in the same transaction as the
      // revisioned write. Failed writes leave both current and history intact.
      db.prepare(`INSERT OR IGNORE INTO native_store_layout_history
        (revision,value_json,updated_at) VALUES(?,?,?)`).run(revision,
        current?.value_json || JSON.stringify(defaultLayout()),
        current?.updated_at || null);
      const next = revision + 1;
      const updatedAt = Date.now();
      db.prepare(`INSERT INTO native_store_layout(id,revision,value_json,updated_at)
        VALUES(1,?,?,?) ON CONFLICT(id) DO UPDATE SET revision=excluded.revision,
        value_json=excluded.value_json,updated_at=excluded.updated_at`)
        .run(next, JSON.stringify(layout), updatedAt);
      db.exec("COMMIT");
      return { revision: next, updatedAt, layout };
    } catch (error) { db.exec("ROLLBACK"); throw error; }
  }
  function history() {
    return db.prepare(`SELECT revision,updated_at AS updatedAt
      FROM native_store_layout_history ORDER BY revision DESC LIMIT 20`).all();
  }
  function previous(sourceRevision, availableIds) {
    if (!Number.isInteger(sourceRevision) || sourceRevision < 0)
      throw problem("A previous layout revision is required");
    const row = db.prepare(`SELECT value_json FROM native_store_layout_history
      WHERE revision=?`).get(sourceRevision);
    if (!row) throw problem("Previous layout revision not found", 404);
    return validateLayout(JSON.parse(row.value_json), availableIds);
  }
  return { read, write, history, previous };
}

function productsForEditor(storeSafe) {
  const seen = new Set();
  return storeSafe.categoryPages.flatMap(page => page.products).filter(product => {
    if (seen.has(product.id)) return false;
    seen.add(product.id);
    return true;
  }).map(product => ({
    id: product.id, name: product.name, kind: product.packageKind,
    platforms: product.targetPlatforms || [],
    coverUrl: product.media?.images?.find(image => image.type === "GAMEHUB_COVER_ART")?.url || "",
    heroUrl: product.media?.images?.find(image => image.type === "HERO_BANNER")?.url || "",
    campaignUrl: product.campaignArtwork?.bySize?.["1576x600"] ||
      product.media?.images?.find(image => image.type === "PROMO_PANEL")?.url || "",
    tileUrl: product.campaignArtwork?.bySize?.["370x209"] ||
      product.media?.images?.find(image => image.type === "PROMO_BROWSE")?.url ||
      product.media?.images?.find(image => image.type === "HERO_BANNER")?.url || "",
    description: product.description || ""
  }));
}

function previewLayout(layout, products) {
  const byId = new Map(products.map(product => [product.id, product]));
  function rotateTake(items, offset, limit) {
    if (!items.length) return [];
    const count = Math.min(items.length, limit || items.length);
    const start = offset % items.length;
    return Array.from({ length: count }, (_, index) =>
      items[(start + index) % items.length]);
  }
  function automaticCandidates(section) {
    const excluded = new Set(section.excludedProductIds || []);
    const eligible = products.filter(product => !excluded.has(product.id));
    const base = eligible.filter(product => product.kind === "base");
    const rule = PREVIEW_SHELVES[section.key] || { pool: "base", limit: 12 };
    const pool = section.pool === "auto" ? rule.pool : section.pool;
    const primary = pool === "all" ? eligible :
      pool === "base" ? base :
      pool === "update" || pool === "dlc" ?
        eligible.filter(product => product.kind === pool) :
      pool === "extras" ? eligible.filter(product =>
        product.kind === "update" || product.kind === "dlc") :
      pool === "ps5" || pool === "ps4" ? base.filter(product =>
        product.platforms?.includes(pool.toUpperCase())) : base;
    // Keep filtered shelves empty until the selected kind or platform is
    // available. Only generic artwork may borrow another package as fallback.
    return { items: primary.length || pool !== "base" || section.pool !== "auto" ?
        primary : eligible,
      offset: section.pool === "auto" ? rule.offset || 0 : 0,
      limit: section.limit ?? (section.pool === "auto" ? rule.limit : null) };
  }
  return layout.tabs.filter(tab => tab.visible).map(tab => ({
    id: tab.id, label: tab.label,
    sections: layout.sections.filter(section => section.visible &&
      section.key.startsWith(`${tab.id}/`)).map(section => {
      const selected = section.pinnedProductIds.map(id => byId.get(id)).filter(Boolean);
      const excluded = new Set(section.excludedProductIds || []);
      const automatic = automaticCandidates(section);
      const pool = section.includeNew ? selected.concat(automatic.items.filter(product =>
        !selected.some(pinned => pinned.id === product.id))) :
        selected.length ? selected : automatic.items;
      const items = rotateTake(pool, selected.length ? 0 : automatic.offset,
        automatic.limit);
      const featured = byId.get(section.featuredProductId) || items[0] || null;
      return { key: section.key, title: section.title, featured,
        headline: section.headline, summary: section.summary,
        artworkMode: section.artworkMode,
        pinned: selected, excludedProductIds: [...excluded],
        items,
        pool: section.pool, includeNew: section.includeNew,
        limit: section.limit };
    })
  }));
}

module.exports = { TAB_SLOTS, PREVIEW_SHELVES, defaultLayout, validateLayout,
  createNativeStoreLayout, reconcileSectionProducts, reconcileV1LayoutToCatalog,
  productsForEditor, previewLayout };
