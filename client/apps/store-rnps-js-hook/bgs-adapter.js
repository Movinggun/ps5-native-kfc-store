/* Opt-in BGS experience shim for the NPXS40047 OTA loader shape.
 * arm() requires a verified active HBC digest; armVisualOnly() is an
 * explicitly weaker visual gate when IJSBundle hides its byte buffer.
 * The host must confirm the Elysion executor. Evaluation changes nothing.
 * The shim changes one Store experience in memory, after the native BGS
 * read succeeds. It neither edits BGS storage nor starts an install.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreBgsAdapterV1';
  if (!root || root[slot]) return;

  var otaSha256 = '88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb';
  var maxArmMs = 2000;
  // 0 idle, 1 armed, 2 factory captured, 3 ready, 4 entry missed,
  // 5 expired, 6 unsupported shape, 7 stopped, 8 factory failed.
  var state = 0;
  // 0 none, 1 active-HBC digest, 2 exact OTA loader shape only.
  var gateMode = 0;
  var originalCall = null;
  var guardedCall = null;
  var timer = null;
  var moduleTable = null;
  var capturedRequire = null;
  var originalFactory = null;
  var factoryShim = null;
  var prototype = null;
  var originalLoad = null;
  var wrappedLoad = null;
  var captures = 0;
  var bgsCalls = 0;
  var cacheSeen = 0;
  var overlayApplied = 0;
  var fullOverlayApplied = 0;
  var fullOverlayConfirmed = 0;
  var detailViewsConfirmed = 0;
  var overlayMissed = 0;
  var errors = 0;
  var bundleReturned = 0;
  var systemEntry = 0;
  var systemTable = 0;
  var liveSource = null;
  var installReplayAttempts = 0;
  var installReplayReady = 0;
  var missingCacheAttempts = 0;
  var missingCacheApplied = 0;
  var cacheDiagnostic = null;

  function bump(number) { return number < 65535 ? number + 1 : 65535; }
  function diagnostic(stage, error) {
    try {
      var d = root.__kfcStoreDiagnosticsV1;
      if (d && typeof d.report === 'function') d.report(stage, error);
    } catch (_) {}
  }
  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function incompleteLayoutPlaceholder(cache) {
    if (!cache || typeof cache !== 'object' || Array.isArray(cache)) return false;
    var proto = Object.getPrototypeOf(cache);
    if (proto !== Object.prototype && proto !== null) return false;
    var keys = Object.getOwnPropertyNames(cache);
    if (keys.length !== 2 || !own(cache, 'id') || !own(cache, 'views')) return false;
    if (typeof Object.getOwnPropertySymbols === 'function' && Object.getOwnPropertySymbols(cache).length) return false;
    var id = Object.getOwnPropertyDescriptor(cache, 'id');
    var views = Object.getOwnPropertyDescriptor(cache, 'views');
    return own(id, 'value') && typeof id.value === 'string' &&
      own(views, 'value') && Array.isArray(views.value) && views.value.length === 0;
  }
  function reportCacheShape(cache) {
    // Inspect descriptors only: do not invoke getters or log stored values.
    if (!root.__kfcStoreDiagnosticsV1 || !cache || typeof cache !== 'object') return;
    try {
      Object.getOwnPropertyNames(cache).slice(0, 4).forEach(function (key, index) {
        var descriptor = Object.getOwnPropertyDescriptor(cache, key);
        var name = /^[A-Za-z_$][A-Za-z0-9_$]{0,47}$/.test(key) ? key : '<nonidentifier>';
        var shape = 'accessor';
        if (descriptor && own(descriptor, 'value')) {
          var value = descriptor.value;
          shape = value === null ? 'null' : typeof value;
          if (Array.isArray(value)) shape = 'array,length=' + value.length;
          else if (value && typeof value === 'object') shape = 'object,keys=' + Object.keys(value).length;
        }
        diagnostic('bgs-local-cache-property-' + index,
          {name: 'CacheShape', message: name + ':' + shape + ',writable=' + !!(descriptor && descriptor.writable)});
      });
    } catch (_) { diagnostic('bgs-local-cache-shape-unavailable'); }
  }
  function stopTimer() {
    if (timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
  }
  function restoreCall() {
    if (guardedCall && Function.prototype.call === guardedCall) {
      Function.prototype.call = originalCall;
    }
  }
  function restoreFactory() {
    if (moduleTable && factoryShim && moduleTable[1107] === factoryShim) {
      try { moduleTable[1107] = originalFactory; }
      catch (_) { errors = bump(errors); }
    }
  }
  function restoreLoad() {
    if (prototype && wrappedLoad && prototype.loadBgsExperience === wrappedLoad) {
      try { prototype.loadBgsExperience = originalLoad; }
      catch (_) { errors = bump(errors); }
    }
  }

  function decorate(exports) {
    var constructor = exports && exports.default;
    var candidate = constructor && constructor.prototype;
    var descriptor = candidate &&
      Object.getOwnPropertyDescriptor(candidate, 'loadBgsExperience');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') {
      state = 6;
      diagnostic('bgs-unsupported-export');
      return;
    }
    var prior = descriptor.value;
    var next = function () {
      try {
        if (root.__kfcStoreDiagnosticsV1) {
          var experience = arguments[0];
          var label = typeof experience;
          if (typeof experience === 'string' && /^[A-Za-z][A-Za-z0-9_]{0,63}$/.test(experience))
            label += ':' + experience;
          diagnostic('bgs-call:' + label);
        }
      } catch (_) {}
      if (arguments[0] !== 'storeExperience') {
        return Reflect.apply(prior, this, arguments);
      }
      bgsCalls = bump(bgsCalls);
      var source = this;
      diagnostic('bgs-load-start');
      var output;
      try { output = Reflect.apply(prior, source, arguments); }
      catch (error) { diagnostic('bgs-load-threw', error); throw error; }
      if (!output || typeof output.then !== 'function') return output;
      function applyLoaded(value) {
        if (state !== 3) return value;
        var cache = source && source._cache;
        if (!cache || typeof cache !== 'object' ||
            typeof cache.id !== 'string' ||
            !cache.navTree || !Array.isArray(cache.views)) {
          overlayMissed = bump(overlayMissed);
          diagnostic('bgs-cache-shape-mismatch');
          return value;
        }
        cacheSeen = bump(cacheSeen);
        var fetchAdapter = root.__kfcStoreFetchAdapterV1;
        try {
          if (!fetchAdapter || !fetchAdapter.status().installed) return value;
          var fullOverlay = root.KfcFullOverlay;
          var updated = null;
          var usedFull = false;
          if (fullOverlay &&
              typeof fullOverlay.overlayExperience === 'function') {
            try {
              updated = fullOverlay.overlayExperience(cache);
              usedFull = !!updated;
            } catch (error) { errors = bump(errors); diagnostic('full-overlay-threw', error); }
          }
          if (!updated) updated = fetchAdapter.overlayExperience(cache);
          var navMatches = usedFull ? !!(fullOverlay &&
            typeof fullOverlay.confirmNavigationInExperience === 'function' &&
            fullOverlay.confirmNavigationInExperience(updated)) :
            !!(updated && updated.navTree === cache.navTree);
          if (updated && updated !== cache && updated.id === cache.id &&
              navMatches && Array.isArray(updated.views)) {
            source._cache = updated;
            if (source._cache === updated) {
              if (!usedFull) {
                overlayApplied = bump(overlayApplied);
                return value;
              }
              fullOverlayApplied = bump(fullOverlayApplied);
              try {
                if (fullOverlay &&
                    typeof fullOverlay.confirmViewsInExperience === 'function' &&
                    fullOverlay.confirmViewsInExperience(updated)) {
                  fullOverlayConfirmed = bump(fullOverlayConfirmed);
                  if (fetchAdapter.confirmDetailViewsInExperience(updated)) {
                    detailViewsConfirmed = bump(detailViewsConfirmed);
                    overlayApplied = bump(overlayApplied);
                    liveSource = source;
                    diagnostic('bgs-overlay-active');
                    return value;
                  }
                }
              } catch (_) { errors = bump(errors); }
              // An incomplete full transform must not remain in the cache:
              // its KFC categories and detail actions are still gated off.
              try {
                if (fullOverlay && typeof fullOverlay.uninstall === 'function')
                  fullOverlay.uninstall();
                source._cache = cache;
              } catch (_) { errors = bump(errors); }
              overlayMissed = bump(overlayMissed);
              return value;
            }
          }
          overlayMissed = bump(overlayMissed);
        } catch (error) { errors = bump(errors); diagnostic('bgs-overlay-threw', error); }
        diagnostic('bgs-load-finished');
        return value;
      }
      return output.then(applyLoaded, function (error) {
        diagnostic('bgs-load-rejected', error);
        // Recover only the observed missing-value error, never a generic load,
        // network, account, permission, or parse failure. Keep the original
        // error object if a complete local replacement cannot be committed.
        var missing = error && typeof error.message === 'string' &&
          /^EmsDeliveryDataSource\.loadBgsExperience -- Failed to load experience with bgsKey: storeExperience -- @rnps-ppr\/bgs-for-rnps: cannot find the value of container: experience\.v1, key: storeExperience, field: [A-Za-z0-9_-]{1,80}$/.test(error.message);
        if (state !== 3 || !missing) throw error;
        var descriptor;
        var staged = false;
        var prepared = null;
        try {
          var full = root.KfcFullOverlay;
          var fetch = root.__kfcStoreFetchAdapterV1;
          descriptor = Object.getOwnPropertyDescriptor(source, '_cache');
          var oldCache = descriptor && descriptor.value;
          var placeholder = incompleteLayoutPlaceholder(oldCache);
          var vacant = oldCache == null || (typeof oldCache === 'object' &&
            !Array.isArray(oldCache) && Object.keys(oldCache).length === 0 &&
            (Object.getPrototypeOf(oldCache) === Object.prototype ||
             Object.getPrototypeOf(oldCache) === null));
          cacheDiagnostic = {
            cacheOwn: !!descriptor,
            cacheData: !!descriptor && own(descriptor, 'value'),
            cacheWritable: !!descriptor && !!descriptor.writable,
            cacheGetter: !!descriptor && typeof descriptor.get === 'function',
            cacheSetter: !!descriptor && typeof descriptor.set === 'function',
            cacheInherited: !descriptor && '_cache' in source,
            cacheExtensible: Object.isExtensible(source),
            cacheNullish: oldCache == null,
            cacheArray: Array.isArray(oldCache),
            cacheObject: oldCache !== null && typeof oldCache === 'object',
            cacheKeyCount: oldCache && typeof oldCache === 'object' ? Object.keys(oldCache).length : 0,
            cacheVacant: vacant,
            cachePlaceholder: placeholder,
            fallbackApi: !!full && typeof full.prepareLocalExperience === 'function',
            fallbackFetch: !!fetch,
            fallbackDetailEnabled: !!fetch && !!fetch.status().detailViewsEnabled
          };
          diagnostic('bgs-local-cache-check');
          reportCacheShape(oldCache);
          if (descriptor && !own(descriptor, 'value')) throw new Error('local-cache: accessor property');
          if (descriptor && !descriptor.writable) throw new Error('local-cache: readonly property');
          if (descriptor && !vacant && !placeholder) throw new Error('local-cache: nonvacant value');
          if (!descriptor && '_cache' in source) throw new Error('local-cache: inherited property');
          if (!descriptor && !Object.isExtensible(source)) throw new Error('local-cache: nonextensible source');
          if (!cacheDiagnostic.fallbackApi) throw new Error('local-cache: prepare API unavailable');
          if (!fetch) throw new Error('local-cache: fetch adapter unavailable');
          if (cacheDiagnostic.fallbackDetailEnabled) throw new Error('local-cache: detail views already enabled');
          missingCacheAttempts = bump(missingCacheAttempts);
          prepared = full.prepareLocalExperience();
          if (!prepared || typeof prepared.rollback !== 'function') throw error;
          var template = prepared.template;
          if (!template) throw error;
          source._cache = template;
          staged = true;
          if (source._cache !== template) throw error;
          var before = fullOverlayConfirmed;
          applyLoaded(undefined);
          if (fullOverlayConfirmed === before || source._cache === template ||
              !full.status().active || !fetch.status().detailViewsEnabled) throw error;
          missingCacheApplied = bump(missingCacheApplied);
          diagnostic('bgs-local-cache-active');
          return source._cache;
        } catch (fallbackError) {
          if (prepared && typeof prepared.rollback === 'function') {
            try { prepared.rollback(); } catch (_) { errors = bump(errors); }
          }
          if (staged) {
            try {
              if (descriptor) Object.defineProperty(source, '_cache', descriptor);
              else delete source._cache;
            } catch (_) { errors = bump(errors); }
          }
          diagnostic('bgs-local-cache-failed', fallbackError);
          throw error;
        }
      });
    };
    try {
      candidate.loadBgsExperience = next;
      if (candidate.loadBgsExperience !== next) throw new Error('readonly');
      prototype = candidate;
      originalLoad = prior;
      wrappedLoad = next;
      state = 3;
      diagnostic('bgs-decorated');
    } catch (_) {
      errors = bump(errors);
      state = 6;
    }
  }

  function capture(req) {
    captures = bump(captures);
    moduleTable = req.m;
    originalFactory = moduleTable[1107];
    factoryShim = function (module, exports, innerRequire) {
      restoreFactory();
      stopTimer();
      var result;
      try {
        result = Reflect.apply(originalFactory, this,
                               [module, exports, innerRequire]);
      } catch (error) {
        state = 8;
        diagnostic('bgs-factory-threw', error);
        throw error;
      }
      if (state === 2) decorate(module && module.exports);
      return result;
    };
    try {
      moduleTable[1107] = factoryShim;
      state = moduleTable[1107] === factoryShim ? 2 : 6;
      if (state === 2) capturedRequire = req;
      var catalog = root.__kfcStoreCatalogAdapterV1;
      if (state === 2 && catalog) {
        try {
          if (gateMode === 1 &&
              typeof catalog.captureVerifiedLoader === 'function') {
            catalog.captureVerifiedLoader(req, otaSha256);
          } else if (gateMode === 2 &&
                     typeof catalog.captureVisualLoader === 'function') {
            catalog.captureVisualLoader(req);
          }
        } catch (_) { errors = bump(errors); }
      }
      var product = root.__kfcStoreProductAdapterV1;
      if (state === 2 && product) {
        try {
          if (gateMode === 1 &&
              typeof product.captureVerifiedLoader === 'function') {
            product.captureVerifiedLoader(req, otaSha256);
          } else if (gateMode === 2 &&
                     typeof product.captureVisualLoader === 'function') {
            product.captureVisualLoader(req);
          }
        } catch (_) { errors = bump(errors); }
      }
      var navigation = root.__kfcStoreNavigationAdapterV1;
      if (state === 2 && navigation) {
        try {
          if (gateMode === 1 &&
              typeof navigation.captureVerifiedLoader === 'function') {
            navigation.captureVerifiedLoader(req, otaSha256);
          } else if (gateMode === 2 &&
                     typeof navigation.captureVisualLoader === 'function') {
            navigation.captureVisualLoader(req);
          }
        } catch (_) { errors = bump(errors); }
      }
      var loginAction = root.__kfcStoreLoginActionObserverV1;
      if (state === 2 && loginAction &&
          typeof loginAction.captureVisualLoader === 'function') {
        try { loginAction.captureVisualLoader(req); }
        catch (_) { errors = bump(errors); }
      }
      var searchAction = root.__kfcStoreSearchActionObserverV1;
      if (state === 2 && searchAction &&
          typeof searchAction.captureVisualLoader === 'function') {
        try { searchAction.captureVisualLoader(req); }
        catch (_) { errors = bump(errors); }
      }
      var searchBack = root.__kfcStoreSearchBackAdapterV1;
      if (state === 2 && gateMode === 2 && searchBack &&
          typeof searchBack.captureVisualLoader === 'function') {
        try { searchBack.captureVisualLoader(req); }
        catch (_) { errors = bump(errors); }
      }
      var image = root.__kfcStoreImageAdapterV1;
      if (state === 2 && image) {
        try {
          if (gateMode === 1 &&
              typeof image.captureVerifiedLoader === 'function') {
            image.captureVerifiedLoader(req, otaSha256);
          } else if (gateMode === 2 &&
                     typeof image.captureVisualLoader === 'function') {
            image.captureVisualLoader(req);
          }
        } catch (_) { errors = bump(errors); }
      }
      var utility = root.__kfcStoreUtilityAdapterV1;
      if (state === 2 && utility) {
        try {
          if (gateMode === 1 &&
              typeof utility.captureVerifiedLoader === 'function') {
            utility.captureVerifiedLoader(req, otaSha256);
          } else if (gateMode === 2 &&
                     typeof utility.captureVisualLoader === 'function') {
            utility.captureVisualLoader(req);
          }
        } catch (_) { errors = bump(errors); }
      }
      // The visual loader shape can deliver the press marker only when the
      // separate observer was explicitly armed by the native install gate.
      // It cannot authorize an install; native title consent remains required.
      var installPress = root.__kfcStoreInstallPressObserverV1;
      if (state === 2 && installPress) {
        try {
          if (gateMode === 1 &&
              typeof installPress.captureVerifiedLoader === 'function')
            installPress.captureVerifiedLoader(req, otaSha256);
          else if (gateMode === 2 &&
                   typeof installPress.captureShapeLoader === 'function')
            installPress.captureShapeLoader(req);
        } catch (_) { errors = bump(errors); }
      }
      // Capture after the privileged observer so this read-only wrapper sees
      // the action first even when the privileged observer consumes it.
      var installNavigation = root.__kfcStoreInstallNavigationProbeV1;
      if (state === 2 && installNavigation &&
          typeof installNavigation.captureVisualLoader === 'function') {
        try { installNavigation.captureVisualLoader(req); }
        catch (_) { errors = bump(errors); }
      }
      // Display-only CTA diagnostics use the exact loader/module shape. They
      // never pass a capability to the installer or authorize an install.
      var ctaProbe = root.__kfcStoreInstallCtaProbeV1;
      if (state === 2 && ctaProbe &&
          typeof ctaProbe.captureVisualLoader === 'function') {
        try { ctaProbe.captureVisualLoader(req); }
        catch (_) { errors = bump(errors); }
      }
    } catch (_) {
      errors = bump(errors);
      state = 6;
    }
  }

  function matchingEntry(factory, thisArg, args) {
    if (args.length !== 3) return false;
    var module = args[0];
    var exports = args[1];
    var req = args[2];
    return !!(module && module.i === 606 && module.exports === exports &&
      thisArg === exports &&
      typeof req === 'function' && req.s === 606 &&
      Array.isArray(req.m) && req.m.length === 1774 &&
      req.m[606] === factory && typeof req.m[1107] === 'function' &&
      typeof req.m[1105] === 'function' &&
      req.c && req.c[606] === module &&
      !own(req.c, 1107) && !own(req.c, 1105));
  }

  // Diagnostic only: this shape is never captured or modified.
  function observeSystemEntry(factory, thisArg, args) {
    if (systemEntry || args.length !== 3) return;
    var module = args[0];
    var exports = args[1];
    var req = args[2];
    if (module && module.i === 638 && module.exports === exports &&
        thisArg === exports && typeof req === 'function' &&
        req.s === 638 && req.c && req.c[638] === module &&
        Array.isArray(req.m) && req.m[638] === factory) {
      systemEntry = 1;
      if (req.m.length === 1904) systemTable = 1;
    }
  }

  function armWithMode(options, mode) {
    var fetchAdapter = root.__kfcStoreFetchAdapterV1;
    if (state !== 0 ||
        (mode === 1 && (!options ||
          options.verifiedHbcSha256 !== otaSha256)) ||
        (mode !== 1 && mode !== 2) ||
        !fetchAdapter || typeof fetchAdapter.overlayExperience !== 'function' ||
        !fetchAdapter.status().installed ||
        !root.Reflect || typeof root.Reflect.apply !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    gateMode = mode;
    originalCall = Function.prototype.call;
    guardedCall = function (thisArg) {
      var args = Reflect.apply(Array.prototype.slice, arguments, [1]);
      var match = false;
      if (state === 1) {
        try {
          observeSystemEntry(this, thisArg, args);
          match = matchingEntry(this, thisArg, args);
        }
        catch (_) { errors = bump(errors); state = 6; restoreCall(); stopTimer(); }
      }
      if (match) {
        restoreCall();
        capture(args[2]);
      }
      return Reflect.apply(this, thisArg, args);
    };
    state = 1;
    try {
      Function.prototype.call = guardedCall;
      if (Function.prototype.call !== guardedCall) throw new Error('readonly');
      timer = root.setTimeout(function () {
        if (state === 1 || state === 2) state = 5;
        restoreCall();
        restoreFactory();
        var catalog = root.__kfcStoreCatalogAdapterV1;
        if (catalog && typeof catalog.finishBundle === 'function') {
          catalog.finishBundle();
        }
        var product = root.__kfcStoreProductAdapterV1;
        if (product && typeof product.finishBundle === 'function') {
          product.finishBundle();
        }
        var navigation = root.__kfcStoreNavigationAdapterV1;
        if (navigation && typeof navigation.finishBundle === 'function') {
          navigation.finishBundle();
        }
        var loginAction = root.__kfcStoreLoginActionObserverV1;
        if (loginAction && typeof loginAction.finishBundle === 'function') {
          loginAction.finishBundle();
        }
        var searchAction = root.__kfcStoreSearchActionObserverV1;
        if (searchAction && typeof searchAction.finishBundle === 'function') {
          searchAction.finishBundle();
        }
        var searchBack = root.__kfcStoreSearchBackAdapterV1;
        if (searchBack && typeof searchBack.finishBundle === 'function') {
          searchBack.finishBundle();
        }
        var installNavigation = root.__kfcStoreInstallNavigationProbeV1;
        if (installNavigation && typeof installNavigation.finishBundle === 'function') {
          installNavigation.finishBundle();
        }
        var image = root.__kfcStoreImageAdapterV1;
        if (image && typeof image.finishBundle === 'function') {
          image.finishBundle();
        }
        var utility = root.__kfcStoreUtilityAdapterV1;
        if (utility && typeof utility.finishBundle === 'function') {
          utility.finishBundle();
        }
        var installPress = root.__kfcStoreInstallPressObserverV1;
        if (installPress && typeof installPress.finishBundle === 'function') {
          installPress.finishBundle();
        }
        var ctaProbe = root.__kfcStoreInstallCtaProbeV1;
        if (ctaProbe && typeof ctaProbe.finishBundle === 'function') {
          ctaProbe.finishBundle();
        }
        timer = null;
      }, maxArmMs);
      return true;
    } catch (_) {
      errors = bump(errors);
      restoreCall();
      restoreFactory();
      stopTimer();
      state = 6;
      return false;
    }
  }

  function arm(options) { return armWithMode(options, 1); }
  function armVisualOnly() { return armWithMode(null, 2); }

  // The helper may become ready after the Store's exact #606 entry has run.
  // Retain that loader only in this BGS closure and offer it to a separately
  // native-armed install observer. This does not require a module or dispatch
  // an action; the observer and native install gates remain unchanged.
  function replayInstallObserver() {
    installReplayAttempts = bump(installReplayAttempts);
    var req = capturedRequire;
    if (state !== 3 || captures < 1 || !req ||
        moduleTable !== req.m || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[524] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606) return 0;
    var observer = root.__kfcStoreInstallPressObserverV1;
    if (!observer || typeof observer.status !== 'function' ||
        observer.status().state !== 'armed') return 1;
    try {
      var captured = gateMode === 1 &&
        typeof observer.captureVerifiedLoader === 'function' ?
        observer.captureVerifiedLoader(req, otaSha256) :
        gateMode === 2 &&
        typeof observer.captureShapeLoader === 'function' ?
        observer.captureShapeLoader(req) : false;
      if (!captured) return 2;
      if (observer.status().state === 'ready') {
        installReplayReady = bump(installReplayReady);
        return 4;
      }
      return 3;
    } catch (_) { errors = bump(errors); return 2; }
  }

  function finishBundle() {
    bundleReturned = 1;
    // IJSBundle.RunScript may return before the Store entry runs. In the
    // explicitly visual-only mode, keep the strict entry observer armed
    // until its original two-second deadline.
    if (gateMode === 2 && state === 1) return;
    if (state === 1) state = 4;
    restoreCall();
    if (state === 4) {
      restoreFactory();
      stopTimer();
    }
    var catalog = root.__kfcStoreCatalogAdapterV1;
    if (catalog && typeof catalog.finishBundle === 'function') {
      catalog.finishBundle();
    }
    var product = root.__kfcStoreProductAdapterV1;
    if (product && typeof product.finishBundle === 'function') {
      product.finishBundle();
    }
    var navigation = root.__kfcStoreNavigationAdapterV1;
    if (navigation && typeof navigation.finishBundle === 'function') {
      navigation.finishBundle();
    }
    var loginAction = root.__kfcStoreLoginActionObserverV1;
    if (loginAction && typeof loginAction.finishBundle === 'function') {
      loginAction.finishBundle();
    }
    var searchAction = root.__kfcStoreSearchActionObserverV1;
    if (searchAction && typeof searchAction.finishBundle === 'function') {
      searchAction.finishBundle();
    }
    var searchBack = root.__kfcStoreSearchBackAdapterV1;
    if (searchBack && typeof searchBack.finishBundle === 'function') {
      searchBack.finishBundle();
    }
    var installNavigation = root.__kfcStoreInstallNavigationProbeV1;
    if (installNavigation && typeof installNavigation.finishBundle === 'function') {
      installNavigation.finishBundle();
    }
    var image = root.__kfcStoreImageAdapterV1;
    if (image && typeof image.finishBundle === 'function') {
      image.finishBundle();
    }
    var utility = root.__kfcStoreUtilityAdapterV1;
    if (utility && typeof utility.finishBundle === 'function') {
      utility.finishBundle();
    }
    var installPress = root.__kfcStoreInstallPressObserverV1;
    if (installPress && typeof installPress.finishBundle === 'function') {
      installPress.finishBundle();
    }
    var ctaProbe = root.__kfcStoreInstallCtaProbeV1;
    if (ctaProbe && typeof ctaProbe.finishBundle === 'function') {
      ctaProbe.finishBundle();
    }
  }
  function uninstall() {
    restoreCall();
    restoreFactory();
    restoreLoad();
    stopTimer();
    state = 7;
    liveSource = null;
    capturedRequire = null;
    var catalog = root.__kfcStoreCatalogAdapterV1;
    if (catalog && typeof catalog.uninstall === 'function') {
      catalog.uninstall();
    }
    var product = root.__kfcStoreProductAdapterV1;
    if (product && typeof product.uninstall === 'function') {
      product.uninstall();
    }
    var navigation = root.__kfcStoreNavigationAdapterV1;
    if (navigation && typeof navigation.uninstall === 'function') {
      navigation.uninstall();
    }
    var image = root.__kfcStoreImageAdapterV1;
    if (image && typeof image.uninstall === 'function') {
      image.uninstall();
    }
    var utility = root.__kfcStoreUtilityAdapterV1;
    if (utility && typeof utility.uninstall === 'function') {
      utility.uninstall();
    }
    var ctaProbe = root.__kfcStoreInstallCtaProbeV1;
    if (ctaProbe && typeof ctaProbe.uninstall === 'function') {
      ctaProbe.uninstall();
    }
    var installPress = root.__kfcStoreInstallPressObserverV1;
    if (installPress && typeof installPress.uninstall === 'function') {
      installPress.uninstall();
    }
  }
  // Called on the Store JS thread after a separate read-only live feed has
  // delivered a complete Store-safe projection. It does not fetch, navigate,
  // or change the currently rendered React view. All three visual layers are
  // replaced together, and a failed validation leaves the prior cache live.
  // An armed install observer receives the new candidate IDs only after all
  // visual layers commit, and it must confirm each committed detail view.
  function replaceLiveProjection(projection) {
    if (state !== 3 || !liveSource || !liveSource._cache) return false;
    var adapter = root.__kfcStoreFetchAdapterV1;
    var full = root.KfcFullOverlay;
    if (!adapter || typeof adapter.replaceProjection !== 'function' ||
        !full || typeof full.prepareLiveReplacement !== 'function' ||
        typeof full.commitLiveReplacement !== 'function' ||
        typeof adapter.confirmDetailViewsInExperience !== 'function')
      return false;
    var previousCache = liveSource._cache;
    var restoreAdapter = null;
    var restoreFull = null;
    var restoreInstall = null;
    try {
      var prepared = full.prepareLiveReplacement(projection);
      if (!prepared || !prepared.cache ||
          prepared.cache.id !== previousCache.id) return false;
      if (typeof full.confirmNavigationInExperience !== 'function' ||
          !full.confirmNavigationInExperience(prepared.cache)) return false;
      restoreAdapter = adapter.replaceProjection(projection);
      if (typeof restoreAdapter !== 'function') return false;
      restoreFull = full.commitLiveReplacement(prepared);
      if (typeof restoreFull !== 'function' ||
          !adapter.confirmDetailViewsInExperience(prepared.cache))
        throw new Error('live-projection-uncommitted');
      if (liveSource._cache !== previousCache)
        throw new Error('live-cache-changed');
      liveSource._cache = prepared.cache;
      if (liveSource._cache !== prepared.cache)
        throw new Error('live-cache-rejected');
      var installPress = root.__kfcStoreInstallPressObserverV1;
      if (installPress && typeof installPress.status === 'function') {
        var installState = installPress.status().state;
        if (installState === 'armed' || installState === 'captured' ||
            installState === 'ready') {
          if (typeof installPress.replaceCommittedCatalog !== 'function' ||
              !projection || !Array.isArray(projection.categoryPages))
            throw new Error('live-install-observer-unavailable');
          var productIds = [];
          for (var i = 0; i < projection.categoryPages.length; ++i) {
            var page = projection.categoryPages[i];
            if (!page || !Array.isArray(page.products))
              throw new Error('live-install-products-invalid');
            for (var j = 0; j < page.products.length; ++j)
              productIds.push(page.products[j] && page.products[j].id);
          }
          restoreInstall = installPress.replaceCommittedCatalog(
            productIds, prepared.cache.id);
          if (typeof restoreInstall !== 'function')
            throw new Error('live-install-details-uncommitted');
        }
      }
      return true;
    } catch (_) {
      errors = bump(errors);
      if (restoreInstall) try { restoreInstall(); } catch (_) {}
      try { liveSource._cache = previousCache; } catch (_) {}
      if (restoreFull) try { restoreFull(); } catch (_) {}
      if (restoreAdapter) try { restoreAdapter(); } catch (_) {}
      return false;
    }
  }
  function refreshAccountViews() {
    if (state !== 3 || !liveSource || !liveSource._cache) return false;
    var full = root.KfcFullOverlay;
    if (!full || typeof full.refreshAccountViewsInExperience !== 'function')
      return false;
    var previous = liveSource._cache;
    if (!Array.isArray(previous.views)) return false;
    try {
      var refreshed = full.refreshAccountViewsInExperience(previous);
      if (!refreshed || refreshed === previous ||
          refreshed.id !== previous.id ||
          refreshed.navTree !== previous.navTree ||
          !Array.isArray(refreshed.views) ||
          refreshed.views.length !== previous.views.length ||
          liveSource._cache !== previous) return false;
      liveSource._cache = refreshed;
      return liveSource._cache === refreshed;
    } catch (_) {
      errors = bump(errors);
      try { liveSource._cache = previous; } catch (_) {}
      return false;
    }
  }
  function refreshInstallViews(productId) {
    if (state !== 3 || !liveSource || !liveSource._cache) return false;
    var full = root.KfcFullOverlay;
    if (!full || typeof full.refreshInstallViewsInExperience !== 'function')
      return false;
    var previous = liveSource._cache;
    if (!Array.isArray(previous.views)) return false;
    try {
      var refreshed = full.refreshInstallViewsInExperience(previous, productId);
      if (!refreshed || refreshed === previous ||
          refreshed.id !== previous.id ||
          refreshed.navTree !== previous.navTree ||
          refreshed.views.length !== previous.views.length ||
          liveSource._cache !== previous) return false;
      liveSource._cache = refreshed;
      return liveSource._cache === refreshed;
    } catch (_) {
      errors = bump(errors);
      try { liveSource._cache = previous; } catch (_) {}
      return false;
    }
  }
  function status() {
    var result = {state: state, gateMode: gateMode, captures: captures,
      bundleReturned: bundleReturned,
      systemEntry: systemEntry, systemTable: systemTable,
      bgsCalls: bgsCalls,
      cacheSeen: cacheSeen, overlayApplied: overlayApplied,
      fullOverlayApplied: fullOverlayApplied,
      fullOverlayConfirmed: fullOverlayConfirmed,
      detailViewsConfirmed: detailViewsConfirmed,
      overlayMissed: overlayMissed, errors: errors,
      retainedLoader: capturedRequire ? 1 : 0,
      installReplayAttempts: installReplayAttempts,
      installReplayReady: installReplayReady,
      missingCacheAttempts: missingCacheAttempts, missingCacheApplied: missingCacheApplied};
    if (cacheDiagnostic) {
      for (var key in cacheDiagnostic) if (own(cacheDiagnostic, key)) result[key] = cacheDiagnostic[key];
    }
    return result;
  }

  root[slot] = {arm: arm, armVisualOnly: armVisualOnly,
                replayInstallObserver: replayInstallObserver,
                finishBundle: finishBundle,
                replaceLiveProjection: replaceLiveProjection,
                refreshAccountViews: refreshAccountViews,
                refreshInstallViews: refreshInstallViews,
                uninstall: uninstall, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
