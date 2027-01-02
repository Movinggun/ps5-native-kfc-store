/* Optional visual companions for a naturally captured Store loader.
 * There are no module-number, entry-number, firmware, or bundle-digest pins.
 * The only discovery path is a short observer of factories the Store itself
 * executes. It never calls require, opens a route, or dispatches Install.
 */
(function (root) {
  'use strict';
  if (!root || root.KfcLegacyCompanions) return;

  var NAMES = ['catalog', 'product', 'actions', 'image', 'search', 'cart'];
  var MAX_CALLS = 16384;
  var MAX_LAZY_FACTORIES = 4096;
  var LATE_DELAYS = [250, 500, 1000, 2000, 4000, 8000, 16000, 32000];
  var state = 0, reason = 0, req = null, timer = null;
  var lateTimer = null, lateStep = 0, lateCacheCount = 0;
  var originalCall = null, callObserver = null, calls = 0, factories = 0;
  var lazyFactories = [], lazyFactoryCalls = 0;
  var scans = 0;
  var refreshMaxMs = 0;
  var errors = 0, synthetic = 0, delegated = 0, rewritten = 0;
  var utilityTelemetry = {
    searchHandlerCalls: 0, searchBridgeCalls: 0,
    searchBridgeAccepted: 0, searchBridgeRejected: 0,
    searchUtilityAttempts: 0, searchUtilityOpened: 0,
    searchDelegated: 0, cartHandlerCalls: 0,
    cartUtilityAttempts: 0, cartUtilityOpened: 0,
    cartDelegated: 0, navigationAttempts: 0,
    navigationReturned: 0, navigationRejected: 0
  };
  var routes = null, navigation = null, restores = [];
  var searchExitPin = null, searchBack = null;
  var searchExitPending = false, searchExitService = null;
  var searchBackHandled = 0, searchBackRefused = 0;
  var installed = Object.create(null), art = Object.create(null);
  var installedRole = Object.create(null), lateAmbiguousMask = 0;
  var handlePins = Object.create(null);
  var artCount = 0, artProbed = false;
  var imageCachedBoth = 0, imageNetworkOnly = 0, imageBoxOnly = 0;
  // Numeric-only, one-run diagnostics for a cold Store graph. These observe
  // naturally invoked methods and never fetch or evaluate a module.
  var graph = {bgsNavCalls: 0, bgsNavItems: 0, bgsNavErrors: 0,
    bgsViewCalls: 0, bgsViewChildren: 0, bgsViewErrors: 0,
    managerFound: 0, managerNavCalls: 0, managerNavRoots: 0,
    managerNavErrors: 0, managerSceneCalls: 0,
    managerSceneChildren: 0, managerSceneErrors: 0,
    categoryCalls: 0, categoryProducts: 0, categoryErrors: 0};
  var bgsNavInstalled = false, bgsViewInstalled = false;
  var managerPrototype = null, managerInitialScanDone = false;

  function bump(value) { return value < 65535 ? value + 1 : value; }
  function utilityEvent(key) {
    utilityTelemetry[key] = bump(utilityTelemetry[key]);
  }
  function reportUtilityEvent() {
    try {
      var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
      if (reporter && typeof reporter.action === 'function') reporter.action();
    } catch (_) { /* Diagnostics cannot change Store navigation. */ }
  }
  function count(value) {
    return Array.isArray(value) ? Math.min(value.length, 65535) : 0;
  }
  function graphSnapshot() {
    var result = {}, keys = Object.keys(graph);
    for (var i = 0; i < keys.length; ++i) result[keys[i]] = graph[keys[i]];
    return result;
  }
  function observe(result, success, failure) {
    try {
      if (result && typeof result.then === 'function') {
        // Return the original promise to Store. Both side-effect callbacks are
        // guarded, so this observer cannot change its result or rejection.
        result.then(function (value) {
          try { success(value); } catch (_) { errors = bump(errors); }
        }, function () {
          try { failure(); } catch (_) { errors = bump(errors); }
        });
      } else success(result);
    } catch (_) { errors = bump(errors); }
    return result;
  }
  function own(value, key) {
    if (!value || (typeof value !== 'object' &&
        typeof value !== 'function')) return undefined;
    try {
      var descriptor = Object.getOwnPropertyDescriptor(value, key);
      return descriptor && Object.prototype.hasOwnProperty.call(
        descriptor, 'value') ? descriptor.value : undefined;
    } catch (_) { return undefined; }
  }
  function stopTimer() {
    if (timer !== null) {
      try { root.clearTimeout(timer); } catch (_) { errors = bump(errors); }
      timer = null;
    }
  }
  function stopLateTimer() {
    if (lateTimer !== null) {
      try { root.clearTimeout(lateTimer); }
      catch (_) { errors = bump(errors); }
      lateTimer = null;
    }
  }
  function restoreCall() {
    try {
      if (callObserver && Function.prototype.call === callObserver)
        Function.prototype.call = originalCall;
      return !callObserver || Function.prototype.call === originalCall;
    } catch (_) { errors = bump(errors); return false; }
  }
  function restoreLazyFactories() {
    if (!req || !req.m) { lazyFactories = []; return; }
    for (var i = lazyFactories.length - 1; i >= 0; --i) {
      var item = lazyFactories[i];
      try {
        if (own(req.m, String(item.id)) === item.next)
          req.m[item.id] = item.prior;
      } catch (_) { errors = bump(errors); }
    }
    lazyFactories = [];
  }
  function restoreMethods() {
    for (var i = restores.length - 1; i >= 0; --i) {
      var item = restores[i];
      try {
        if (item.object[item.key] === item.next)
          item.object[item.key] = item.prior;
      } catch (_) { errors = bump(errors); }
    }
    restores = [];
  }
  function fail(code) {
    reason = code;
    state = 5;
    restoreCall();
    restoreLazyFactories();
    restoreMethods();
    installed = Object.create(null);
    installedRole = Object.create(null);
    imageCachedBoth = 0; imageNetworkOnly = 0; imageBoxOnly = 0;
    handlePins = Object.create(null);
    routes = null; navigation = null;
    searchExitPin = null; searchBack = null;
    searchExitPending = false; searchExitService = null;
    stopTimer();
    stopLateTimer();
  }
  function replace(object, key, next) {
    var descriptor = object && Object.getOwnPropertyDescriptor(object, key);
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') return false;
    var prior = descriptor.value;
    try {
      object[key] = next(prior);
      if (object[key] === prior || typeof object[key] !== 'function')
        throw new Error('not writable');
      restores.push({object: object, key: key, prior: prior,
        next: object[key]});
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function adapterReady() {
    try {
      var adapter = root.__kfcStoreFetchAdapterV1;
      return !!(adapter && adapter.status().installed);
    } catch (_) { errors = bump(errors); return false; }
  }
  function overlayReady() {
    try {
      var full = root.KfcFullOverlay;
      return !!(full && full.status().installed && full.status().active);
    } catch (_) { errors = bump(errors); return false; }
  }
  function validPage(page, categoryId, offset, limit) {
    return !!(page && page.categoryId === categoryId &&
      page.offset === offset && page.limit === limit &&
      Array.isArray(page.products));
  }
  function integer(value, low, high) {
    return typeof value === 'number' && isFinite(value) &&
      value === Math.floor(value) && value >= low && value <= high;
  }
  function observeCategoryPage(offset, limit, page, started, failed) {
    try {
      var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
      if (reporter && typeof reporter.categoryPage === 'function')
        reporter.categoryPage(4, offset, limit,
          page && Array.isArray(page.products) ? page.products.length : 0,
          page && page.totalNumProducts || 0,
          Math.max(0, Date.now() - started), failed);
    } catch (_) {}
  }
  function collectArt(tree) {
    if (!tree || typeof tree !== 'object') return;
    var stack = [tree], seen = typeof root.WeakSet === 'function' ?
      new root.WeakSet() : null, fallbackSeen = [], visited = 0;
    while (stack.length && visited < 8000 && artCount < 4000) {
      var node = stack.pop();
      if (!node || typeof node !== 'object') continue;
      if (seen) {
        if (seen.has(node)) continue;
        seen.add(node);
      } else {
        if (fallbackSeen.indexOf(node) !== -1) continue;
        // Bound the old-runtime fallback rather than doing a quadratic scan
        // over a full Store plan on the UI thread.
        if (fallbackSeen.length >= 512) return;
        fallbackSeen.push(node);
      }
      ++visited;
      if (Array.isArray(node)) {
        for (var a = Math.min(node.length, 8000) - 1; a >= 0; --a)
          if (node[a] && typeof node[a] === 'object') stack.push(node[a]);
        continue;
      }
      var keys = Object.keys(node);
      if (keys.length > 100) continue;
      for (var i = 0; i < keys.length; ++i) {
        var key = keys[i], value = node[key];
        if ((key === 'imageUrl' || key === 'url') &&
            typeof value === 'string' && value.length < 2048 &&
            /^https?:\/\//i.test(value) && !art[value]) {
          art[value] = true; ++artCount;
        } else if (value && typeof value === 'object') stack.push(value);
      }
    }
  }
  function refreshArt() {
    if (!adapterReady()) return;
    if (artProbed) return;
    artProbed = true;
    var adapter = root.__kfcStoreFetchAdapterV1;
    try {
      if (typeof adapter.syntheticExperience === 'function')
        collectArt(adapter.syntheticExperience({deferInitialView: true}));
      if (typeof adapter.nativeStoreLayoutV2 === 'function')
        collectArt(adapter.nativeStoreLayoutV2());
    } catch (_) { errors = bump(errors); }
  }
  function decorateCatalog(exports) {
    var klass = own(exports, 'CatalogServerDataSource');
    var prototype = own(klass, 'prototype');
    if (!prototype) return false;
    return replace(prototype, 'getCategory', function (prior) {
      return function (categoryId) {
        graph.categoryCalls = bump(graph.categoryCalls);
        var adapter = root.__kfcStoreFetchAdapterV1;
        var full = root.KfcFullOverlay;
        var fullCategory = false, baseCategory = false;
        try {
          fullCategory = !!(full && full.isSyntheticCategory(categoryId));
          baseCategory = !!(adapter && adapter.isSyntheticCategory(categoryId));
        } catch (_) { errors = bump(errors); }
        if (!fullCategory && !baseCategory) {
          delegated = bump(delegated);
          try {
            return observe(Reflect.apply(prior, this, arguments),
              function (page) {
                graph.categoryProducts = count(page && page.products);
              }, function () {
                graph.categoryErrors = bump(graph.categoryErrors);
              });
          } catch (error) {
            graph.categoryErrors = bump(graph.categoryErrors); throw error;
          }
        }
        if (!adapterReady() || (fullCategory && !overlayReady())) {
          graph.categoryErrors = bump(graph.categoryErrors);
          return root.Promise.reject(new Error('KFC category unavailable'));
        }
        var maxResults = arguments[1];
        var limit = arguments[2] === undefined ? 1000 : arguments[2];
        var offset = arguments[3] === undefined ? 0 : arguments[3];
        if ((maxResults !== undefined && !integer(maxResults, 1, 1000)) ||
            !integer(limit, 1, 1000) || !integer(offset, 0, 999)) {
          graph.categoryErrors = bump(graph.categoryErrors);
          return root.Promise.reject(new Error('Invalid KFC category request'));
        }
        var started = Date.now(), page = null;
        try {
          page = fullCategory ? full.categoryPage(categoryId, offset, limit) :
            adapter.syntheticCategoryPage(categoryId, offset, limit);
          if (validPage(page, categoryId, offset, limit)) {
            collectArt(page); synthetic = bump(synthetic);
            graph.categoryProducts = count(page.products);
            observeCategoryPage(offset, limit, page, started, false);
            return root.Promise.resolve(page);
          }
        } catch (_) { errors = bump(errors); }
        observeCategoryPage(offset, limit, page, started, true);
        graph.categoryErrors = bump(graph.categoryErrors);
        return root.Promise.reject(new Error('KFC category page unavailable'));
      };
    });
  }
  function decorateBgsGraph(exports) {
    if (bgsNavInstalled && bgsViewInstalled) return;
    var prototype = own(own(exports, 'default'), 'prototype');
    if (!prototype) return;
    if (!bgsNavInstalled && typeof own(prototype, 'getNavTree') === 'function')
      bgsNavInstalled = replace(prototype, 'getNavTree', function (prior) {
        return function () {
          graph.bgsNavCalls = bump(graph.bgsNavCalls);
          try {
            return observe(Reflect.apply(prior, this, arguments),
              function (nav) { graph.bgsNavItems = count(nav && nav.items); },
              function () { graph.bgsNavErrors = bump(graph.bgsNavErrors); });
          } catch (error) {
            graph.bgsNavErrors = bump(graph.bgsNavErrors); throw error;
          }
        };
      });
    if (!bgsViewInstalled && typeof own(prototype, 'getView') === 'function')
      bgsViewInstalled = replace(prototype, 'getView', function (prior) {
        return function () {
          var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
          var startedAt = reporter &&
            typeof reporter.routeViewReady === 'function' ? Date.now() : 0;
          graph.bgsViewCalls = bump(graph.bgsViewCalls);
          try {
            return observe(Reflect.apply(prior, this, arguments),
              function (view) {
                graph.bgsViewChildren = count(view && view.children);
                if (startedAt) try {
                  reporter.routeViewReady(startedAt);
                } catch (_) {}
              }, function () {
                graph.bgsViewErrors = bump(graph.bgsViewErrors);
              });
          } catch (error) {
            graph.bgsViewErrors = bump(graph.bgsViewErrors); throw error;
          }
        };
      });
  }
  function managerShape(exports) {
    var prototype = own(own(exports, 'default'), 'prototype');
    return prototype && typeof own(prototype, 'getScene') === 'function' &&
      typeof own(prototype, 'getNavTree') === 'function' &&
      typeof own(prototype, '_translateAndHydrateScene') === 'function' ?
      prototype : null;
  }
  function decorateManagerGraph(exports) {
    var found = managerShape(exports);
    if (!found || managerPrototype || graph.managerFound === 2) return;
    managerPrototype = found;
    var navOk = replace(found, 'getNavTree', function (prior) {
      return function () {
        graph.managerNavCalls = bump(graph.managerNavCalls);
        try {
          return observe(Reflect.apply(prior, this, arguments),
            function (nodes) { graph.managerNavRoots = count(nodes); },
            function () {
              graph.managerNavErrors = bump(graph.managerNavErrors);
            });
        } catch (error) {
          graph.managerNavErrors = bump(graph.managerNavErrors); throw error;
        }
      };
    });
    var sceneOk = replace(found, 'getScene', function (prior) {
      return function () {
        var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
        var startedAt = reporter &&
          typeof reporter.routeSceneReady === 'function' ? Date.now() : 0;
        graph.managerSceneCalls = bump(graph.managerSceneCalls);
        try {
          return observe(Reflect.apply(prior, this, arguments),
            function (scene) {
              graph.managerSceneChildren = count(scene && scene.children);
              if (startedAt) try {
                reporter.routeSceneReady(startedAt);
              } catch (_) {}
            }, function () {
              graph.managerSceneErrors = bump(graph.managerSceneErrors);
            });
        } catch (error) {
          graph.managerSceneErrors = bump(graph.managerSceneErrors);
          throw error;
        }
      };
    });
    graph.managerFound = navOk && sceneOk ? 1 : 2;
  }
  function inspectInitialManager() {
    if (managerInitialScanDone) return;
    managerInitialScanDone = true;
    var keys = Object.keys(req.c);
    if (keys.length > 16384) return;
    var found = null, foundPrototype = null;
    for (var i = 0; i < keys.length; ++i) {
      var module = own(req.c, keys[i]);
      var prototype = managerShape(own(module, 'exports'));
      if (!prototype) continue;
      if (foundPrototype && foundPrototype !== prototype) {
        graph.managerFound = 2; return;
      }
      foundPrototype = prototype;
      found = own(module, 'exports');
    }
    if (found) decorateManagerGraph(found);
  }
  function decorateProduct(exports) {
    return replace(exports, 'getProduct', function (prior) {
      return function (productId) {
        var adapter = root.__kfcStoreFetchAdapterV1;
        if (typeof productId !== 'string' || !adapter ||
            !adapter.isSyntheticProductId(productId)) {
          delegated = bump(delegated);
          return Reflect.apply(prior, this, arguments);
        }
        if (!adapterReady())
          return root.Promise.reject(new Error('KFC product unavailable'));
        try {
          var detail = adapter.syntheticProductDetail(productId);
          if (detail && detail.id === productId) {
            collectArt(detail); synthetic = bump(synthetic);
            return root.Promise.resolve(detail);
          }
        } catch (_) { errors = bump(errors); }
        return root.Promise.reject(new Error('KFC product detail unavailable'));
      };
    });
  }
  function decorateActions(exports) {
    return replace(exports, 'executeActions', function (prior) {
      return function (actions) {
        var adapter = root.__kfcStoreFetchAdapterV1;
        if (Array.isArray(actions) && actions.length === 1 &&
            adapterReady() && overlayReady() &&
            adapter.status().detailViewsEnabled) {
          var action = actions[0];
          var bridge = root.__kfcStoreLegacyInstallActionV1;
          if (action && action.type === 'NAVIGATE' &&
              action.targetType === 'EMS_VIEW' &&
              typeof action.target === 'string' && bridge &&
              typeof bridge.match === 'function' &&
              typeof bridge.dispatch === 'function') {
            var productId = null;
            try { productId = bridge.match(action); }
            catch (_) { errors = bump(errors); }
            var full = root.KfcFullOverlay;
            var matched = false;
            try {
              matched = typeof productId === 'string' &&
                adapter.isSyntheticProductId(productId) &&
                adapter.syntheticDetailViewId(productId) ===
                  full.detailViewId(productId) &&
                full.confirmationViewId(productId) === action.target;
            } catch (_) { errors = bump(errors); }
            if (matched) {
              // A matched KFC CTA belongs exclusively to the native bridge.
              // Even a refused dispatch cannot fall through to Sony actions.
              try { return bridge.dispatch(productId) === true; }
              catch (_) { errors = bump(errors); return false; }
            }
            // The same committed KFC CTA can outlive the five-second native
            // status proof. If admission has gone stale, its ordinary Store
            // link would open a confirmation page without sending an install
            // request. Keep the user on the detail and request fresh status.
            if (typeof bridge.confirmationProduct === 'function') {
              var localProduct = null;
              try { localProduct = bridge.confirmationProduct(action); }
              catch (_) { errors = bump(errors); }
              var exactLocalConfirmation = false;
              try {
                exactLocalConfirmation = typeof localProduct === 'string' &&
                  adapter.isSyntheticProductId(localProduct) &&
                  adapter.syntheticDetailViewId(localProduct) ===
                    root.KfcFullOverlay.detailViewId(localProduct) &&
                  root.KfcFullOverlay.confirmationViewId(localProduct) ===
                    action.target;
              } catch (_) { errors = bump(errors); }
              if (exactLocalConfirmation) {
                try {
                  if (typeof bridge.retryConfirmationStatus === 'function')
                    bridge.retryConfirmationStatus(localProduct);
                } catch (_) { errors = bump(errors); }
                return false;
              }
            }
          }
          var accountBridge = root.__kfcStoreLegacyAccountActionV1;
          if (action && action.type === 'NAVIGATE' &&
              action.targetType === 'EMS_CATEGORY' &&
              typeof action.target === 'string' && accountBridge &&
              typeof accountBridge.match === 'function' &&
              typeof accountBridge.dispatch === 'function') {
            var accountAction = null;
            try { accountAction = accountBridge.match(action); }
            catch (_) { errors = bump(errors); }
            if (accountAction) {
              // A committed KFC account field belongs to the native IME.
              // Never pass a refused press to a Sony category route.
              try { return accountBridge.dispatch(accountAction) === true; }
              catch (_) { errors = bump(errors); return false; }
            }
          }
        }
        if (!Array.isArray(actions) || !adapterReady() ||
            !adapter.status().detailViewsEnabled) {
          delegated = bump(delegated);
          return Reflect.apply(prior, this, arguments);
        }
        var changed = null;
        for (var i = 0; i < actions.length; ++i) {
          var action = actions[i];
          if (!action || action.type !== 'NAVIGATE' ||
              action.targetType !== 'PRODUCT' ||
              typeof action.target !== 'string') continue;
          var viewId = adapter.syntheticDetailViewId(action.target);
          if (!viewId) continue;
          if (!changed) changed = actions.slice();
          var copy = {};
          var keys = Object.keys(action);
          for (var j = 0; j < keys.length; ++j) copy[keys[j]] = action[keys[j]];
          copy.targetType = 'EMS_VIEW'; copy.target = viewId;
          changed[i] = copy; rewritten = bump(rewritten);
        }
        if (!changed) {
          delegated = bump(delegated);
          return Reflect.apply(prior, this, arguments);
        }
        var args = Reflect.apply(Array.prototype.slice, arguments, []);
        args[0] = changed;
        return Reflect.apply(prior, this, args);
      };
    });
  }
  function decorateImage(exports) {
    var start = restores.length;
    var ok = replace(exports, 'getNetworkImageURL', function (prior) {
      return function (url) {
        if (typeof url === 'string' && adapterReady()) {
          if (!art[url]) refreshArt();
          if (art[url]) { synthetic = bump(synthetic); return url; }
        }
        delegated = bump(delegated);
        return Reflect.apply(prior, this, arguments);
      };
    });
    if (!ok) return false;
    var box = replace(exports, 'getBoxArtUrl', function (prior) {
      return function (sku) {
        var adapter = root.__kfcStoreFetchAdapterV1;
        var product = sku && sku.product;
        if (adapterReady() && product &&
            adapter.isSyntheticProductId(product.id)) {
          var images = product.media && product.media.images;
          if (Array.isArray(images) && images.length <= 8) {
            for (var i = 0; i < images.length; ++i) {
              var url = images[i] && images[i].url;
              if (!art[url]) refreshArt();
              if (art[url]) { synthetic = bump(synthetic); return url; }
            }
          }
        }
        delegated = bump(delegated);
        return Reflect.apply(prior, this, arguments);
      };
    });
    if (!box) {
      for (var i = restores.length - 1; i >= start; --i) {
        var item = restores[i];
        try {
          if (item.object[item.key] === item.next)
            item.object[item.key] = item.prior;
        } catch (_) { errors = bump(errors); }
      }
      restores.length = start;
    }
    return box;
  }
  function utilityReady() {
    try {
      var full = root.KfcFullOverlay;
      return adapterReady() && !!(full &&
        full.hasCommittedUtilityViews && full.hasCommittedUtilityViews());
    } catch (_) { errors = bump(errors); return false; }
  }
  function refreshIfCacheGrew() {
    if (state !== 3 || !req) return;
    try {
      var size = Object.keys(req.c).length;
      if (size === lateCacheCount) return;
      lateCacheCount = size;
      refresh();
    } catch (_) { errors = bump(errors); }
  }
  function openUtility(kind) {
    var attempt = kind === 'cart' ? 'cartUtilityAttempts' :
      kind === 'search' ? 'searchUtilityAttempts' : null;
    var opened = kind === 'cart' ? 'cartUtilityOpened' :
      kind === 'search' ? 'searchUtilityOpened' : null;
    if (attempt) utilityEvent(attempt);
    try {
      // The Store action executor can load after the short startup observer.
      // Use the same EMS_VIEW action path as a product card so Cart's Back
      // action returns to the Store's own route stack.
      if (!installed.actions) refreshIfCacheGrew();
      if (!utilityReady() || !installed.actions)
        return false;
      var full = root.KfcFullOverlay;
      var ids = full.utilityViewIds();
      var id = ids && ids[kind];
      var result = navigateView(id);
      if (result && opened) utilityEvent(opened);
      return result;
    } catch (_) { errors = bump(errors); return false; }
  }
  function navigateView(id) {
    if (typeof id !== 'string' ||
        !/^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i.test(id) ||
        !installed.actions || !pinValid(installedRole.actions))
      return false;
    var actions = installedRole.actions.exports;
    var execute = own(actions, 'executeActions');
    if (typeof execute !== 'function') return false;
    utilityEvent('navigationAttempts');
    try {
      var result = Reflect.apply(execute, actions,
        [[{type: 'NAVIGATE', targetType: 'EMS_VIEW', target: id}]]) !== false;
      utilityEvent(result ? 'navigationReturned' : 'navigationRejected');
      return result;
    } catch (error) {
      utilityEvent('navigationRejected');
      throw error;
    }
  }
  function navigateSearchResult(viewId) {
    try {
      if (typeof viewId !== 'string' ||
          !/^4b464353-5253-8000-8006-[0-9a-f]{12}$/i.test(viewId) ||
          !searchRouteReady()) return false;
      var route = own(routes, 'ROUTE');
      var service = own(navigation, 'NavigationService') ||
        own(navigation, 'default');
      var ref = own(service, 'navigatorRef');
      var mounted = own(ref, 'current');
      if (own(route, 'STANDALONE_VIEW') !== 'StandaloneView' ||
          typeof own(service, 'navigate') !== 'function' ||
          typeof own(mounted, 'dispatch') !== 'function') return false;
      var stack = own(own(mounted, 'state'), 'nav');
      var rows = own(stack, 'routes');
      var index = own(stack, 'index');
      if (!Array.isArray(rows) || rows.length < 1 || rows.length > 63 ||
          index !== rows.length - 1 || !rows[0] ||
          rows[0].routeName !== 'Main' || !rows[index] ||
          typeof rows[index].key !== 'string') return false;
      var cold = root.KfcColdBgsSeed;
      if (!cold || typeof cold.registerSearchResult !== 'function' ||
          !cold.registerSearchResult(viewId)) return false;
      // A Store action deep-link creates another Elysion executor. Search's
      // query-specific view lives in this executor's committed BGS cache, so
      // open its native StandaloneView on the mounted Store stack instead.
      utilityEvent('navigationAttempts');
      searchBack = {link: 'EMS_VIEW:' + viewId, service: service,
        priorKey: rows[index].key, priorLength: rows.length,
        priorIndex: index};
      var result = Reflect.apply(service.navigate, service,
        ['StandaloneView', {link: 'EMS_VIEW:' + viewId,
          isInternalDeeplink: true}]) !== false;
      if (!result) searchBack = null;
      utilityEvent(result ? 'navigationReturned' : 'navigationRejected');
      return result;
    } catch (_) {
      searchBack = null; errors = bump(errors); return false;
    }
  }
  function searchBackMatches() {
    if (!searchBack || !searchExitPin ||
        !pinValid(searchExitPin) ||
        own(searchExitPin.exports, 'exitApp') !== searchExitPin.wrapper)
      return false;
    var service = searchBack.service;
    var mounted = own(own(service, 'navigatorRef'), 'current');
    var stack = own(own(mounted, 'state'), 'nav');
    var rows = own(stack, 'routes');
    var index = own(stack, 'index');
    if (!Array.isArray(rows) ||
        rows.length !== searchBack.priorLength + 1 ||
        index !== searchBack.priorIndex + 1 ||
        index !== rows.length - 1) return false;
    var prior = rows[searchBack.priorIndex], top = rows[index];
    return !!(prior && prior.key === searchBack.priorKey && top &&
      top.routeName === 'StandaloneView' &&
      top.params && top.params.link === searchBack.link);
  }
  function searchRouteReady(checkUnique) {
    try {
      if (!utilityReady() || !routes || !navigation ||
          !pinValid(handlePins.routes) ||
          !pinValid(handlePins.navigation)) return false;
      var route = own(routes, 'ROUTE');
      var service = own(navigation, 'NavigationService') ||
        own(navigation, 'default');
      var mounted = own(own(service, 'navigatorRef'), 'current');
      var stack = own(own(mounted, 'state'), 'nav');
      var rows = own(stack, 'routes');
      var index = own(stack, 'index');
      return !!(own(route, 'STANDALONE_VIEW') === 'StandaloneView' &&
        typeof own(service, 'navigate') === 'function' &&
        typeof own(mounted, 'dispatch') === 'function' &&
        Array.isArray(rows) && rows.length >= 1 && rows.length <= 63 &&
        index === rows.length - 1 && rows[0] &&
        rows[0].routeName === 'Main' && rows[index] &&
        typeof rows[index].key === 'string' &&
        armSearchBackGuard(service, checkUnique));
    } catch (_) { errors = bump(errors); return false; }
  }
  function possibleSearchExit(exports) {
    if (!exports || typeof exports !== 'object') return false;
    try {
      var descriptor = Object.getOwnPropertyDescriptor(exports, 'exitApp');
      var keys = Object.keys(exports);
      return !!(descriptor && descriptor.writable &&
        typeof descriptor.value === 'function' &&
        keys.length === 1 && keys[0] === 'exitApp');
    } catch (_) { return false; }
  }
  function findSearchExitExport() {
    if (!req || !req.c || !req.m) return false;
    var keys = Object.keys(req.c), found = null;
    if (keys.length > 4096) return false;
    for (var i = 0; i < keys.length; ++i) {
      var key = keys[i];
      if (!/^(0|[1-9][0-9]{0,3})$/.test(key)) continue;
      var id = Number(key), module = own(req.c, key);
      if (id >= req.m.length || !module || own(module, 'i') !== id)
        continue;
      var exports = own(module, 'exports');
      var descriptor = exports &&
        Object.getOwnPropertyDescriptor(exports, 'exitApp');
      if (!descriptor || !descriptor.writable ||
          typeof descriptor.value !== 'function') continue;
      var exportKeys = Object.keys(exports);
      if (exportKeys.length !== 1 || exportKeys[0] !== 'exitApp')
        continue;
      if (found) return false;
      found = {id: id, module: module,
        factory: own(req.m, key), exports: exports};
    }
    return found && typeof found.factory === 'function' ? found : null;
  }
  function hasUnloadedFactory() {
    if (!req || !Array.isArray(req.m) || !req.c ||
        req.m.length > MAX_LAZY_FACTORIES) return false;
    for (var id = 0; id < req.m.length; ++id) {
      if (own(req.c, String(id)) !== undefined) continue;
      var descriptor = Object.getOwnPropertyDescriptor(req.m, String(id));
      if (descriptor && descriptor.writable &&
          typeof descriptor.value === 'function') return true;
    }
    return false;
  }
  function armSearchBackGuard(service, checkUnique) {
    // Numeric status reads are frequent. They inspect an already pinned
    // wrapper without scanning or mutating modules. Actual presses and query
    // submissions perform the full bounded uniqueness scan below.
    if (checkUnique === false) return !!(
      searchExitPin && pinValid(searchExitPin) &&
        searchExitPin.service === service &&
        own(searchExitPin.exports, 'exitApp') === searchExitPin.wrapper ||
      searchExitPending && searchExitService === service &&
        (lazyFactories.length > 0 ||
          state === 2 && Function.prototype.call === callObserver));
    // Rescan the bounded cache for every Search. A later same-shaped export
    // or replacement of our exitApp wrapper must disable Search navigation.
    var found = findSearchExitExport();
    if (found === false) {
      searchBack = null;
      return false;
    }
    if (searchExitPin) {
      var pinned = !!(pinValid(searchExitPin) &&
        found.module === searchExitPin.module &&
        found.exports === searchExitPin.exports &&
        searchExitPin.service === service &&
        own(searchExitPin.exports, 'exitApp') === searchExitPin.wrapper);
      if (!pinned) searchBack = null;
      return pinned;
    }
    if (!found) {
      // The Store loads exitApp only when StandaloneView handles Back on
      // some bundles. Watch naturally executed factories and decorate that
      // unique export before require returns to the Back callback.
      if (searchExitService && searchExitService !== service) return false;
      if (!hasUnloadedFactory()) return false;
      searchExitService = service;
      searchExitPending = true;
      armLazyFactories();
      return lazyFactories.length > 0 ||
        state === 2 && Function.prototype.call === callObserver;
    }
    var installed = replace(found.exports, 'exitApp', function (prior) {
      return function () {
        if (arguments.length === 0 && searchBack &&
            searchBack.service === service &&
            searchBackMatches()) {
          var routeReporter = root.__kfcStoreRuntimeFamilyStatusV1;
          var routeStartedAt = 0;
          if (routeReporter &&
              typeof routeReporter.routeBackBegin === 'function')
            try { routeStartedAt = routeReporter.routeBackBegin(); }
            catch (_) {}
          searchBackHandled = bump(searchBackHandled);
          searchBack = null;
          searchExitPending = false;
          searchExitService = null;
          restoreLazyFactories();
          reportUtilityEvent();
          if (routeStartedAt &&
              typeof routeReporter.routeBackDone === 'function')
            try { routeReporter.routeBackDone(1, routeStartedAt); }
            catch (_) {}
          // StandaloneView itself calls navigation.goBack immediately after
          // exitApp. Suppress only this exact Search result's app exit.
          return undefined;
        }
        searchBackRefused = bump(searchBackRefused);
        reportUtilityEvent();
        return Reflect.apply(prior, this, arguments);
      };
    });
    if (!installed) return false;
    found.wrapper = own(found.exports, 'exitApp');
    found.service = service;
    searchExitPin = found;
    // Keep watching until the exact result Back is consumed. A second
    // same-shaped export invalidates this guard before its callback runs.
    searchExitPending = true;
    searchExitService = service;
    armLazyFactories();
    return pinValid(searchExitPin) &&
      typeof searchExitPin.wrapper === 'function';
  }
  function decorateSearch(exports) {
    return replace(exports, 'default', function (prior) {
      return function (type) {
        if (type === 'SEARCH') utilityEvent('searchHandlerCalls');
        if (type === 'SEARCH' && utilityReady()) {
          var searchBridge = root.KfcLegacyRuntimeSearch;
          if (searchBridge && typeof searchBridge.press === 'function') {
            utilityEvent('searchBridgeCalls');
            try {
              if (searchBridge.press() === true) {
                utilityEvent('searchBridgeAccepted');
                reportUtilityEvent();
                return true;
              }
              utilityEvent('searchBridgeRejected');
            }
            catch (_) {
              errors = bump(errors);
              utilityEvent('searchBridgeRejected');
            }
          }
        }
        if ((type === 'SEARCH' || type === 'WISHLIST') &&
            utilityReady()) {
          var result = openUtility(type === 'SEARCH' ?
            'search' : 'wishlist');
          reportUtilityEvent();
          return result;
        }
        if (type === 'SEARCH') utilityEvent('searchDelegated');
        delegated = bump(delegated);
        try { return Reflect.apply(prior, this, arguments); }
        finally { if (type === 'SEARCH') reportUtilityEvent(); }
      };
    });
  }
  function decorateCart(exports) {
    var item = own(exports, 'default');
    return replace(item, 'cart', function (prior) {
      return function () {
        if (arguments.length === 0) utilityEvent('cartHandlerCalls');
        if (arguments.length === 0 && utilityReady()) {
          var result = openUtility('cart');
          reportUtilityEvent();
          return result;
        }
        if (arguments.length === 0) utilityEvent('cartDelegated');
        delegated = bump(delegated);
        try { return Reflect.apply(prior, this, arguments); }
        finally { if (arguments.length === 0) reportUtilityEvent(); }
      };
    });
  }
  var decorators = {catalog: decorateCatalog, product: decorateProduct,
    actions: decorateActions, image: decorateImage,
    search: decorateSearch, cart: decorateCart};
  function inspectRoles() {
    scans = bump(scans);
    var resolver = root.KfcLegacyBgsRoleResolver;
    if (!resolver || typeof resolver.inspect !== 'function') return null;
    var report = resolver.inspect(req);
    if (report) {
      imageCachedBoth = report.imageCachedBoth || 0;
      imageNetworkOnly = report.imageNetworkOnly || 0;
      imageBoxOnly = report.imageBoxOnly || 0;
    }
    if (!report || report.state !== 2 || !report.roles ||
        !report.roles.bgs || report.entryId !== req.s ||
        report.moduleCount !== req.m.length) return null;
    return report;
  }
  function pinFor(role) {
    return {id: role.moduleId,
      module: own(req.c, String(role.moduleId)),
      factory: own(req.m, String(role.moduleId)),
      exports: role.exports};
  }
  function pinValid(pin) {
    return !!(pin && own(req.c, String(pin.id)) === pin.module &&
      own(req.m, String(pin.id)) === pin.factory &&
      own(pin.module, 'i') === pin.id &&
      own(pin.module, 'exports') === pin.exports);
  }
  // Read-only UI status consumers can use the navigation handle already
  // verified by refresh(). Do not rescan the whole module cache on every
  // status tick; privileged action paths retain their own full role check.
  function navigationService() {
    if (state === 0 || state === 1 || state === 2) return undefined;
    if (state !== 3 || !req) return null;
    if (!handlePins.navigation) return undefined;
    var pin = handlePins.navigation;
    if (!pin || !pinValid(pin) || pin.exports !== navigation) return null;
    var found = own(navigation, 'NavigationService') ||
      own(navigation, 'default');
    return found && typeof own(found, 'navigate') === 'function' &&
      typeof own(found, 'getCurrentRoute') === 'function' &&
      own(found, 'navigatorRef') ? found : null;
  }
  function refresh() {
    // A later host report may rescan already cached exports after the short
    // factory observer expires. It still never invokes an unloaded module.
    if (state !== 1 && state !== 2 && state !== 3) return false;
    var startedAt = Date.now();
    try {
    var report = inspectRoles();
    if (!report) { fail(3); return false; }
    // A naturally loaded second export can make an optional role ambiguous
    // after its original module was already verified and decorated. Keep the
    // exact cached export that was verified earlier, but never choose or
    // decorate the new ambiguous candidate. A changed or vanished original
    // still fails closed.
    var roleBits = {catalog: 1, product: 2, actions: 3,
      search: 4, cart: 5, image: 6};
    for (var a = 0; a < NAMES.length; ++a) {
      var known = NAMES[a], pin = installedRole[known];
      if (!installed[known]) continue;
      if (report.roles[known]) {
        if (!pin || report.roles[known].moduleId !== pin.id ||
            report.roles[known].exports !== pin.exports) {
          fail(6); return false;
        }
        continue;
      }
      var bit = 1 << roleBits[known];
      if (!(report.ambiguousMask & bit) || !pinValid(pin)) {
        fail(6); return false;
      }
      lateAmbiguousMask |= bit;
    }
    // Route and navigation handles are optional too. A late barrel export can
    // duplicate their shape; retain only the exact cached handle previously
    // verified, without selecting the newcomer.
    var handleNames = ['routes', 'navigation'];
    for (var h = 0; h < handleNames.length; ++h) {
      var handleName = handleNames[h], found = report.roles[handleName];
      var handlePin = handlePins[handleName];
      var handleBit = 1 << (handleName === 'routes' ? 8 : 7);
      if (found) {
        if (handlePin && (!pinValid(handlePin) ||
            found.moduleId !== handlePin.id ||
            found.exports !== handlePin.exports)) {
          fail(6); return false;
        }
        if (!handlePin) handlePins[handleName] = pinFor(found);
      } else if (handlePin) {
        if (!(report.ambiguousMask & handleBit) ||
            !pinValid(handlePin)) { fail(6); return false; }
        lateAmbiguousMask |= handleBit;
      }
    }
    routes = handlePins.routes ? handlePins.routes.exports : null;
    navigation = handlePins.navigation ? handlePins.navigation.exports : null;
    decorateBgsGraph(report.roles.bgs.exports);
    inspectInitialManager();
    for (var i = 0; i < NAMES.length; ++i) {
      var name = NAMES[i], role = report.roles[name];
      if (!role || installed[name]) continue;
      try {
        installed[name] = decorators[name](role.exports) === true;
        if (installed[name]) installedRole[name] = pinFor(role);
      } catch (_) { errors = bump(errors); }
    }
    if (installed.image) refreshArt();
    return true;
    } finally {
      var duration = Date.now() - startedAt;
      if (Number.isFinite(duration) && duration >= 0)
        refreshMaxMs = Math.max(refreshMaxMs, Math.min(65535, duration));
      try {
        var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
        if (reporter && typeof reporter.scan === 'function') reporter.scan();
      } catch (_) {}
    }
  }
  function coreRolesReady() {
    // Product cards and their Store-owned navigation are enough to leave the
    // global call observer. Optional Search, Cart, image, and route exports
    // can still be discovered by the bounded unloaded-factory watcher.
    return !!(installed.catalog && installed.product && installed.actions);
  }
  function finishCallObservation(why) {
    if (state !== 1 && state !== 2) return;
    reason = why;
    state = 3;
    restoreCall();
    stopTimer();
    armLazyFactories();
    scheduleLateRefresh();
  }
  function scheduleLateRefresh() {
    if (state !== 3 || !req || lateTimer !== null ||
        lateStep >= LATE_DELAYS.length ||
        (installed.search && installed.cart && routes && navigation)) return;
    try {
      lateTimer = root.setTimeout(function () {
        lateTimer = null;
        if (state !== 3 || !req) return;
        // One full scan after factory completion, then only on cache growth.
        // Eight sparse checks are the entire background budget; no timer is
        // kept alive during a long transfer or after the roles are found.
        if (lateStep === 0) refresh();
        else refreshIfCacheGrew();
        ++lateStep;
        scheduleLateRefresh();
      }, LATE_DELAYS[lateStep]);
    } catch (_) { errors = bump(errors); }
  }
  function factoryCall(factory, thisArg, module, exports, activeRequire) {
    if (activeRequire !== req || thisArg !== exports ||
        !module || own(module, 'exports') !== exports) return false;
    var id = own(module, 'i');
    return Number.isInteger(id) && id >= 0 && id < req.m.length &&
      own(req.m, String(id)) === factory &&
      own(req.c, String(id)) === module;
  }
  function possibleRole(exports) {
    // Most Store factories are unrelated. Classifying the entire cache for
    // each of them would be quadratic during startup on a cold profile.
    if (!exports || typeof exports !== 'object') return false;
    if (typeof own(exports, 'getProduct') === 'function' ||
        typeof own(exports, 'executeActions') === 'function' ||
        typeof own(exports, 'getNetworkImageURL') === 'function' ||
        own(exports, 'CatalogServerDataSource') ||
        own(exports, 'NavigationService') ||
        own(exports, 'ROUTE') || own(exports, 'TYPE') ||
        managerShape(exports)) return true;
    var item = own(exports, 'default');
    if (item && typeof own(item, 'navigate') === 'function' &&
        own(item, 'navigatorRef') &&
        typeof own(item, 'setParams') === 'function') return true;
    return !!(item && typeof own(item, 'cart') === 'function');
  }
  function armLazyFactories() {
    if (state !== 3 || !req || !Array.isArray(req.m) ||
        req.m.length > MAX_LAZY_FACTORIES ||
        (installed.search && installed.cart && routes && navigation &&
          !searchExitPending) ||
        lazyFactories.length) return;
    // The Search deeplink module can remain unloaded until its first press.
    // Observe only naturally executed, still-unloaded Store factories. Unlike
    // a persistent Function.call observer, this adds no cost to ordinary calls.
    for (var id = 0; id < req.m.length; ++id) {
      if (own(req.c, String(id)) !== undefined) continue;
      var descriptor;
      try { descriptor = Object.getOwnPropertyDescriptor(req.m, String(id)); }
      catch (_) { errors = bump(errors); continue; }
      if (!descriptor || !descriptor.writable ||
          typeof descriptor.value !== 'function') continue;
      (function (moduleId, prior) {
        var next = function (module, exports, activeRequire) {
          var result;
          try { result = Reflect.apply(prior, this, arguments); }
          finally {
            // Restore before classifying so the role pin records the original
            // factory identity. A throwing module stays on its original path.
            try {
              if (own(req.m, String(moduleId)) === next)
                req.m[moduleId] = prior;
            } catch (_) { errors = bump(errors); }
          }
          // This observer is ancillary to the Store factory. Neither a role
          // classifier failure nor cleanup may replace its successful return.
          try {
            if (state === 3 && own(req.m, String(moduleId)) === prior &&
                activeRequire === req && module &&
                own(module, 'i') === moduleId &&
                own(req.c, String(moduleId)) === module) {
              lazyFactoryCalls = bump(lazyFactoryCalls);
              var factoryExports = own(module, 'exports');
              // Manager exports may arrive after the core roles. The prior
              // global call observer handled them; preserve that coverage.
              if (managerShape(factoryExports))
                decorateManagerGraph(factoryExports);
              if (possibleRole(factoryExports)) refresh();
              if (searchExitPending && possibleSearchExit(factoryExports) &&
                  !armSearchBackGuard(searchExitService, true)) {
                searchExitPending = false;
                searchExitService = null;
                restoreLazyFactories();
              }
              if (installed.search && installed.cart && routes &&
                  navigation && !searchExitPending)
                restoreLazyFactories();
            }
          } catch (_) {
            errors = bump(errors);
            try { fail(5); } catch (_) {}
          }
          return result;
        };
        try {
          req.m[moduleId] = next;
          if (own(req.m, String(moduleId)) === next)
            lazyFactories.push({id: moduleId, prior: prior, next: next});
        } catch (_) { errors = bump(errors); }
      })(id, descriptor.value);
    }
  }
  function armCaptured(activeRequire, options) {
    if (state !== 0 || !options || options.activeBundle !== true ||
        typeof activeRequire !== 'function' ||
        !Array.isArray(activeRequire.m) || !activeRequire.c ||
        options.entryId !== activeRequire.s ||
        options.moduleCount !== activeRequire.m.length ||
        !options.roles || options.roles.state !== 2 ||
        !options.roles.roles || !options.roles.roles.bgs ||
        !root.KfcLegacyBgsRoleResolver ||
        typeof root.KfcLegacyBgsRoleResolver.inspect !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    req = activeRequire;
    var report = inspectRoles();
    if (!report || report.roles.bgs.moduleId !==
        options.roles.roles.bgs.moduleId) { req = null; return false; }
    state = 1;
    if (!refresh()) { req = null; return false; }
    if (coreRolesReady()) {
      finishCallObservation(3);
      return true;
    }
    originalCall = Function.prototype.call;
    callObserver = function (thisArg, module, exports, activeRequire) {
      var matched = false;
      if (state === 2 && arguments.length === 4)
        matched = factoryCall(this, thisArg, module, exports,
          activeRequire);
      var result;
      try { result = Reflect.apply(originalCall, this, arguments); }
      catch (error) { if (matched) fail(4); throw error; }
      if (matched && state === 2) {
        factories = bump(factories);
        var factoryExports = own(module, 'exports');
        if (managerShape(factoryExports))
          decorateManagerGraph(factoryExports);
        if (possibleRole(factoryExports)) refresh();
        if (searchExitPending && possibleSearchExit(factoryExports) &&
            !armSearchBackGuard(searchExitService, true)) {
          searchExitPending = false;
          searchExitService = null;
        }
        if (coreRolesReady()) finishCallObservation(3);
      }
      if (state === 2) {
        calls = bump(calls);
        if (calls >= MAX_CALLS) finishCallObservation(2);
      }
      return result;
    };
    try {
      Function.prototype.call = callObserver;
      if (Function.prototype.call !== callObserver) throw Error();
      state = 2;
      timer = root.setTimeout(function () {
        if (state === 2) finishCallObservation(1);
        timer = null;
      }, 3000);
      return true;
    } catch (_) { errors = bump(errors); fail(5); return false; }
  }
  function uninstall() {
    state = 6;
    restoreCall(); restoreLazyFactories(); restoreMethods(); stopTimer();
    stopLateTimer();
    installed = Object.create(null);
    installedRole = Object.create(null);
    handlePins = Object.create(null);
    req = null; routes = null; navigation = null;
    searchExitPin = null; searchBack = null;
    searchExitPending = false; searchExitService = null;
    bgsNavInstalled = false; bgsViewInstalled = false;
    managerPrototype = null; managerInitialScanDone = false;
  }
  function status() {
    var roles = {};
    for (var i = 0; i < NAMES.length; ++i)
      roles[NAMES[i]] = !!installed[NAMES[i]];
    roles.navigation = !!navigation; roles.routes = !!routes;
    var utility = {}, keys = Object.keys(utilityTelemetry);
    for (var j = 0; j < keys.length; ++j)
      utility[keys[j]] = utilityTelemetry[keys[j]];
    return {state: state, reason: reason, calls: calls,
      factories: factories, scans: scans, refreshMaxMs: refreshMaxMs,
      roles: roles, artCount: artCount,
      imageCachedBoth: imageCachedBoth,
      imageNetworkOnly: imageNetworkOnly,
      imageBoxOnly: imageBoxOnly,
      lazyFactories: lazyFactories.length,
      lazyFactoryCalls: lazyFactoryCalls,
      synthetic: synthetic, delegated: delegated,
      rewritten: rewritten, errors: errors,
      lateAmbiguousMask: lateAmbiguousMask,
      searchBackHandled: searchBackHandled,
      searchBackRefused: searchBackRefused,
      graph: graphSnapshot(), utility: utility};
  }
  Object.defineProperty(root, 'KfcLegacyCompanions', {
    value: Object.freeze({armCaptured: armCaptured, refresh: refresh,
      searchRouteReady: searchRouteReady,
      navigateSearchResult: navigateSearchResult,
      navigationService: navigationService,
      uninstall: uninstall, status: status}),
    configurable: false, writable: false
  });
})(typeof globalThis === 'object' ? globalThis : this);
