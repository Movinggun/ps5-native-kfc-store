/* Numeric-only status for the opt-in runtime-family visual trial. */
(function (root) {
  'use strict';
  if (!root || root.__kfcStoreRuntimeFamilyStatusV1) return;
  var timers = [];
  var actionTimer = null;
  var routeTimer = null;
  var pageTimer = null;
  var scanTimer = null;
  var scanReports = 0, lastScanSnapshot = null;
  var pageReports = 0;
  var imageReports = 0, lastImageSnapshot = null;
  var lastImageShapeSnapshot = null;
  // Only numeric page geometry crosses the console bridge. In particular,
  // category IDs, product IDs, search terms and artwork URLs stay in JS.
  var page = {sourceMask: 0, requests: 0, landings: 0,
    nonzeroOffsets: 0, offset: 0, limit: 0, products: 0,
    total: 0, maxMs: 0, failures: 0};
  var samples = 0;
  // Numeric-only route timings. No route names, links, or absolute clock values
  // cross the console bridge. This observer never changes a navigation result.
  var route = {backCount: 0, backKind: 0, backCallbackMs: 0,
    backFirstViewMs: 0, backFirstSceneMs: 0, maxViewMs: 0,
    maxSceneMs: 0, samples: 0};
  var backStartedAt = 0;
  // The Store entry can replace console.log after this prelude. Retain the
  // original bridge so delayed discovery and the post-entry sample arrive.
  var logOwner = root.console;
  var originalLog = logOwner && logOwner.log;
  function status(api) {
    try { return api && typeof api.status === 'function' ? api.status() : null; }
    catch (_) { return null; }
  }
  function number(value) {
    return Number.isInteger(value) && value >= 0 && value <= 99999 ? value : 0;
  }
  function nativeNumber(value) {
    return Number.isInteger(value) && value >= 0 && value <= 65535 ? value : 0;
  }
  function elapsed(startedAt) {
    var difference = Date.now() - startedAt;
    return Number.isFinite(difference) && difference >= 0 ?
      Math.min(60000, Math.max(1, Math.floor(difference))) : 0;
  }
  function emitRoute() {
    if (typeof originalLog !== 'function') return false;
    var values = [route.backCount, route.backKind,
      route.backCallbackMs, route.backFirstViewMs,
      route.backFirstSceneMs, route.maxViewMs,
      route.maxSceneMs, route.samples];
    for (var i = 0; i < values.length; ++i)
      values[i] = nativeNumber(values[i]);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcrtl1|' + values.join('|')]);
      return true;
    } catch (_) { return false; }
  }
  function queueRoute() {
    if (routeTimer !== null || route.samples >= 32 ||
        typeof root.setTimeout !== 'function') return;
    try {
      routeTimer = root.setTimeout(function () {
        routeTimer = null;
        route.samples = Math.min(65535, route.samples + 1);
        emitRoute();
      }, 200);
    } catch (_) { routeTimer = null; }
  }
  function emitPage() {
    if (typeof originalLog !== 'function') return false;
    var values = [page.sourceMask, page.requests, page.landings,
      page.nonzeroOffsets, page.offset, page.limit, page.products,
      page.total, page.maxMs, page.failures, pageReports];
    try {
      Reflect.apply(originalLog, logOwner, ['kfcpg1|' + values.join('|')]);
      return true;
    } catch (_) { return false; }
  }
  function emitImage(companion) {
    if (typeof originalLog !== 'function' || imageReports >= 8) return false;
    var roles = companion.roles || {};
    var values = [companion.imageCachedBoth,
      companion.imageNetworkOnly, companion.imageBoxOnly,
      roles.image === true ? 1 : 0, companion.artCount];
    for (var i = 0; i < values.length; ++i)
      values[i] = nativeNumber(values[i]);
    var snapshot = values.join('|');
    if (snapshot === lastImageSnapshot) return false;
    var shapeSnapshot = values.slice(0, 4).join('|');
    // Artwork can arrive in several batches. Keep the final bounded report
    // available for a late change to the cached image shape or attached role.
    if (imageReports >= 7 && shapeSnapshot === lastImageShapeSnapshot)
      return false;
    values.push(imageReports + 1);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcimg1|' + values.join('|')]);
      lastImageSnapshot = snapshot;
      lastImageShapeSnapshot = shapeSnapshot;
      ++imageReports;
      return true;
    } catch (_) { return false; }
  }
  function emitScan(companion) {
    if (typeof originalLog !== 'function' || scanReports >= 32) return false;
    var values = [nativeNumber(companion.scans),
      nativeNumber(companion.refreshMaxMs)];
    var snapshot = values.join('|');
    if (snapshot === lastScanSnapshot) return false;
    values.push(scanReports + 1);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcsn1|' + values.join('|')]);
      lastScanSnapshot = snapshot;
      ++scanReports;
      return true;
    } catch (_) { return false; }
  }
  function scan() {
    if (scanTimer !== null || scanReports >= 32 ||
        typeof root.setTimeout !== 'function') return;
    try {
      scanTimer = root.setTimeout(function () {
        scanTimer = null;
        emitScan(status(root.KfcLegacyCompanions) || {});
      }, 500);
    } catch (_) { scanTimer = null; }
  }
  function queuePage() {
    if (pageTimer !== null || pageReports >= 32 ||
        typeof root.setTimeout !== 'function') return;
    try {
      pageTimer = root.setTimeout(function () {
        pageTimer = null;
        pageReports++;
        emitPage();
      }, 500);
    } catch (_) { pageTimer = null; }
  }
  function categoryPage(source, offset, limit, products, total, ms, failed) {
    if (source !== 1 && source !== 2 && source !== 4 &&
        source !== 8 && source !== 16)
      return;
    page.sourceMask |= source;
    if (source === 16) page.landings = Math.min(65535, page.landings + 1);
    else {
      page.requests = Math.min(65535, page.requests + 1);
      if (Number.isInteger(offset) && offset > 0)
        page.nonzeroOffsets = Math.min(65535, page.nonzeroOffsets + 1);
    }
    page.offset = nativeNumber(offset);
    page.limit = nativeNumber(limit);
    page.products = nativeNumber(products);
    page.total = nativeNumber(total);
    page.maxMs = Math.max(page.maxMs, Math.min(60000, nativeNumber(ms)));
    if (failed) page.failures = Math.min(65535, page.failures + 1);
    queuePage();
  }
  function routeBackBegin() {
    backStartedAt = Date.now();
    route.backCount = Math.min(65535, route.backCount + 1);
    route.backKind = 0;
    route.backCallbackMs = 0;
    route.backFirstViewMs = 0;
    route.backFirstSceneMs = 0;
    return backStartedAt;
  }
  function routeBackDone(kind, startedAt) {
    if (startedAt !== backStartedAt || (kind !== 1 && kind !== 2)) return;
    route.backKind = kind; // 1 legacy exit cleanup; 2 direct goBack callback.
    route.backCallbackMs = elapsed(startedAt);
    queueRoute();
  }
  function routeViewReady(startedAt) {
    var duration = elapsed(startedAt);
    if (!duration) return;
    var backAge = backStartedAt ? elapsed(backStartedAt) : 0;
    if (backAge > 15000) backStartedAt = 0;
    var returning = !!backStartedAt;
    var changed = duration > route.maxViewMs;
    if (changed) route.maxViewMs = duration;
    if (returning && startedAt >= backStartedAt &&
        !route.backFirstViewMs) {
      route.backFirstViewMs = backAge;
      changed = true;
    }
    if (route.backFirstViewMs && route.backFirstSceneMs)
      backStartedAt = 0;
    if (changed && (returning || duration >= 250)) queueRoute();
  }
  function routeSceneReady(startedAt) {
    var duration = elapsed(startedAt);
    if (!duration) return;
    var backAge = backStartedAt ? elapsed(backStartedAt) : 0;
    if (backAge > 15000) backStartedAt = 0;
    var returning = !!backStartedAt;
    var changed = duration > route.maxSceneMs;
    if (changed) route.maxSceneMs = duration;
    if (returning && startedAt >= backStartedAt &&
        !route.backFirstSceneMs) {
      route.backFirstSceneMs = backAge;
      changed = true;
    }
    if (route.backFirstViewMs && route.backFirstSceneMs)
      backStartedAt = 0;
    if (changed && (returning || duration >= 250)) queueRoute();
  }
  function emitNativeHandoff() {
    if (typeof originalLog !== 'function') return false;
    var native = status(root.KfcNativeDeliveryCaptured) || {};
    var optional = root.__kfcTen20NativeActionStatusV1 || {};
    var values = [native.actionAttempt, native.actionStage,
      native.actionReason, native.actionReady,
      native.optionalAttachAttempts, native.optionalAttachReady,
      native.cacheNotifyAttempts, native.cacheNotifyReady,
      optional.install === true ? 1 : 0];
    for (var i = 0; i < values.length; ++i)
      values[i] = nativeNumber(values[i]);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcnh1|' + values.join('|')]);
      return true;
    } catch (_) { return false; }
  }
  function roleMask(roles) {
    var keys = ['catalog', 'product', 'actions', 'image',
      'search', 'cart', 'navigation', 'routes'];
    var mask = 0;
    if (roles && typeof roles === 'object')
      for (var i = 0; i < keys.length; ++i)
        if (roles[keys[i]] === true) mask |= 1 << i;
    return mask;
  }
  function emitInstall() {
    if (typeof originalLog !== 'function') return false;
    var install = status(root.KfcLegacyRuntimeInstall) || {};
    var states = ['unavailable', 'ready', 'dispatching', 'accepted',
      'transferring', 'finalizing', 'completed', 'failed', 'uncertain'];
    var state = states.indexOf(install.nativeState);
    var values = [install.navigationMask, install.armPolls,
      install.armAccepted, install.armRejected, install.polls,
      install.accepted, install.rejected, install.pollErrors,
      install.pollTimeouts, state < 0 ? 0 : state + 1,
      install.nativeFresh ? 1 : 0, install.mountedDetail ? 1 : 0,
      install.refreshes, install.remounts, install.emitted];
    for (var i = 0; i < values.length; ++i) values[i] = number(values[i]);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcinst1|' + values.join('|')]);
      return true;
    } catch (_) { return false; }
  }
  function emitActions() {
    if (typeof originalLog !== 'function') return false;
    var companion = status(root.KfcLegacyCompanions) || {};
    var utility = companion.utility || {};
    var search = status(root.KfcLegacyRuntimeSearch) || {};
    var values = [utility.searchHandlerCalls,
      utility.searchBridgeCalls, utility.searchBridgeAccepted,
      utility.searchBridgeRejected, utility.searchUtilityAttempts,
      utility.searchUtilityOpened, utility.searchDelegated,
      utility.cartHandlerCalls, utility.cartUtilityAttempts,
      utility.cartUtilityOpened, utility.cartDelegated,
      utility.navigationAttempts, utility.navigationReturned,
      utility.navigationRejected, search.ready ? 1 : 0,
      search.presses, search.rejected, search.errors,
      search.submissions, companion.lateAmbiguousMask,
      companion.lazyFactories, companion.lazyFactoryCalls,
      companion.searchBackHandled, companion.searchBackRefused];
    for (var i = 0; i < values.length; ++i) values[i] = number(values[i]);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcact1|' + values.join('|')]);
      return true;
    } catch (_) { return false; }
  }
  function action() {
    if (actionTimer !== null || typeof root.setTimeout !== 'function') return;
    try {
      actionTimer = root.setTimeout(function () {
        actionTimer = null;
        emitActions();
        emitInstall();
      }, 0);
    } catch (_) { actionTimer = null; }
  }
  function emit() {
    if (typeof originalLog !== 'function') return false;
    var family = status(root.KfcStoreFamilyBootstrap) || {};
    var bgs = status(root.KfcDynamicBgsExperience) || {};
    var cold = status(root.KfcColdBgsSeed) || {};
    var native = status(root.KfcNativeDeliveryCaptured) || {};
    var companion = status(root.KfcLegacyCompanions) || {};
    var graph = companion.graph || {};
    var adapter = status(root.__kfcStoreFetchAdapterV1) || {};
    var full = status(root.KfcFullOverlay) || {};
    var install = status(root.KfcLegacyRuntimeInstall) || {};
    var values = [
      family.state, family.reason, family.family, family.entryId,
      family.moduleCount, family.calls, family.handoffs,
      bgs.state, bgs.bgsCalls, bgs.coldSeeds,
      bgs.firstViewHandoffs, bgs.firstViewDeclines,
      bgs.errors, cold.stage, cold.attempts, cold.seeds,
      cold.declines, cold.pendingFirstView ? 1 : 0,
      native.state, native.deliveryArmed ? 1 : 0,
      companion.state, companion.reason, roleMask(companion.roles),
      bgs.reason, bgs.seedGateReason, cold.reason, cold.errors,
      adapter.installed ? 1 : 0, adapter.ownsFetch ? 1 : 0,
      full.installed ? 1 : 0, full.active ? 1 : 0,
      graph.bgsNavCalls, graph.bgsNavItems, graph.bgsNavErrors,
      graph.bgsViewCalls, graph.bgsViewChildren, graph.bgsViewErrors,
      graph.managerFound, graph.managerNavCalls, graph.managerNavRoots,
      graph.managerNavErrors, graph.managerSceneCalls,
      graph.managerSceneChildren, graph.managerSceneErrors,
      graph.categoryCalls, graph.categoryProducts, graph.categoryErrors,
      full.mode === 'draft_v2' ? 2 : full.mode === 'draft' ? 1 : 0,
      install.navigationMask, install.armPolls
    ];
    for (var i = 0; i < values.length; ++i) values[i] = number(values[i]);
    try {
      Reflect.apply(originalLog, logOwner, ['kfcfam2|' + values.join('|')]);
      emitImage(companion);
      emitScan(companion);
      emitActions();
      emitInstall();
      emitNativeHandoff();
      emitRoute();
      ++samples;
      return true;
    }
    catch (_) { return false; }
  }
  function stop() {
    if (typeof root.clearTimeout === 'function')
      for (var i = 0; i < timers.length; ++i)
        try { root.clearTimeout(timers[i]); } catch (_) {}
    timers = [];
    if (actionTimer !== null) {
      try { root.clearTimeout(actionTimer); } catch (_) {}
      actionTimer = null;
    }
    if (routeTimer !== null) {
      try { root.clearTimeout(routeTimer); } catch (_) {}
      routeTimer = null;
    }
    if (pageTimer !== null) {
      try { root.clearTimeout(pageTimer); } catch (_) {}
      pageTimer = null;
    }
    if (scanTimer !== null) {
      try { root.clearTimeout(scanTimer); } catch (_) {}
      scanTimer = null;
    }
  }
  if (typeof root.setTimeout !== 'function') throw new Error('status-timer');
  Object.defineProperty(root, '__kfcStoreRuntimeFamilyStatusV1', {
    value: Object.freeze({emit: emit, action: action, scan: scan, stop: stop,
      nativeHandoff: emitNativeHandoff, routeBackBegin: routeBackBegin,
      routeBackDone: routeBackDone, routeViewReady: routeViewReady,
      routeSceneReady: routeSceneReady, categoryPage: categoryPage,
      status: function () { return {samples: samples}; }}),
    configurable: true, writable: false
  });
  var delays = [100, 1500, 4000, 12000, 24000, 45000];
  for (var j = 0; j < delays.length; ++j)
    timers.push(root.setTimeout(emit, delays[j]));
})(typeof globalThis === 'object' ? globalThis : this);
