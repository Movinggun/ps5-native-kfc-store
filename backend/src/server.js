"use strict";

const http = require("node:http");
const fs = require("node:fs");
const os = require("node:os");
const { isActiveTransfer } = require("./job-state");
const path = require("node:path");
const crypto = require("node:crypto");
const { isDeepStrictEqual } = require("node:util");
const { loadConfig } = require("./config");
const { createState } = require("./state");
const { createCatalog, verifyInside } = require("./catalog");
const { createCatalogScanner } = require("./catalog-scan");
const { createCatalogWatcher } = require("./catalog-watch");
const { createArtworkEnrichment } = require("./artwork-enrichment");
const { resolveOfficialArt } = require("./official-art-resolver");
const { createCampaignArt } = require("./campaign-art");
const { createAutoCampaignArt } = require("./auto-campaign-art");
const { applyScanOverrides } = require("./catalog-overrides");
const { isSafeCatalogChangeDuringTransfers,
  publishableManifestDuringTransfers } = require("./catalog-publish");
const { createAuth } = require("./auth");
const { checkOrigin } = require("./setup");
const { inspectDirectory, inspectSources, sourceCounts, sourceRevision,
  filesystemRoots, listSubdirectories } = require("./source-folders");
const { changeSources } = require("./source-change");
const { createInstalls } = require("./installs");
const { createCompatibilityReport } = require("./compatibility-report");
const { syntheticProductId } = require("./store-ems-projection");
const { storeProjection, guestStoreProjection, nativeV1Snapshot,
  FALLBACK_COVER_PATH, MAX_NATIVE_EXTENDED_BYTES } = require("./store-projection");
const { previewNativeLayout } = require("./native-store-preview");
const { defaultLayout, validateLayout, reconcileV1LayoutToCatalog,
  productsForEditor, previewLayout } = require("./native-store-layout");
const { seedDraft, validateDraft, reconcileLayoutToCatalog, previewDraft,
  compileDraftToNativeV1 } =
  require("./native-store-layout-v2");

function error(message, status = 400) {
  throw Object.assign(new Error(message), { status });
}
function send(res, status, value, extra = {}) {
  const bytes = Buffer.from(JSON.stringify(value));
  res.writeHead(status, { "Content-Type": "application/json; charset=utf-8",
    "Content-Length": bytes.length, "Cache-Control": "no-store", ...extra });
  res.end(bytes);
}
// One built-in image for catalogs still waiting for artwork. Never read
// a file, fetch remote media or incorporate user input into this graphic.
let fallbackCover;
function fallbackCoverPng() {
  return fallbackCover ??= require("sharp")(Buffer.from(
    `<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512">
      <defs><linearGradient id="bg" x2=".8" y2="1">
        <stop stop-color="#243858"/><stop offset="1" stop-color="#101827"/>
      </linearGradient></defs>
      <rect width="512" height="512" fill="url(#bg)"/>
      <g fill="none" stroke="#8499ba" stroke-width="10" stroke-linejoin="round">
        <rect x="155" y="178" width="202" height="156" rx="20"/>
        <path d="M156 303l57-56 46 46 31-30 66 62"/>
        <circle cx="298" cy="225" r="15"/>
      </g>
    </svg>`)).png().toBuffer().catch(error => { fallbackCover = null; throw error; });
}
function artworkValidator(media) {
  const { stat, full } = media;
  const identity = [full, stat.dev, stat.ino, stat.size,
    stat.mtimeMs, stat.ctimeMs].join("\0");
  return `"${crypto.createHash("sha256").update(identity).digest("hex").slice(0, 32)}"`;
}
function artworkNotModified(header, validator) {
  if (typeof header !== "string" || header.length > 8192) return false;
  return header.split(",").some(item => {
    const value = item.trim();
    return value === "*" || value === validator || value === `W/${validator}`;
  });
}
function bearer(req) {
  const match = /^Bearer ([A-Za-z0-9_-]+)$/.exec(req.headers.authorization || "");
  return match?.[1] || "";
}
async function body(req) {
  let size = 0; const chunks = [];
  for await (const chunk of req) {
    size += chunk.length;
    if (size > 1024 * 1024) error("Request body too large", 413);
    chunks.push(chunk);
  }
  if (!size) return {};
  let value;
  try { value = JSON.parse(Buffer.concat(chunks).toString("utf8")); }
  catch { error("Invalid JSON"); }
  if (!value || typeof value !== "object" || Array.isArray(value))
    error("Expected a JSON object");
  return value;
}
function requireEmpty(value) {
  if (Object.keys(value).length) error("This request takes no fields");
}
function publicGames(games) {
  return games.map(game => {
    const clean = { ...game, packages: game.packages.map(publicPackage),
      base: game.base.map(publicPackage), updates: game.updates.map(publicPackage),
      dlc: game.dlc.map(publicPackage) };
    return clean;
  });
}
function publicPackage(pkg) {
  const { file, gameId, ...publicRecord } = pkg;
  return publicRecord;
}

const EDITABLE_GAME_FIELDS = ["title", "description", "genres", "cover", "hero", "hidden"];
function withoutGameEdits(game) {
  return Object.fromEntries(Object.entries(game).filter(([key]) =>
    !EDITABLE_GAME_FIELDS.includes(key)));
}
function catalogOverridesFromEdit(input, discovered, previous) {
  if (!input || input.version !== 1 || !Array.isArray(input.games) ||
      input.games.length !== discovered.games.length)
    error("Automatic catalog edits must keep every discovered game and package");
  const byId = new Map(discovered.games.map(game => [game.id, game]));
  const overrides = Object.create(null);
  // Editing the current inventory must not delete saved changes for games
  // whose source is temporarily offline, removed or grouped elsewhere.
  for (const [id, edits] of Object.entries(previous || {}))
    if (!byId.has(id)) overrides[id] = edits;
  for (const game of input.games) {
    const original = byId.get(game?.id);
    if (!original || !isDeepStrictEqual(withoutGameEdits(game),
        withoutGameEdits(original)))
      error("Automatic catalog package metadata cannot be edited; switch off scanning for manual manifests");
    const edits = {};
    for (const field of EDITABLE_GAME_FIELDS)
      if (Object.hasOwn(game, field) && !isDeepStrictEqual(game[field], original[field]))
        edits[field] = game[field];
    if (Object.keys(edits).length) overrides[game.id] = edits;
    byId.delete(game.id);
  }
  if (byId.size) error("Automatic catalog edit omitted a discovered game");
  return overrides;
}

function createApp(config) {
  const state = createState(config.dataDirectory);
  const catalog = createCatalog(config);
  const scanEnabled = config.scan?.enabled === true;
  function resetGeneratedCatalog(cause) {
    const backup = `${config.catalogFile}.stale-${Date.now()}-${crypto.randomBytes(4).toString("hex")}`;
    fs.renameSync(config.catalogFile, backup);
    console.warn(`Saved scan inventory was incompatible and was preserved at ${backup}: ${cause.message}`);
    catalog.write({ version: 1, games: [] });
  }
  if (scanEnabled && !fs.existsSync(config.catalogFile)) {
    fs.mkdirSync(path.dirname(config.catalogFile), { recursive: true });
    catalog.write({ version: 1, games: [] });
  } else {
    try { catalog.load(); }
    catch (cause) {
      if (!scanEnabled) throw cause;
      resetGeneratedCatalog(cause);
    }
  }
  const auth = createAuth(state, config);
  const installs = createInstalls(state, catalog, config);
  let scanner = scanEnabled ? createCatalogScanner(config, catalog.read().manifest) : null;
  const enrichment = config.artworkEnrichment === true ?
    createArtworkEnrichment({ dir: config.enrichedArtworkDirectory ||
      path.join(config.dataDirectory, "artwork-enrichment"), origin: config.origin,
      resolve: resolveOfficialArt }) : null;
  const campaign = config.campaignArtwork === true ?
    createCampaignArt({ dir: config.campaignArtworkDirectory ||
      path.join(config.dataDirectory, "campaign-art"), origin: config.origin }) : null;
  const autoCampaign = campaign ? createAutoCampaignArt({
    dir: config.campaignArtworkDirectory ||
      path.join(config.dataDirectory, "campaign-art"), origin: config.origin,
    artDir: config.generatedArtworkDirectory ||
      path.join(config.dataDirectory, "artwork"),
    enrichedDir: path.join(config.enrichedArtworkDirectory ||
      path.join(config.dataDirectory, "artwork-enrichment"), "variants"),
    campaignArt: campaign, enrichment: game => enrichment?.selection(game) || {},
    preferOperatorArt: (game, kind) => {
      const original = catalog.read().manifest.games.find(item => item.id === game.id);
      return !!original?.[kind] && original[kind].directory !== "scanned";
    },
    resolveLocalArt: async name => {
      const ref = catalog.read().artwork.get(name);
      if (!ref) return null;
      try { return (await verifyInside(ref, config.artworkDirectories)).full; }
      catch { return null; }
    }
  }) : null;
  campaign?.snapshot().catch(cause =>
    console.warn("Saved campaign artwork could not be loaded:", cause));
  function campaignPriority() {
    const saved = state.read();
    const featured = [], pinned = [];
    if (activeLayoutSource(saved) === "v2") {
      for (const tab of currentV2(saved).tabs) {
        if (!tab.visible) continue;
        for (const section of tab.sections) {
          if (!section.visible) continue;
          if (section.featuredProductId) featured.push(section.featuredProductId);
          pinned.push(...section.pinnedProductIds);
        }
      }
    } else {
      const layout = currentV1(saved);
      for (const tab of layout.tabs) {
        if (!tab.visible) continue;
        for (const section of layout.sections) {
          if (!section.visible || !section.key.startsWith(`${tab.id}/`)) continue;
          if (section.featuredProductId) featured.push(section.featuredProductId);
          pinned.push(...section.pinnedProductIds);
        }
      }
    }
    return [...new Set([...featured, ...pinned])];
  }
  function refreshCampaign() {
    if (autoCampaign) autoCampaign.refresh(catalog.read().games,
      campaignPriority()).catch(cause =>
      console.warn("Campaign artwork refresh failed:", cause));
  }
  function refreshArtwork() {
    const games = catalog.read().games;
    refreshCampaign();
    if (enrichment) enrichment.refresh(games).then(() => {
      refreshCampaign();
    }).catch(cause => console.warn("Artwork refresh failed:", cause));
  }
  function projectedGames(source) {
    const manifest = new Map(source.manifest.games.map(game => [game.id, game]));
    return publicGames(source.games).map(game => {
      const selected = enrichment?.selection(game) || {};
      const original = manifest.get(game.id);
      // An operator-supplied cover or hero always outranks remote art.
      return { ...game,
        coverUrl: original?.cover?.directory !== "scanned" && original?.cover ?
          game.coverUrl : selected.coverUrl || game.coverUrl,
        heroUrl: original?.hero?.directory !== "scanned" && original?.hero ?
          game.heroUrl : selected.heroUrl || game.heroUrl };
    });
  }
  let discoveredManifest = null;
  let refreshInFlight = null;
  let sourceChange = null;
  let lastStockFallbackRevision;
  let catalogWatcher = null;
  const extendedSnapshot = { maxBytes: MAX_NATIVE_EXTENDED_BYTES };
  const internalProjectionHeaders = { "x-kfc-native-layout": "2",
    "x-kfc-native-visual-cap": String(MAX_NATIVE_EXTENDED_BYTES) };
  const nativeSnapshot = (storeSafe, layout) =>
    nativeV1Snapshot(storeSafe, layout, extendedSnapshot);

  function requireConsole(req, permission = "catalog.read") {
    const user = auth.authenticate(bearer(req), permission);
    if (!user) error("Authentication required", 401);
    return user;
  }
  function requireAdmin(req) {
    if (!auth.admin(bearer(req))) error("Admin authentication required", 401);
  }
  function projection(req, paired, source = catalog.read()) {
    const games = projectedGames(source);
    const envelope = paired ? storeProjection(games, config.origin) :
      guestStoreProjection(games, config.origin);
    if (campaign) envelope.storeSafe = campaign.apply(envelope.storeSafe);
    const version = req.headers["x-kfc-native-layout"];
    // A new ELF opts in explicitly. Older clients still receive at most the
    // original 128 KiB snapshot, even when this backend hosts a larger catalog.
    const snapshotOptions = req.headers["x-kfc-native-visual-cap"] ===
      String(MAX_NATIVE_EXTENDED_BYTES) ? extendedSnapshot : undefined;
    const ids = new Set(productsForEditor(envelope.storeSafe).map(product => product.id));
    let revision;
    let layoutSource;
    if (version === "1") {
      const layout = reconcileV1LayoutToCatalog(state.read().layoutV1 || defaultLayout(), ids).layout;
      const safe = nativeV1Snapshot(envelope.storeSafe, layout, snapshotOptions);
      if (!safe) error("Catalog and layout exceed the native Store limit", 413);
      envelope.storeSafe = safe;
      revision = state.read().layoutV1Revision;
    } else if (version === "2") {
      const saved = state.read();
      const baseline = reconcileV1LayoutToCatalog(saved.layoutV1 || defaultLayout(), ids).layout;
      const activeSource = activeLayoutSource(saved);
      let layout = baseline;
      layoutSource = activeSource === "v1" ? "v1-published" : "v2-stock";
      if (activeSource === "v2") {
        try {
          const active = reconcileLayoutToCatalog(saved.layoutV2 || seedDraft(baseline), ids,
            { preservePool: true }).layout;
          layout = compileDraftToNativeV1(active, baseline, ids);
        } catch (cause) {
          layoutSource = "v1-fallback";
          if (lastStockFallbackRevision !== saved.layoutV2Revision) {
            console.warn(`Native Store v2 revision ${saved.layoutV2Revision} cannot fit stock views: ${cause.message}`);
            lastStockFallbackRevision = saved.layoutV2Revision;
          }
        }
      }
      let safe = nativeV1Snapshot(envelope.storeSafe, layout, snapshotOptions);
      if (!safe && layoutSource === "v2-stock") {
        layoutSource = "v1-fallback";
        safe = nativeV1Snapshot(envelope.storeSafe, baseline, snapshotOptions);
        if (lastStockFallbackRevision !== saved.layoutV2Revision) {
          console.warn(`Native Store v2 revision ${saved.layoutV2Revision} exceeds stock visual transport`);
          lastStockFallbackRevision = saved.layoutV2Revision;
        }
      }
      if (!safe) error("Catalog and stock Store layout exceed the native limit", 413);
      envelope.storeSafe = safe;
      revision = layoutSource === "v2-stock" ? saved.layoutV2Revision : saved.layoutV1Revision;
    }
    return { envelope, revision, layoutSource };
  }
  // A catalog that fits the manifest limit may still exceed the console's
  // smaller visual transport. Keep an already loaded inventory at startup;
  // projection requests and new publications still enforce the transport cap.
  if (catalog.read().packages.size) {
    try { projection({ headers: internalProjectionHeaders }, true); }
    catch (cause) {
      if (!scanEnabled) throw cause;
      // The manifest has already passed catalog.load(). A visual transport or
      // layout failure cannot make that saved inventory invalid. Keep it so a
      // later scan or a client/projection fix can recover without losing the
      // operator's previously indexed games.
      console.warn(`Saved scan inventory cannot be projected; retaining it: ${cause.message}`);
    }
  }

  function activeTransfers() {
    return Object.values(state.read().jobs).some(isActiveTransfer);
  }
  function currentV1(snapshot = state.read()) {
    return snapshot.layoutV1 || defaultLayout();
  }
  function currentV2(snapshot = state.read()) {
    return snapshot.layoutV2 || seedDraft(currentV1(snapshot));
  }
  function currentDraft(snapshot = state.read()) {
    return snapshot.layoutV2Draft || currentV2(snapshot);
  }
  function activeLayoutSource(snapshot = state.read()) {
    // Older state files predate the marker: choose their newer publication.
    return snapshot.layoutActiveSource === "v1" ||
      snapshot.layoutActiveSource === "v2" ? snapshot.layoutActiveSource :
      (snapshot.layoutV1UpdatedAt && (!snapshot.layoutV2UpdatedAt ||
        snapshot.layoutV1UpdatedAt > snapshot.layoutV2UpdatedAt) ? "v1" : "v2");
  }
  function publishLayout(kind, expectedRevision, layout) {
    if (!Number.isInteger(expectedRevision) || expectedRevision < 0)
      error("A valid layout revision is required");
    const v2 = kind === "v2";
    const layoutKey = v2 ? "layoutV2" : "layoutV1";
    const revisionKey = v2 ? "layoutV2Revision" : "layoutV1Revision";
    const updatedKey = v2 ? "layoutV2UpdatedAt" : "layoutV1UpdatedAt";
    const historyKey = v2 ? "layoutV2History" : "layoutV1History";
    const published = state.update(data => {
      if (data[revisionKey] !== expectedRevision)
        error("Published layout changed; reload before publishing", 409);
      const previous = v2 ? currentV2(data) : currentV1(data);
      data[historyKey] = [{ revision: data[revisionKey],
        updatedAt: data[updatedKey] || null, layout: previous },
      ...(Array.isArray(data[historyKey]) ? data[historyKey] : [])].slice(0, 20);
      data[layoutKey] = layout;
      data[revisionKey] += 1;
      data[updatedKey] = Date.now();
      data.layoutActiveSource = kind;
      return { revision: data[revisionKey], updatedAt: data[updatedKey], layout };
    });
    refreshCampaign();
    return published;
  }
  function layoutHistory(kind) {
    const snapshot = state.read();
    const v2 = kind === "v2";
    const items = snapshot[v2 ? "layoutV2History" : "layoutV1History"] || [];
    return { currentRevision: snapshot[v2 ? "layoutV2Revision" : "layoutV1Revision"],
      items: items.slice(0, 20).map(({ revision, updatedAt }) =>
        ({ revision, updatedAt })) };
  }
  function previousLayout(kind, sourceRevision) {
    if (!Number.isInteger(sourceRevision) || sourceRevision < 0)
      error("A previous layout revision is required");
    const items = state.read()[kind === "v2" ? "layoutV2History" : "layoutV1History"] || [];
    const previous = items.find(item => item.revision === sourceRevision);
    if (!previous) error("Previous layout revision not found", 404);
    return previous.layout;
  }
  function saveDraft(expectedRevision, layout) {
    if (!Number.isInteger(expectedRevision) || expectedRevision < 0)
      error("A valid draft revision is required");
    return state.update(data => {
      if (data.layoutV2DraftRevision !== expectedRevision)
        error("Draft changed; reload before saving", 409);
      data.layoutV2Draft = layout;
      data.layoutV2DraftRevision += 1;
      data.layoutV2DraftUpdatedAt = Date.now();
      return { revision: data.layoutV2DraftRevision,
        updatedAt: data.layoutV2DraftUpdatedAt, layout };
    });
  }
  async function refreshCatalog(force = false) {
    if (!scanner) error("Automatic package scanning is disabled", 409);
    while (sourceChange) await sourceChange.catch(() => {});
    if (refreshInFlight) return refreshInFlight;
    refreshInFlight = (async () => {
      const result = await scanner.scan({ force });
      catalogWatcher?.observe(result.stats);
      // The scanner carries forward prior records from unavailable folders,
      // unreadable subfolders, and packages still settling. Publish ready
      // additions from healthy folders without dropping those records.
      discoveredManifest = result.manifest;
      const next = applyScanOverrides(discoveredManifest,
        state.read().catalogOverrides || {}, state.read().packageOverrides || {});
      const current = catalog.read();
      if (isDeepStrictEqual(next, current.manifest))
        return { ...result.stats, published: false, revision: state.read().catalogRevision };
      const discovered = catalog.compile(next);
      let publishable = next;
      let proposed = discovered;
      let deferred = false;
      const heldPackageIds = new Set(Object.values(state.read().jobs)
        .filter(job => job.phase === "queued" || job.phase === "downloading")
        .map(job => job.packageId));
      if (activeTransfers()) {
        // A changed established game can be unsafe for a resumable install,
        // but must not block unrelated newly discovered games indefinitely.
        const subset = !heldPackageIds.has(undefined) &&
          publishableManifestDuringTransfers(current, discovered, heldPackageIds);
        if (!subset)
          return { ...result.stats, published: false, deferred: true,
            revision: state.read().catalogRevision };
        publishable = subset.manifest;
        deferred = subset.deferred;
        if (isDeepStrictEqual(publishable, current.manifest))
          return { ...result.stats, published: false, deferred,
            revision: state.read().catalogRevision };
        proposed = catalog.compile(publishable);
        if (!isSafeCatalogChangeDuringTransfers(current, proposed, heldPackageIds))
          return { ...result.stats, published: false, deferred: true,
            revision: state.read().catalogRevision };
      }
      if (proposed.packages.size)
        projection({ headers: internalProjectionHeaders }, true, proposed);
      catalog.write(publishable);
      refreshArtwork();
      const revision = state.update(data => ++data.catalogRevision);
      return { ...result.stats, published: true, deferred, revision };
    })();
    try { return await refreshInFlight; }
    finally { refreshInFlight = null; }
  }

  async function refreshFromWatcher() {
    // A change that arrives after the scanner has visited its folder must
    // trigger another pass, even if another scan is still running.
    if (refreshInFlight) await refreshInFlight.catch(() => {});
    return refreshCatalog();
  }
  async function saveSources({ sources, revision }) {
    if (sourceChange) error("Package folders are already being updated", 409);
    if (typeof revision !== "string") error("A package folder revision is required");
    if (revision !== sourceRevision(config.packageDirectories))
      error("Package folders changed. Reload before saving.", 409);
    sourceChange = (async () => {
      // An old scan must finish before a new scanner can inherit its cache.
      // A failed scan should not prevent replacing an offline folder.
      if (refreshInFlight) await refreshInFlight.catch(() => {});
      return changeSources({ config, state, catalog, scanner, sources,
        onChange: refreshFromWatcher,
        validateProjection: next => projection({ headers: internalProjectionHeaders }, true, next),
        publish(nextScanner, watcher, result) {
          catalogWatcher?.close();
          catalogWatcher = watcher;
          scanner = nextScanner;
          discoveredManifest = result?.manifest || null;
          catalogWatcher?.observe(result.stats);
        } });
    })();
    try {
      const result = await sourceChange;
      refreshArtwork();
      return result;
    } finally { sourceChange = null; }
  }
  catalogWatcher = scanner ? createCatalogWatcher(config, refreshFromWatcher) : null;
  const watchReady = catalogWatcher?.start().catch(cause =>
    console.warn("Catalog watcher startup failed; periodic scans remain active:", cause));
  const initialScan = scanner ? refreshCatalog().catch(cause => {
    console.error("Initial package scan failed:", cause);
    return { error: cause.message };
  }) : Promise.resolve(null);
  initialScan.then(refreshArtwork);
  const scanTimer = scanner ? setInterval(() => {
    catalogWatcher?.resync().catch(cause =>
      console.warn("Catalog watcher resync failed:", cause));
    refreshCatalog().catch(cause => console.error("Package scan failed:", cause));
  }, config.scan.intervalSeconds * 1000) : null;
  scanTimer?.unref?.();

  async function handle(req, res) {
    res.setHeader("X-Content-Type-Options", "nosniff");
    const url = new URL(req.url, "http://localhost");
    const route = url.pathname;
    const method = req.method;
    if (route === "/api/health" && method === "GET")
      return send(res, 200, { ok: true, games: catalog.read().games.length,
        packages: catalog.read().packages.size,
        ...(scanner ? { scan: scanner.status(), watcher: catalogWatcher.status() } : {}) });
    if (route === "/api/admin/login" && method === "POST") {
      if (url.search) error("Admin login takes no query");
      if (!String(req.headers["content-type"] || "").startsWith("application/json"))
        error("Admin login requires JSON");
      const input = await body(req);
      if (Object.keys(input).some(key => key !== "password") ||
          typeof input.password !== "string") error("Enter an admin password");
      return send(res, 200, auth.adminLogin(input.password, req.socket.remoteAddress));
    }
    if (route === "/api/store/console/start" && method === "POST") {
      if (url.search) error("Console start takes no query");
      requireEmpty(await body(req));
      return send(res, 201, auth.start(req.socket.remoteAddress));
    }
    if (route === "/api/store/console/poll" && method === "POST") {
      if (url.search) error("Console poll takes no query");
      const input = await body(req);
      if (Object.keys(input).some(key => key !== "consoleId" && key !== "consoleSecret"))
        error("Console poll accepts only consoleId and consoleSecret");
      const result = auth.poll(input.consoleId, input.consoleSecret);
      if (!result) error("Console identity not found", 404);
      return send(res, 200, result);
    }
    if (route === "/api/store/preview" && method === "GET") {
      if (url.search) error("Store preview takes no query");
      const { envelope, revision, layoutSource } = projection(req, false);
      return send(res, 200, envelope, revision === undefined ? {} :
        { "X-KFC-Layout-Revision": String(revision),
          ...(layoutSource ? { "X-KFC-Layout-Source": layoutSource } : {}),
          Vary: "X-KFC-Native-Layout, X-KFC-Native-Visual-Cap" });
    }
    if (route === "/api/store/projection" && method === "GET") {
      requireConsole(req);
      if (url.search) error("Store projection takes no query");
      const { envelope, revision, layoutSource } = projection(req, true);
      return send(res, 200, envelope, revision === undefined ? {} :
        { "X-KFC-Layout-Revision": String(revision),
          ...(layoutSource ? { "X-KFC-Layout-Source": layoutSource } : {}),
          Vary: "X-KFC-Native-Layout, X-KFC-Native-Visual-Cap" });
    }
    if (route === "/api/auth/me" && method === "GET") {
      const user = requireConsole(req);
      const current = auth.consoleById(user.consoleId);
      return send(res, 200, { user: { id: user.consoleId,
        username: `console_${user.consoleId.replace(/-/g, "")}`,
        permissions: current.permissions, disabled: false } });
    }
    if (route === "/api/catalog" && method === "GET") {
      requireConsole(req);
      const page = Number(url.searchParams.get("page") || 1);
      const pageSize = Number(url.searchParams.get("limit") || 200);
      if (!Number.isSafeInteger(page) || page < 1 || page > 2000 ||
          !Number.isSafeInteger(pageSize) || pageSize < 1 || pageSize > 500)
        error("Invalid catalog page or limit");
      const all = projectedGames(catalog.read());
      const games = all.slice((page - 1) * pageSize, page * pageSize);
      return send(res, 200, { games, items: games, total: all.length, page, pageSize });
    }
    if (route === "/api/store/saved" && method === "GET") {
      requireConsole(req);
      return send(res, 200, { items: [] });
    }
    const installMatch = /^\/api\/packages\/([a-f0-9]{24})\/install-v2$/.exec(route);
    if (installMatch && method === "POST") {
      const owner = requireConsole(req, "package.download");
      requireEmpty(await body(req));
      return send(res, 200, await installs.start(installMatch[1], owner));
    }
    const ticketMatch = /^\/api\/packages\/([a-f0-9]{24})\/tickets\/([A-Za-z0-9_-]+\.[A-Za-z0-9_-]+)\/file\.pkg$/.exec(route);
    if (ticketMatch && (method === "GET" || method === "HEAD"))
      return installs.serve(req, res, ticketMatch[1], ticketMatch[2],
        id => auth.consoleById(id));
    if (route === "/api/installs" && method === "GET") {
      const owner = requireConsole(req, "package.download");
      return send(res, 200, { items: installs.list(owner), online: true });
    }
    const jobMatch = /^\/api\/installs\/([a-f0-9-]{36})$/.exec(route);
    if (jobMatch && method === "GET") {
      const job = installs.job(jobMatch[1], requireConsole(req, "package.download"));
      if (!job) error("Install job not found", 404);
      return send(res, 200, { job });
    }
    const cancelMatch = /^\/api\/installs\/([a-f0-9-]{36})\/cancel$/.exec(route);
    if (cancelMatch && method === "POST") {
      const owner = requireConsole(req, "package.download");
      requireEmpty(await body(req));
      const job = installs.cancel(cancelMatch[1], owner);
      if (!job) error("Install job not found", 404);
      return send(res, 200, { job });
    }
    if (route === FALLBACK_COVER_PATH && (method === "GET" || method === "HEAD")) {
      const bytes = await fallbackCoverPng();
      res.writeHead(200, { "Content-Type": "image/png", "Content-Length": bytes.length,
        "Cache-Control": "public, max-age=31536000, immutable" });
      return res.end(method === "HEAD" ? undefined : bytes);
    }
    const artMatch = /^\/api\/art\/([A-Za-z0-9._-]+)$/.exec(route);
    if (artMatch && method === "GET") {
      const ref = catalog.read().artwork.get(artMatch[1]);
      if (!ref) error("Artwork not found", 404);
      let media;
      try { media = await verifyInside(ref, config.artworkDirectories); }
      catch { error("Artwork not found", 404); }
      const ext = path.extname(ref.file).toLowerCase();
      const revalidate = ref.directory === "scanned" || ref.directory === "metadata";
      const validator = revalidate ? artworkValidator(media) : null;
      if (validator && artworkNotModified(req.headers["if-none-match"], validator)) {
        res.writeHead(304, { "Cache-Control": "public, no-cache",
          "ETag": validator });
        return res.end();
      }
      res.writeHead(200, { "Content-Type": ext === ".png" ? "image/png" :
        ext === ".webp" ? "image/webp" : "image/jpeg",
        "Content-Length": media.stat.size,
        "Cache-Control": revalidate ? "public, no-cache" : "public, max-age=3600",
        ...(validator ? { "ETag": validator } : {}) });
      return fs.createReadStream(media.full).pipe(res);
    }
    const enrichedMatch = /^\/api\/enriched-art\/([a-f0-9]{64}-(?:512x512|1920x1080)\.png)$/.exec(route);
    if (enrichedMatch && method === "GET" && enrichment) {
      const bytes = await enrichment.image(enrichedMatch[1]);
      if (!bytes) error("Artwork not found", 404);
      res.writeHead(200, { "Content-Type": "image/png", "Content-Length": bytes.length,
        "Cache-Control": "public, max-age=31536000, immutable" });
      return res.end(bytes);
    }
    const campaignMatch = /^\/api\/campaign-art\/([A-Za-z0-9._-]+\.png)$/.exec(route);
    if (campaignMatch && method === "GET" && campaign) {
      const bytes = await campaign.image(campaignMatch[1]);
      if (!bytes) error("Artwork not found", 404);
      res.writeHead(200, { "Content-Type": "image/png", "Content-Length": bytes.length,
        "Cache-Control": "public, max-age=31536000, immutable" });
      return res.end(bytes);
    }
    const adminAsset = /^\/admin\/assets\/([A-Za-z0-9._-]+\.(?:js|css))$/.exec(route);
    const adminPage = /^\/admin(?:\/(?:overview|sources|catalog|native-store|downloads|consoles))?\/?$/.test(route);
    if (method === "GET" && (adminPage || adminAsset)) {
      const name = adminAsset ? path.join("assets", adminAsset[1]) : "index.html";
      const file = path.resolve(__dirname, "../web", name);
      let contents;
      try { contents = fs.readFileSync(file); }
      catch { error("Admin page asset not found", 404); }
      const type = name.endsWith(".html") ? "text/html; charset=utf-8" :
        name.endsWith(".js") ? "text/javascript; charset=utf-8" : "text/css; charset=utf-8";
      res.writeHead(200, { "Content-Type": type, "Content-Length": contents.length,
        "Cache-Control": adminAsset ? "public, max-age=31536000, immutable" : "no-store",
        "X-Frame-Options": "DENY",
        "Content-Security-Policy": "default-src 'none'; script-src 'self'; style-src 'self' 'unsafe-inline'; connect-src 'self'; img-src 'self'; base-uri 'none'; form-action 'none'" });
      return res.end(contents);
    }
    if (route.startsWith("/api/admin/")) return adminRoutes(req, res, route, method);
    error("Not found", 404);
  }

  async function adminRoutes(req, res, route, method) {
    requireAdmin(req);
    const adminCancel = /^\/api\/admin\/installs\/([a-f0-9-]{36})\/cancel$/.exec(route);
    if (method === "POST" && adminCancel) {
      requireEmpty(await body(req));
      const job = installs.cancelAsAdmin(adminCancel[1]);
      if (!job) error("Install job not found", 404);
      return send(res, 200, { job });
    }
    if (route === "/api/admin/installs" && method === "GET")
      return send(res, 200, { items: installs.listAll() });
    if (route === "/api/admin/compatibility-report" && method === "POST") {
      const input = await body(req);
      if (Object.keys(input).length !== 1 ||
          !Object.hasOwn(input, "ps5Ip")) error("Enter the PS5 LAN IP address");
      const { archive, availability } = await createCompatibilityReport(input.ps5Ip, {
        version: require("../package.json").version,
        games: catalog.read().games.length,
        packages: catalog.read().packages.size,
        catalogRevision: state.read().catalogRevision,
      });
      res.writeHead(200, {
        "Content-Type": "application/zip",
        "Content-Disposition": "attachment; filename=NativeStore-compatibility-report.zip",
        "Content-Length": archive.length,
        "Cache-Control": "no-store",
        "X-Content-Type-Options": "nosniff",
        "X-Native-Report-Status": availability,
      });
      return res.end(archive);
    }
    if (route === "/api/admin/sources/list-directories" && method === "POST")
      return send(res, 200, await listSubdirectories((await body(req)).path));
    if (route === "/api/admin/sources/check-directory" && method === "POST") {
      const input = await body(req);
      return send(res, 200, await inspectDirectory(input.path,
        { scanPackages: input.scanPackages === true, maxDepth: config.scan?.maxDepth }));
    }
    if (route === "/api/admin/sources" && method === "PUT")
      return send(res, 200, await saveSources(await body(req)));
    if ((route === "/api/admin/setup/status" || route === "/api/admin/sources") && method === "GET") {
      const snapshot = catalog.read();
      const scan = scanner?.status() || null;
      const folders = config.packageDirectories;
      const directories = sourceCounts(await inspectSources(folders), snapshot);
      if (route === "/api/admin/sources")
        return send(res, 200, { sources: directories, revision: sourceRevision(folders),
          roots: filesystemRoots(folders.values()),
          homeDirectory: os.homedir(), platform: process.platform, scanEnabled });
      const origin = await checkOrigin(config.origin);
      return send(res, 200, { publicOrigin: config.origin,
        directories, origin, scan, games: snapshot.games.length,
        packages: snapshot.packages.size,
        ps5Packages: directories.reduce((n, row) => n + row.ps5Packages, 0),
        ps4Packages: directories.reduce((n, row) => n + row.ps4Packages, 0) });
    }
    if (route === "/api/admin/scan" && method === "GET") {
      if (!scanner) error("Automatic package scanning is disabled", 409);
      return send(res, 200, { ...scanner.status(),
        watcher: catalogWatcher.status(),
        catalogRevision: state.read().catalogRevision });
    }
    if (route === "/api/admin/scan" && method === "POST") {
      requireEmpty(await body(req));
      return send(res, 200, await refreshCatalog(true));
    }
    if (route === "/api/admin/catalog" && method === "GET")
      return send(res, 200, { revision: state.read().catalogRevision,
        catalog: catalog.read().manifest,
        artworkRoots: [...config.artworkDirectories.keys()],
        detected: scanner && discoveredManifest ?
          applyScanOverrides(discoveredManifest, {}, state.read().packageOverrides || {}) : null });
    if (route === "/api/admin/catalog" && method === "PUT") {
      const input = await body(req);
      if (sourceChange) error("Wait for package folders to finish updating", 409);
      if (input.revision !== state.read().catalogRevision)
        error("Catalog changed; reload before saving", 409);
      if (activeTransfers())
        error("Wait for active package transfers before replacing the catalog", 409);
      if (scanner && !discoveredManifest)
        error("Wait for the first package scan before editing the catalog", 409);
      const scannedBase = scanner ? applyScanOverrides(discoveredManifest, {},
        state.read().packageOverrides || {}) : null;
      const overrides = scanner ? catalogOverridesFromEdit(input.catalog,
        scannedBase, state.read().catalogOverrides) : null;
      const next = scanner ? applyScanOverrides(discoveredManifest, overrides,
        state.read().packageOverrides || {}) : input.catalog;
      const proposed = catalog.compile(next);
      if (proposed.packages.size)
        projection({ headers: internalProjectionHeaders }, true, proposed);
      catalog.write(next);
      refreshArtwork();
      const revision = state.update(data => {
        if (scanner) data.catalogOverrides = overrides;
        return ++data.catalogRevision;
      });
      return send(res, 200, { revision });
    }
    const packageEdit = /^\/api\/admin\/packages\/([a-f0-9]{24})$/.exec(route);
    if (packageEdit && method === "PATCH") {
      if (!scanner) error("Package corrections require automatic scanning", 409);
      if (!discoveredManifest) error("Wait for the first package scan", 409);
      const input = await body(req);
      if (sourceChange) error("Wait for package folders to finish updating", 409);
      if (activeTransfers())
        error("Wait for active package transfers before editing a package", 409);
      if (!Object.keys(input).length ||
          Object.keys(input).some(key => !["type", "title", "gameId"].includes(key)))
        error("Package edit accepts type, title, and gameId");
      const source = discoveredManifest.games.find(game =>
        game.packages.some(pkg => pkg.id === packageEdit[1]));
      const original = source?.packages.find(pkg => pkg.id === packageEdit[1]);
      if (!original) error("Discovered package not found", 404);
      const allOverrides = structuredClone(state.read().packageOverrides || {});
      const patch = { ...(allOverrides[packageEdit[1]] || {}) };
      for (const field of ["type", "title", "gameId"]) {
        if (!Object.hasOwn(input, field)) continue;
        const value = input[field];
        const originalValue = field === "gameId" ? source.id : original[field];
        if (value === null || value === "" || value === originalValue) delete patch[field];
        else patch[field] = value;
      }
      if (Object.keys(patch).length) allOverrides[packageEdit[1]] = patch;
      else delete allOverrides[packageEdit[1]];
      const next = applyScanOverrides(discoveredManifest,
        state.read().catalogOverrides || {}, allOverrides);
      const proposed = catalog.compile(next);
      if (proposed.packages.size)
        projection({ headers: internalProjectionHeaders }, true, proposed);
      catalog.write(next);
      refreshArtwork();
      const revision = state.update(data => {
        data.packageOverrides = allOverrides;
        data.packageOverrideSources ??= {};
        if (allOverrides[original.id]) {
          const id = original.file.directory;
          data.packageOverrideSources[original.id] = { id, path: config.packageDirectories.get(id) };
        } else delete data.packageOverrideSources[original.id];
        return ++data.catalogRevision;
      });
      return send(res, 200, { revision,
        package: publicPackage(proposed.packages.get(packageEdit[1])) });
    }
    if (route === "/api/admin/consoles" && method === "GET")
      return send(res, 200, { items: auth.listConsoles() });
    if (route === "/api/admin/groups" && method === "GET")
      return send(res, 200, { revision: state.read().groupRevision,
        items: Object.values(state.read().groups) });
    if (route === "/api/admin/groups" && method === "PUT") {
      const input = await body(req);
      if (input.revision !== state.read().groupRevision)
        error("Groups changed; reload before saving", 409);
      if (!Array.isArray(input.items) || input.items.length > 100)
        error("Groups must be an array of at most 100 entries");
      const next = {};
      for (const group of input.items) {
        if (!group || typeof group !== "object" ||
            !/^[a-z][a-z0-9_-]{0,39}$/.test(group.id || "") ||
            typeof group.name !== "string" || !group.name.trim() ||
            group.name.length > 80 || !Array.isArray(group.permissions) ||
            group.permissions.some(p => !["catalog.read", "package.download"].includes(p)) ||
            next[group.id]) error("Invalid or repeated group");
        next[group.id] = { id: group.id, name: group.name.trim(),
          permissions: [...new Set(group.permissions)] };
      }
      const revision = state.update(data => {
        data.groups = next; return ++data.groupRevision;
      });
      return send(res, 200, { revision, items: Object.values(next) });
    }
    const consoleMatch = /^\/api\/admin\/consoles\/([a-f0-9-]{36})$/.exec(route);
    if (consoleMatch && method === "PATCH") {
      const result = auth.updateConsole(consoleMatch[1], await body(req));
      if (!result) error("Console not found", 404);
      return send(res, 200, { console: result });
    }
    const storeSafe = catalog.read().packages.size ?
      projection({ headers: internalProjectionHeaders }, true).envelope.storeSafe : null;
    const packageIds = new Map([...catalog.read().packages.keys()].map(id =>
      [syntheticProductId(id, "package-product"), id]));
    const localArt = url => typeof url === "string" &&
      url.startsWith(`${config.origin}/`) ? url.slice(config.origin.length) : url;
    const products = storeSafe ? productsForEditor(storeSafe).map(product => ({
      ...product, packageId: packageIds.get(product.id) || null,
      coverUrl: localArt(product.coverUrl), heroUrl: localArt(product.heroUrl),
      campaignUrl: localArt(product.campaignUrl), tileUrl: localArt(product.tileUrl)
    })) : [];
    const ids = new Set(products.map(product => product.id));
    const baseline = () => reconcileV1LayoutToCatalog(currentV1(), ids).layout;
    function compatibleDraft(layout) {
      try {
        const compiled = compileDraftToNativeV1(layout, baseline(), ids);
        const snapshot = storeSafe ? nativeSnapshot(storeSafe, compiled) : null;
        const supported = !storeSafe || !!snapshot;
        return { nativeCompatibility: { supported,
          reason: !storeSafe || snapshot ? "Fits the current Store views." :
            "Layout exceeds the native Store limit." },
        nativeSupported: supported, v2TransportSupported: supported,
        bytes: snapshot ? Buffer.byteLength(JSON.stringify(snapshot)) : null };
      } catch (cause) {
        return { nativeCompatibility: { supported: false, reason: cause.message },
          nativeSupported: false, v2TransportSupported: false,
          bytes: null };
      }
    }
    function requireCompatibleDraft(layout) {
      const result = compatibleDraft(layout);
      if (!result.nativeCompatibility.supported)
        error(result.nativeCompatibility.reason,
          result.nativeCompatibility.reason === "Layout exceeds the native Store limit." ?
            413 : 409);
    }
    if (route === "/api/admin/native-store/layout" && method === "GET") {
      const current = reconcileV1LayoutToCatalog(currentV1(), ids);
      // The compatibility layout is not necessarily what ShellUI receives:
      // a published flexible draft may currently own these stock Store slots.
      // Resolve the editor's live canvas through the same projection path as
      // the console, while keeping the V1 layout/revision fields unchanged.
      const live = storeSafe ? projection({ headers: internalProjectionHeaders }, true) : null;
      const activeLayout = live?.envelope.storeSafe.nativeStoreLayout || current.layout;
      return send(res, 200, { revision: state.read().layoutV1Revision,
        layout: current.layout, missingProductIds: current.missingProductIds,
        updatedAt: state.read().layoutV1UpdatedAt || null,
        activeSource: activeLayoutSource(),
        activeLayout,
        activeLayoutSource: live?.layoutSource || "v1-published",
        products, defaults: defaultLayout(),
        tabs: storeSafe ? previewNativeLayout(activeLayout,
          live.envelope.storeSafe, products, config.origin) :
          previewLayout(current.layout, products) });
    }
    if (route === "/api/admin/native-store/layout/history" && method === "GET")
      return send(res, 200, layoutHistory("v1"));
    if (route === "/api/admin/native-store/layout/preview" && method === "POST") {
      const layout = validateLayout((await body(req)).layout, ids);
      const snapshot = storeSafe ? nativeSnapshot(storeSafe, layout) : null;
      if (storeSafe && !snapshot) error("Layout exceeds the native Store limit", 413);
      return send(res, 200, { tabs: storeSafe ? previewNativeLayout(layout, snapshot,
        products, config.origin) : previewLayout(layout, products) });
    }
    if (route === "/api/admin/native-store/layout/rollback" && method === "POST") {
      const input = await body(req);
      const layout = reconcileV1LayoutToCatalog(
        previousLayout("v1", input.sourceRevision), ids).layout;
      if (storeSafe && !nativeSnapshot(storeSafe, layout))
        error("Previous layout exceeds the native Store limit", 413);
      return send(res, 200, publishLayout("v1", input.nativeRevision, layout));
    }
    if (route === "/api/admin/native-store/layout" && method === "PUT") {
      const input = await body(req);
      const layout = validateLayout(input.layout, ids);
      if (storeSafe && !nativeSnapshot(storeSafe, layout))
        error("Layout exceeds the native Store limit", 413);
      return send(res, 200, publishLayout("v1", input.revision, layout));
    }
    if (route === "/api/admin/native-store/layout-v2/active" && method === "GET") {
      const layout = currentV2();
      const live = reconcileLayoutToCatalog(layout, ids);
      return send(res, 200, { revision: state.read().layoutV2Revision,
        updatedAt: state.read().layoutV2UpdatedAt || null,
        layout, products, tabs: previewDraft(live.layout, products),
        missingProductIds: live.missingProductIds,
        ...compatibleDraft(live.layout) });
    }
    if (route === "/api/admin/native-store/layout-v2/active/history" && method === "GET")
      return send(res, 200, layoutHistory("v2"));
    if (route === "/api/admin/native-store/layout-v2/draft" && method === "GET") {
      const layout = currentDraft();
      return send(res, 200, { revision: state.read().layoutV2DraftRevision,
        updatedAt: state.read().layoutV2DraftUpdatedAt || null,
        layout, products, tabs: previewDraft(layout, products),
        missingProductIds: reconcileLayoutToCatalog(layout, ids).missingProductIds,
        ...compatibleDraft(layout) });
    }
    if ((route === "/api/admin/native-store/layout-v2/draft/preview" ||
        route === "/api/admin/native-store/layout-v2/active/preview") &&
        method === "POST") {
      const input = await body(req);
      const layout = validateDraft(input.layout, ids);
      return send(res, 200, { tabs: previewDraft(layout, products),
        ...compatibleDraft(layout),
        missingProductIds: reconcileLayoutToCatalog(layout, ids).missingProductIds });
    }
    if (route === "/api/admin/native-store/layout-v2/draft" && method === "PUT") {
      const input = await body(req);
      const layout = validateDraft(input.layout, ids);
      return send(res, 200, { ...saveDraft(input.revision, layout),
        ...compatibleDraft(layout) });
    }
    if (route === "/api/admin/native-store/layout-v2/draft/publish" && method === "POST") {
      const input = await body(req);
      if (input.draftRevision !== state.read().layoutV2DraftRevision)
        error("Draft changed; reload before publishing", 409);
      const layout = validateDraft(currentDraft(), ids);
      const compiled = compileDraftToNativeV1(layout, baseline(), ids);
      if (storeSafe && !nativeSnapshot(storeSafe, compiled))
        error("Layout exceeds the native Store limit", 413);
      return send(res, 200, { ...publishLayout("v1", input.nativeRevision, compiled),
        nativeSupported: true });
    }
    if (route === "/api/admin/native-store/layout-v2/active/publish" && method === "POST") {
      const input = await body(req);
      if (input.draftRevision !== state.read().layoutV2DraftRevision)
        error("Draft changed; reload before publishing", 409);
      const layout = validateDraft(currentDraft(), ids);
      requireCompatibleDraft(layout);
      const saved = publishLayout("v2", input.activeRevision, layout);
      return send(res, 200, { ...saved, tabs: previewDraft(layout, products) });
    }
    if (route === "/api/admin/native-store/layout-v2/active/rollback" && method === "POST") {
      const input = await body(req);
      const layout = reconcileLayoutToCatalog(
        previousLayout("v2", input.sourceRevision), ids).layout;
      requireCompatibleDraft(layout);
      const saved = publishLayout("v2", input.activeRevision, layout);
      return send(res, 200, { ...saved, tabs: previewDraft(layout, products) });
    }
    if (route === "/api/admin/native-store/layout-v2/active" && method === "PUT") {
      const input = await body(req);
      const layout = validateDraft(input.layout, ids);
      requireCompatibleDraft(layout);
      const saved = publishLayout("v2", input.activeRevision, layout);
      return send(res, 200, { ...saved, tabs: previewDraft(layout, products) });
    }
    error("Not found", 404);
  }

  const server = http.createServer((req, res) => {
    Promise.resolve(handle(req, res)).catch(cause => {
      if (res.headersSent) { res.destroy(); return; }
      const status = Number.isInteger(cause.status) ? cause.status : 500;
      if (status >= 500) console.error("Store request failed:", cause);
      send(res, status, { error: status < 500 || cause.expose === true ?
        cause.message : "Internal server error" });
    });
  });
  server.on("close", () => {
    if (scanTimer) clearInterval(scanTimer);
    catalogWatcher?.close();
  });
  return { server, state, catalog, auth, installs, initialScan, watchReady, refreshCatalog,
    get scanner() { return scanner; }, get catalogWatcher() { return catalogWatcher; } };
}

function startConfigured(config = loadConfig()) {
  const { server, initialScan } = createApp(config);
  server.listen(config.port, config.host, () => {
    console.log(`Native Store server listening on ${config.host}:${config.port}`);
    console.log(`Admin page: ${config.origin}/admin`);
    console.log(`Console server URL: ${config.origin}`);
    console.log("Package scan is running in the background. The admin Overview shows its status.");
  });
  initialScan.catch(cause => console.error("Initial package scan failed:", cause));
  return server;
}

module.exports = { createApp, startConfigured };

if (require.main === module) require("../start").main();
