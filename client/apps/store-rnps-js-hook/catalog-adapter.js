/* Opt-in CatalogServerDataSource shim for NPXS40047 OTA loader shape.
 * It shares the BGS adapter's gated #606 loader capture and answers only
 * installed synthetic KFC categories. Evaluation alone changes nothing.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreCatalogAdapterV1';
  if (!root || root[slot]) return;

  var otaSha256 = '88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb';
  var maxArmMs = 2000;
  // 0 idle, 1 armed, 2 factory captured, 3 ready, 4 missed,
  // 5 expired, 6 unsupported shape, 7 stopped, 8 factory failed.
  var state = 0;
  // 0 none, 1 active-HBC digest, 2 exact OTA loader shape only.
  var gateMode = 0;
  var selectedCategoryId = null;
  var moduleTable = null;
  var originalFactory = null;
  var factoryShim = null;
  var prototype = null;
  var originalGetCategory = null;
  var wrappedGetCategory = null;
  var timer = null;
  var captures = 0;
  var syntheticCalls = 0;
  var delegatedCalls = 0;
  var rejectedCalls = 0;
  var errors = 0;

  function bump(number) { return number < 65535 ? number + 1 : 65535; }
  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function integer(value, low, high) {
    return typeof value === 'number' && isFinite(value) &&
      value === Math.floor(value) && value >= low && value <= high;
  }
  function observePage(offset, limit, page, started, failed) {
    try {
      var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
      if (reporter && typeof reporter.categoryPage === 'function')
        reporter.categoryPage(8, offset, limit,
          page && Array.isArray(page.products) ? page.products.length : 0,
          page && page.totalNumProducts || 0,
          Math.max(0, Date.now() - started), failed);
    } catch (_) {}
  }
  function stopTimer() {
    if (timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
  }
  function restoreFactory() {
    if (moduleTable && factoryShim && moduleTable[1105] === factoryShim) {
      try { moduleTable[1105] = originalFactory; }
      catch (_) { errors = bump(errors); }
    }
  }
  function restoreMethod() {
    if (prototype && wrappedGetCategory &&
        prototype.getCategory === wrappedGetCategory) {
      try { prototype.getCategory = originalGetCategory; }
      catch (_) { errors = bump(errors); }
    }
  }

  function decorate(exports) {
    var constructor = exports && exports.CatalogServerDataSource;
    var candidate = constructor && constructor.prototype;
    var descriptor = candidate &&
      Object.getOwnPropertyDescriptor(candidate, 'getCategory');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') {
      state = 6;
      return;
    }
    var prior = descriptor.value;
    var next = function (categoryId) {
      var fullOverlay = root.KfcFullOverlay;
      var fullCategory = false;
      if (fullOverlay &&
          typeof fullOverlay.isSyntheticCategory === 'function') {
        try { fullCategory = fullOverlay.isSyntheticCategory(categoryId) === true; }
        catch (_) { errors = bump(errors); }
      }
      if (categoryId !== selectedCategoryId && !fullCategory) {
        delegatedCalls = bump(delegatedCalls);
        return Reflect.apply(prior, this, arguments);
      }
      syntheticCalls = bump(syntheticCalls);
      if (state !== 3) {
        rejectedCalls = bump(rejectedCalls);
        return root.Promise.reject(new Error('KFC category unavailable'));
      }
      var adapter = root.__kfcStoreFetchAdapterV1;
      if (!adapter || !adapter.status().installed) {
        rejectedCalls = bump(rejectedCalls);
        return root.Promise.reject(new Error('KFC category unavailable'));
      }
      var fullReady = false;
      if (fullCategory) {
        try {
          var fullStatus = fullOverlay.status();
          fullReady = !!(fullStatus && fullStatus.installed &&
            fullStatus.active &&
            typeof fullOverlay.categoryPage === 'function');
        } catch (_) { errors = bump(errors); }
      }
      if (fullCategory && !fullReady) {
        rejectedCalls = bump(rejectedCalls);
        return root.Promise.reject(new Error('KFC category unavailable'));
      }
      // #12278 defaults the third and fourth arguments to 1000 and zero.
      var maxResults = arguments[1];
      var limit = arguments[2] === undefined ? 1000 : arguments[2];
      var offset = arguments[3] === undefined ? 0 : arguments[3];
      if ((maxResults !== undefined && !integer(maxResults, 1, 1000)) ||
          !integer(limit, 1, 1000) || !integer(offset, 0, 999)) {
        rejectedCalls = bump(rejectedCalls);
        return root.Promise.reject(new Error('Invalid KFC category request'));
      }
      var started = Date.now(), page = null;
      try {
        page = fullCategory ?
          fullOverlay.categoryPage(categoryId, offset, limit) :
          adapter.syntheticCategoryPage(categoryId, offset, limit);
        if (page && page.categoryId === categoryId &&
            page.offset === offset && page.limit === limit &&
            Array.isArray(page.products)) {
          observePage(offset, limit, page, started, false);
          return root.Promise.resolve(page);
        }
      } catch (_) { errors = bump(errors); }
      observePage(offset, limit, page, started, true);
      rejectedCalls = bump(rejectedCalls);
      return root.Promise.reject(new Error('KFC category page unavailable'));
    };
    try {
      candidate.getCategory = next;
      if (candidate.getCategory !== next) throw new Error('readonly');
      prototype = candidate;
      originalGetCategory = prior;
      wrappedGetCategory = next;
      state = 3;
    } catch (_) {
      errors = bump(errors);
      state = 6;
    }
  }

  function armWithMode(options, mode) {
    var adapter = root.__kfcStoreFetchAdapterV1;
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (state !== 0 || !options ||
        (mode === 1 && options.verifiedHbcSha256 !== otaSha256) ||
        (mode !== 1 && mode !== 2) ||
        typeof options.categoryId !== 'string' ||
        !adapter || typeof adapter.isSyntheticCategory !== 'function' ||
        typeof adapter.syntheticCategoryPage !== 'function' ||
        !adapter.status().installed ||
        !adapter.isSyntheticCategory(options.categoryId) ||
        !bgs || typeof bgs.arm !== 'function' ||
        !root.Reflect || typeof root.Reflect.apply !== 'function' ||
        !root.Promise || typeof root.Promise.resolve !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    gateMode = mode;
    selectedCategoryId = options.categoryId;
    state = 1;
    try {
      timer = root.setTimeout(function () {
        if (state === 1 || state === 2) state = 5;
        restoreFactory();
        timer = null;
      }, maxArmMs);
      return true;
    } catch (_) {
      errors = bump(errors);
      selectedCategoryId = null;
      state = 6;
      return false;
    }
  }

  function arm(options) { return armWithMode(options, 1); }
  function armVisualOnly(options) { return armWithMode(options, 2); }

  // Called only by bgs-adapter.js after its strict #606 capture.
  function captureLoader(req, mode) {
    if (state !== 1 || gateMode !== mode || !req ||
        typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[1105] !== 'function' ||
        typeof req.m[1107] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606 ||
        own(req.c, 1105) || own(req.c, 1107)) return false;
    captures = bump(captures);
    moduleTable = req.m;
    originalFactory = moduleTable[1105];
    factoryShim = function (module, exports, innerRequire) {
      restoreFactory();
      stopTimer();
      var result;
      try {
        result = Reflect.apply(originalFactory, this,
                               [module, exports, innerRequire]);
      } catch (error) {
        state = 8;
        throw error;
      }
      if (state === 2) decorate(module && module.exports);
      return result;
    };
    try {
      moduleTable[1105] = factoryShim;
      state = moduleTable[1105] === factoryShim ? 2 : 6;
      return state === 2;
    } catch (_) {
      errors = bump(errors);
      state = 6;
      return false;
    }
  }

  function captureVerifiedLoader(req, verifiedDigest) {
    return verifiedDigest === otaSha256 && captureLoader(req, 1);
  }
  function captureVisualLoader(req) { return captureLoader(req, 2); }

  function finishBundle() {
    if (state === 1) state = 4;
    if (state === 4) {
      restoreFactory();
      stopTimer();
    }
  }
  function uninstall() {
    restoreFactory();
    restoreMethod();
    stopTimer();
    state = 7;
  }
  function status() {
    return {state: state, gateMode: gateMode, captures: captures,
      syntheticCalls: syntheticCalls, delegatedCalls: delegatedCalls,
      rejectedCalls: rejectedCalls, errors: errors};
  }

  root[slot] = {arm: arm, armVisualOnly: armVisualOnly,
                captureVerifiedLoader: captureVerifiedLoader,
                captureVisualLoader: captureVisualLoader,
                finishBundle: finishBundle, uninstall: uninstall,
                status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
