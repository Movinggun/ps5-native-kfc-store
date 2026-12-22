"use strict";

// Version 2 can be published independently for an opt-in renderer. Only
// configurations that fit the stock Store's fixed tab and section slots can
// also be compiled to the version 1 projection.
const { defaultLayout, validateLayout, reconcileSectionProducts, reconcileV1LayoutToCatalog,
  PREVIEW_SHELVES, TAB_SLOTS } = require("./native-store-layout");
const PRODUCT_ID = /^KF0000-KFCB00000_00-[A-F0-9]{16}$/;
const ID = /^[a-z][a-z0-9-]{0,39}$/;
const TYPES = new Set(["hero", "banner", "shelf", "grid"]);
const WIDTHS = new Set(["full", "half", "third"]);
const HEIGHTS = new Set(["compact", "standard", "tall"]);
const ARTWORK = new Set(["auto", "campaign", "hero", "cover"]);
const POOLS = new Set(["auto", "all", "base", "ps5", "ps4", "update", "dlc", "extras"]);

function problem(message, status = 400) {
  return Object.assign(new Error(message), { status });
}

function object(value, keys, label) {
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      Object.keys(value).some(key => !keys.includes(key)) ||
      keys.some(key => !Object.hasOwn(value, key)))
    throw problem(`Invalid ${label}`);
}

function text(value, label, max) {
  if (typeof value !== "string" || value !== value.trim() ||
      !value || value.length > max || /[\u0000-\u001f\u007f-\u009f]/.test(value))
    throw problem(`${label} must be 1-${max} printable characters`);
  return value;
}

function copy(value, label, max) {
  if (typeof value !== "string" || value.length > max ||
      /[\u0000-\u001f\u007f-\u009f]/.test(value))
    throw problem(`Invalid ${label}`);
  return value.trim();
}

function productList(value, name, max, availableIds) {
  if (!Array.isArray(value) || value.length > max ||
      new Set(value).size !== value.length ||
      value.some(id => typeof id !== "string" || !PRODUCT_ID.test(id) ||
        (availableIds && !availableIds.has(id))))
    throw problem(`Invalid ${name}`);
  return value;
}

function validateDraft(input, availableIds) {
  object(input, ["version", "tabs"], "native Store v2 draft");
  if (input.version !== 2 || !Array.isArray(input.tabs) ||
      input.tabs.length < 1 || input.tabs.length > 12)
    throw problem("A v2 draft needs 1-12 tabs");
  const tabIds = new Set();
  let sectionCount = 0;
  const tabs = input.tabs.map(tab => {
    object(tab, ["id", "label", "visible", "sections"], "v2 tab");
    if (typeof tab.id !== "string" || !ID.test(tab.id) ||
        tabIds.has(tab.id) || typeof tab.visible !== "boolean" ||
        !Array.isArray(tab.sections) || tab.sections.length < 1 ||
        tab.sections.length > 20)
      throw problem("Invalid or repeated v2 tab");
    tabIds.add(tab.id);
    const sectionIds = new Set();
    sectionCount += tab.sections.length;
    const sections = tab.sections.map(section => {
      // Older saved v2 drafts did not include a banner headline. Normalize
      // them on read so the editor can publish a newly edited headline.
      const normalizedSection = { ...section, headline: section.headline ?? "" };
      object(normalizedSection, ["id", "type", "title", "headline", "summary", "visible", "layout",
        "featuredProductId", "artworkMode", "pool", "pinnedProductIds",
        "excludedProductIds", "includeNew", "limit"], "v2 section");
      object(section.layout, ["width", "height", "columns"], "v2 placement");
      if (typeof section.id !== "string" || !ID.test(section.id) ||
          sectionIds.has(section.id) || !TYPES.has(section.type) ||
          typeof section.visible !== "boolean" ||
          !WIDTHS.has(section.layout.width) || !HEIGHTS.has(section.layout.height) ||
          !Number.isInteger(section.layout.columns) ||
          section.layout.columns < 2 || section.layout.columns > 6 ||
          !ARTWORK.has(section.artworkMode) || !POOLS.has(section.pool) ||
          typeof section.includeNew !== "boolean" ||
          (section.limit !== null && (!Number.isInteger(section.limit) ||
            section.limit < 1 || section.limit > 100)))
        throw problem("Invalid v2 section settings");
      sectionIds.add(section.id);
      const title = text(section.title, "Section title", 80);
      const headline = copy(normalizedSection.headline, "banner headline", 80);
      const summary = copy(section.summary, "section description", 280);
      const featured = section.featuredProductId;
      if (typeof featured !== "string" ||
          (featured && (!PRODUCT_ID.test(featured) ||
            (availableIds && !availableIds.has(featured)))))
        throw problem(`Unknown featured package in ${tab.id}/${section.id}`);
      const pinned = productList(section.pinnedProductIds,
        `pinned packages in ${tab.id}/${section.id}`, 12, availableIds);
      const excluded = productList(section.excludedProductIds,
        `hidden packages in ${tab.id}/${section.id}`, 50, availableIds);
      if (excluded.some(id => id === featured || pinned.includes(id)) ||
          (availableIds && availableIds.size > 0 &&
            excluded.length >= availableIds.size))
        throw problem(`Conflicting package placement in ${tab.id}/${section.id}`);
      if (tab.visible && section.visible && !section.includeNew && !pinned.length)
        throw problem(`${tab.id}/${section.id} needs a pinned game when automatic games are off`);
      return { ...normalizedSection, title, headline, summary,
        layout: { ...section.layout },
        pinnedProductIds: [...pinned], excludedProductIds: [...excluded] };
    });
    if (tab.visible && !sections.some(section => section.visible))
      throw problem(`${tab.label} needs a visible section`);
    return { id: tab.id, label: text(tab.label, "Tab label", 40),
      visible: tab.visible, sections };
  });
  if (sectionCount > 96) throw problem("A v2 draft can contain at most 96 sections");
  if (!tabs.some(tab => tab.visible)) throw problem("At least one tab must remain visible");
  const layout = { version: 2, tabs };
  if (Buffer.byteLength(JSON.stringify(layout)) > 64 * 1024)
    throw problem("V2 draft exceeds its size limit", 413);
  return layout;
}

// A seeded section keeps its stock recipe even after a rename or reorder.
// Only the preview and the live projection need an explicit pool. Leaving the
// draft on "auto" preserves the v1 round trip and future changes to recipes.
const stockPools = new Map(TAB_SLOTS.flatMap(([tab, , slots]) =>
  slots.map(([slug], index) => [`${tab.toLowerCase()}/section-${index + 1}`,
    PREVIEW_SHELVES[`${tab}/${slug}`]?.pool])));

function resolvedPool(tabId, section) {
  if (section.pool !== "auto") return section.pool;
  return stockPools.get(`${tabId}/${section.id}`) ||
    (section.type === "grid" ? "all" : "base");
}

function reconcileLayoutToCatalog(input, availableIds, { preservePool = false } = {}) {
  const saved = validateDraft(input);
  const missing = new Set();
  const tabs = saved.tabs.map(tab => {
    const sections = tab.sections.map(section => ({
      ...reconcileSectionProducts(section, availableIds, missing),
      pool: preservePool ? section.pool : resolvedPool(tab.id, section)
    }));
    return { ...tab, sections,
      visible: tab.visible && sections.some(section => section.visible) };
  });
  if (!tabs.some(tab => tab.visible)) {
    const browse = seedDraft(defaultLayout()).tabs.find(tab => tab.id === "browse");
    browse.sections = browse.sections.filter(section => section.type === "grid");
    return { layout: { version: 2, tabs: [browse] }, missingProductIds: [...missing] };
  }
  return { layout: validateDraft({ version: 2, tabs }, availableIds),
    missingProductIds: [...missing] };
}

function legacySeedType(key) {
  if (key === "LATEST/LATESTNAVMUSTSEE") return "hero";
  if (key === "BROWSE/BROWSE") return "grid";
  return key.includes("NAV") ? "banner" : "shelf";
}

function seedType(key) {
  // Several stock category rows contain NAV in their names. Using the name
  // alone turns the entire category into a single featured card.
  if (key === "BROWSE/BROWSE") return "grid";
  if (key === "SUBSCRIPTIONS/UBISOFT+" || key === "SUBSCRIPTIONS/GTA+")
    return "banner";
  return PREVIEW_SHELVES[key] ? "shelf" : legacySeedType(key);
}

function seedDraft(v1) {
  // Section IDs bind to physical stock slots, not their current order. This
  // keeps a reordered draft mapped to the same native view on publication.
  const stock = defaultLayout();
  const slotIds = new Map(stock.tabs.flatMap(tab => stock.sections
    .filter(section => section.key.startsWith(`${tab.id}/`))
    .map((section, index) => [section.key, `section-${index + 1}`])));
  const tabs = v1.tabs.map(tab => ({
    id: tab.id.toLowerCase(), label: tab.label, visible: tab.visible,
    sections: v1.sections.filter(section =>
      section.key.startsWith(`${tab.id}/`)).map(section => ({
      id: slotIds.get(section.key),
      type: seedType(section.key),
      title: section.title, headline: section.headline,
      summary: section.summary, visible: section.visible,
      layout: { width: "full", height: "standard", columns: 4 },
      featuredProductId: section.featuredProductId,
      artworkMode: section.artworkMode, pool: section.pool,
      pinnedProductIds: [...section.pinnedProductIds],
      excludedProductIds: [...section.excludedProductIds],
      includeNew: section.includeNew, limit: section.limit
    }))
  }));
  return validateDraft({ version: 2, tabs });
}

function tabFitsStockSlot(tab, slot) {
  const remaining = new Map();
  for (const section of slot.sections)
    remaining.set(section.type, (remaining.get(section.type) || 0) + 1);
  for (const section of tab.sections) {
    const count = remaining.get(section.type) || 0;
    if (!count) return false;
    remaining.set(section.type, count - 1);
  }
  return true;
}

function assignStockTabSlots(draft, stockDraft) {
  const stockTabs = new Map(stockDraft.tabs.map(tab => [tab.id, tab]));
  const assignments = new Map();
  const reserved = new Set();
  for (const tab of draft.tabs) {
    const stock = stockTabs.get(tab.id);
    if (stock) {
      assignments.set(tab.id, stock);
      reserved.add(stock.id);
    }
  }
  const custom = draft.tabs.filter(tab => !stockTabs.has(tab.id));
  const released = stockDraft.tabs.filter(tab => !reserved.has(tab.id));
  if (custom.length > released.length)
    throw problem("The console has five physical tab slots. Remove a stock tab before publishing a new tab.", 409);
  const choices = custom.map(tab => ({ tab,
    slots: released.filter(slot => tabFitsStockSlot(tab, slot)) }));
  if (choices.some(choice => !choice.slots.length))
    throw problem("A new tab needs a released stock tab slot with compatible section types; keep it as a draft.", 409);
  // There are at most five physical slots. Search the small assignment space
  // so a flexible tab cannot steal the only slot suitable for another tab.
  choices.sort((a, b) => a.slots.length - b.slots.length ||
    draft.tabs.indexOf(a.tab) - draft.tabs.indexOf(b.tab));
  const occupied = new Set();
  function place(index) {
    if (index === choices.length) return true;
    const choice = choices[index];
    for (const slot of choice.slots) {
      if (occupied.has(slot.id)) continue;
      occupied.add(slot.id);
      assignments.set(choice.tab.id, slot);
      if (place(index + 1)) return true;
      assignments.delete(choice.tab.id);
      occupied.delete(slot.id);
    }
    return false;
  }
  if (!place(0))
    throw problem("New tabs need distinct released stock slots with compatible section types; keep them as drafts.", 409);
  return assignments;
}

function compileDraftToNativeV1(input, currentV1, availableIds) {
  const draft = validateDraft(input, availableIds);
  const stock = defaultLayout();
  const stockDraft = seedDraft(stock);
  const tabSlots = assignStockTabSlots(draft, stockDraft);
  // Removed tabs and shelves retain their hidden stock slots. Do not copy
  // dead pins from a prior publication back into a newly cleaned draft.
  const current = availableIds ?
    reconcileV1LayoutToCatalog(currentV1, availableIds).layout : currentV1;
  const currentSections = new Map(current.sections.map(section =>
    [section.key, section]));
  const stockSections = new Map(stock.sections.map(section =>
    [section.key, section]));
  const tabs = [];
  const sections = [];
  for (const tab of draft.tabs) {
    const stockTab = tabSlots.get(tab.id);
    const stockId = stockTab.id.toUpperCase();
    const stockSlots = stock.sections.filter(section =>
      section.key.startsWith(`${stockId}/`));
    const physicalSlots = stockTab.sections.map((section, index) =>
      ({ key: stockSlots[index].key, type: section.type }));
    const expected = new Map((tab.id === stockTab.id ? stockTab.sections : [])
      .map((section, index) => [section.id, physicalSlots[index]]));
    // A custom section can occupy a stock view released by removing a section
    // of the same type. Reserve every retained stock ID first so draft order
    // cannot silently move an existing section into another physical view.
    const reserved = new Set(tab.sections.map(section =>
      expected.get(section.id)?.key).filter(Boolean));
    tabs.push({ id: stockId, label: tab.label, visible: tab.visible });
    const used = new Set();
    for (const section of tab.sections) {
      const slot = expected.get(section.id) ||
        physicalSlots.find(candidate =>
          candidate.type === section.type &&
          !reserved.has(candidate.key) && !used.has(candidate.key));
      if (!slot)
        throw problem(`${tab.label}/${section.title} has no unused stock ${section.type} slot; keep it as a draft.`, 409);
      // Previously seeded drafts used a name-based type. Accept that exact
      // prior type only for the original stable ID, never for a new section.
      const legacy = expected.has(section.id) && section.type === legacySeedType(slot.key);
      if (section.type !== slot.type && !legacy)
        throw problem(`${tab.label}/${section.title} changes the stock section type from ${slot.type} to ${section.type}; keep it as a draft.`, 409);
      if (section.layout.width !== "full" ||
          section.layout.height !== "standard" || section.layout.columns !== 4)
        throw problem(`${tab.label}/${section.title} uses custom size or columns; the console supports full width, standard height, and four columns only.`, 409);
      used.add(slot.key);
      const previous = currentSections.get(slot.key) || stockSections.get(slot.key);
      sections.push({ ...previous, title: section.title,
        headline: section.headline, summary: section.summary,
        visible: section.visible,
        featuredProductId: section.featuredProductId,
        artworkMode: section.artworkMode, pool: section.pool,
        pinnedProductIds: section.pinnedProductIds,
        excludedProductIds: section.excludedProductIds,
        includeNew: section.includeNew, limit: section.limit });
    }
    // A removed section has no matching view to remove from the stock scene.
    // Keep its required slot in v1 and hide it instead.
    for (const slot of stockSlots) {
      if (!used.has(slot.key))
        sections.push({ ...(currentSections.get(slot.key) || slot), visible: false });
    }
  }
  // A deleted v2 tab is represented by the required but hidden stock tab and
  // its hidden slots. Its old curation stays recoverable in layout history.
  for (const stockTab of stock.tabs) {
    if ([...tabSlots.values()].some(tab => tab.id === stockTab.id.toLowerCase()))
      continue;
    tabs.push({ ...stockTab, visible: false });
    sections.push(...stock.sections.filter(section =>
      section.key.startsWith(`${stockTab.id}/`)).map(section =>
      ({ ...(currentSections.get(section.key) || section), visible: false })));
  }
  return validateLayout({ version: 1, tabs, sections }, availableIds);
}

function nativeCompatibility(input, currentV1, availableIds) {
  try {
    compileDraftToNativeV1(input, currentV1, availableIds);
    const stockIds = new Set(defaultLayout().tabs.map(tab =>
      tab.id.toLowerCase()));
    const replacement = input.tabs.some(tab => !stockIds.has(tab.id));
    return { supported: true, reason: replacement ?
      "New tabs replace released stock tab slots within the console's five tabs and 35 sections." :
      "Fits the current console's five tabs and 35 section slots." };
  } catch (error) {
    return { supported: false, reason: error.message };
  }
}

function previewDraft(layout, products) {
  const byId = new Map(products.map(product => [product.id, product]));
  return layout.tabs.filter(tab => tab.visible).map(tab => ({
    id: tab.id, label: tab.label,
    sections: tab.sections.filter(section => section.visible).map(section => {
      const excluded = new Set(section.excludedProductIds);
      const eligible = products.filter(product => !excluded.has(product.id));
      const base = eligible.filter(product => product.kind === "base");
      const pool = resolvedPool(tab.id, section);
      const matches = pool === "all" ? eligible : pool === "base" ? base :
        pool === "extras" ? eligible.filter(product => product.kind !== "base") :
        pool === "ps5" || pool === "ps4" ? base.filter(product =>
          (product.platforms || []).includes(pool.toUpperCase())) :
        eligible.filter(product => product.kind === pool);
      const pinned = section.pinnedProductIds.map(id => byId.get(id)).filter(Boolean);
      const items = section.includeNew ? pinned.concat(matches.filter(product =>
        !section.pinnedProductIds.includes(product.id))) : pinned;
      const limit = section.limit ??
        (section.type === "hero" || section.type === "banner" ? 1 : items.length);
      // Preserve the editor's section even when the live view omits the row,
      // so an admin can repair the filter without restoring an older layout.
      const featured = items.length ? byId.get(section.featuredProductId) || items[0] : null;
      return { ...section, featured, items: items.slice(0, limit) };
    })
  }));
}

function createNativeStoreV2Draft(db, initialV1) {
  db.exec(`CREATE TABLE IF NOT EXISTS native_store_layout_v2_draft (
    id INTEGER PRIMARY KEY CHECK(id=1), revision INTEGER NOT NULL,
    value_json TEXT NOT NULL, updated_at INTEGER NOT NULL
  )`);
  function read() {
    const row = db.prepare(`SELECT revision,value_json,updated_at
      FROM native_store_layout_v2_draft WHERE id=1`).get();
    return row ? { revision: row.revision, updatedAt: row.updated_at,
      layout: validateDraft(JSON.parse(row.value_json)) } :
      { revision: 0, updatedAt: null, layout: seedDraft(initialV1()) };
  }
  function write(expectedRevision, input, availableIds) {
    if (!Number.isInteger(expectedRevision) || expectedRevision < 0)
      throw problem("A valid v2 draft revision is required");
    const layout = validateDraft(input, availableIds);
    db.exec("BEGIN IMMEDIATE");
    try {
      const current = db.prepare(`SELECT revision FROM native_store_layout_v2_draft
        WHERE id=1`).get();
      const revision = current?.revision || 0;
      if (expectedRevision !== revision)
        throw problem("V2 draft changed; reload before saving", 409);
      const next = revision + 1;
      const updatedAt = Date.now();
      db.prepare(`INSERT INTO native_store_layout_v2_draft
        (id,revision,value_json,updated_at) VALUES(1,?,?,?)
        ON CONFLICT(id) DO UPDATE SET revision=excluded.revision,
        value_json=excluded.value_json,updated_at=excluded.updated_at`)
        .run(next, JSON.stringify(layout), updatedAt);
      db.exec("COMMIT");
      return { revision: next, updatedAt, layout };
    } catch (error) { db.exec("ROLLBACK"); throw error; }
  }
  return { read, write };
}

// Published v2 layouts are independent of the stock-slot v1 projection.
// A v2-capable helper must opt in explicitly; existing helpers still receive
// only the validated v1 layout. Revision zero follows the current v1 layout
// until the first v2 publication, then becomes a recoverable history entry.
function createNativeStoreV2Active(db, initialV1) {
  db.exec(`CREATE TABLE IF NOT EXISTS native_store_layout_v2_active (
    id INTEGER PRIMARY KEY CHECK(id=1), revision INTEGER NOT NULL,
    value_json TEXT NOT NULL, updated_at INTEGER NOT NULL
  )`);
  db.exec(`CREATE TABLE IF NOT EXISTS native_store_layout_v2_history (
    revision INTEGER PRIMARY KEY, value_json TEXT NOT NULL,
    updated_at INTEGER
  )`);
  function read() {
    const row = db.prepare(`SELECT revision,value_json,updated_at
      FROM native_store_layout_v2_active WHERE id=1`).get();
    return row ? { revision: row.revision, updatedAt: row.updated_at,
      layout: validateDraft(JSON.parse(row.value_json)) } :
      { revision: 0, updatedAt: null, layout: seedDraft(initialV1()) };
  }
  function write(expectedRevision, input, availableIds) {
    if (!Number.isInteger(expectedRevision) || expectedRevision < 0)
      throw problem("A valid v2 active revision is required");
    const layout = validateDraft(input, availableIds);
    db.exec("BEGIN IMMEDIATE");
    try {
      const current = db.prepare(`SELECT revision,value_json,updated_at
        FROM native_store_layout_v2_active WHERE id=1`).get();
      const revision = current?.revision || 0;
      if (expectedRevision !== revision)
        throw problem("Active v2 layout changed; reload before publishing", 409);
      db.prepare(`INSERT OR IGNORE INTO native_store_layout_v2_history
        (revision,value_json,updated_at) VALUES(?,?,?)`).run(revision,
        current?.value_json || JSON.stringify(seedDraft(initialV1())),
        current?.updated_at || null);
      const next = revision + 1;
      const updatedAt = Date.now();
      db.prepare(`INSERT INTO native_store_layout_v2_active
        (id,revision,value_json,updated_at) VALUES(1,?,?,?)
        ON CONFLICT(id) DO UPDATE SET revision=excluded.revision,
        value_json=excluded.value_json,updated_at=excluded.updated_at`)
        .run(next, JSON.stringify(layout), updatedAt);
      db.exec("COMMIT");
      return { revision: next, updatedAt, layout };
    } catch (error) { db.exec("ROLLBACK"); throw error; }
  }
  function history() {
    return db.prepare(`SELECT revision,updated_at AS updatedAt
      FROM native_store_layout_v2_history ORDER BY revision DESC LIMIT 20`).all();
  }
  function previous(sourceRevision, availableIds) {
    if (!Number.isInteger(sourceRevision) || sourceRevision < 0)
      throw problem("A previous v2 layout revision is required");
    const row = db.prepare(`SELECT value_json FROM native_store_layout_v2_history
      WHERE revision=?`).get(sourceRevision);
    if (!row) throw problem("Previous v2 layout revision not found", 404);
    return validateDraft(JSON.parse(row.value_json), availableIds);
  }
  return { read, write, history, previous };
}

module.exports = { validateDraft, reconcileLayoutToCatalog, seedDraft, previewDraft,
  compileDraftToNativeV1, nativeCompatibility, createNativeStoreV2Draft,
  createNativeStoreV2Active };
