/* Visual-only route for the original Store's Search, Wishlist and Cart icons.
 * The stock icon components stay in place. BGS passes the private OTA loader
 * only after matching its #606/1774 shape; this file never hooks a global.
 * It does not save a wishlist, create a cart, request a ticket or install.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreUtilityAdapterV1';
  if (!root || root[slot]) return;

  var otaSha256 = '88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb';
  var utilityIds = {
    search: '4b464355-544c-8000-8001-4b464355544c',
    wishlist: '4b464355-544c-8000-8002-4b464355544c',
    cart: '4b464355-544c-8000-8003-4b464355544c'
  };
  var maxArmMs = 2000;
  // 0 idle, 1 armed, 2 captured, 3 both exports decorated, 4 missed,
  // 5 expired, 6 unsupported shape, 7 stopped, 8 factory failed.
  var state = 0;
  // 0 none, 1 verified active HBC digest, 2 OTA loader shape only.
  var gateMode = 0;
  var viewIds = null;
  var moduleTable = null;
  var requireStore = null;
  var originalSearchFactory = null;
  var originalCartFactory = null;
  var searchFactoryShim = null;
  var cartFactoryShim = null;
  var searchExport = null;
  var cartExport = null;
  var originalSearch = null;
  var originalCart = null;
  var wrappedSearch = null;
  var wrappedCart = null;
  var timer = null;
  var captures = 0;
  var decorated = 0;
  var routedSearch = 0;
  var searchSubmissions = 0;
  var routedWishlist = 0;
  var routedCart = 0;
  var delegated = 0;
  var routeFailures = 0;
  var errors = 0;
  var legacySearchProbeRequested = false;

  function bump(value) { return value < 65535 ? value + 1 : 65535; }
  function own(value, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, value, [key]);
  }
  function stopTimer() {
    if (timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
  }
  function restoreFactories() {
    if (!moduleTable) return;
    try {
      if (searchFactoryShim && moduleTable[59] === searchFactoryShim)
        moduleTable[59] = originalSearchFactory;
      if (cartFactoryShim && moduleTable[190] === cartFactoryShim)
        moduleTable[190] = originalCartFactory;
    } catch (_) { errors = bump(errors); }
  }
  function restoreExports() {
    try {
      if (searchExport && searchExport.default === wrappedSearch)
        searchExport.default = originalSearch;
      if (cartExport && cartExport.cart === wrappedCart)
        cartExport.cart = originalCart;
    } catch (_) { errors = bump(errors); }
  }
  function stillInstalled() {
    try {
      var adapter = root.__kfcStoreFetchAdapterV1;
      var full = root.KfcFullOverlay;
      return !!(adapter && adapter.status().installed &&
        adapter.status().detailViewsEnabled && full &&
        full.hasCommittedUtilityViews());
    } catch (_) { errors = bump(errors); return false; }
  }
  function openViewId(target) {
    try {
      if (typeof target !== 'string' ||
          !/^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$/i.test(target) ||
          !stillInstalled() || !requireStore) {
        routeFailures = bump(routeFailures);
        return false;
      }
      var common = requireStore(11);
      var linking = common && common.LinkingPS;
      if (!linking || typeof linking.openURL !== 'function') {
        routeFailures = bump(routeFailures);
        return false;
      }
      var result = Reflect.apply(linking.openURL, linking,
        ['psgamestore:browse?viewId=' + target + '&context=elysion']);
      if (result && typeof result.then === 'function') {
        return result.then(function (value) {
          if (value === false) routeFailures = bump(routeFailures);
          return value === false ? false : true;
        }, function () { routeFailures = bump(routeFailures); return false; });
      }
      if (result === false) routeFailures = bump(routeFailures);
      return result;
    } catch (_) {
      routeFailures = bump(routeFailures);
      errors = bump(errors);
      return false;
    }
  }
  function openView(kind) {
    var target = viewIds && viewIds[kind];
    var account = root.__kfcStoreAccountStateV1;
    if (kind === 'wishlist' && account &&
        account.state !== 'signed_in') {
      // The account page must remain reachable after a live catalog failure.
      // A deep link would start a fresh Store executor without committed BGS
      // views and strand the user on an empty page.
      return openSearchResultInStore(target);
    }
    return openViewId(target);
  }
  function openSearchResultInStore(target) {
    // An OS deep link starts another Elysion executor. A typed result exists
    // only in this executor's committed overlay, so use the Store's own
    // StandaloneView route while its navigation ref is alive.
    try {
      if (typeof target !== 'string' ||
          !/^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$/i.test(target) ||
          !stillInstalled() || !requireStore) return false;
      var routes = requireStore(178);
      var navigation = requireStore(86);
      var service = navigation && navigation.NavigationService;
      if (!routes || !routes.ROUTE ||
          routes.ROUTE.STANDALONE_VIEW !== 'StandaloneView' ||
          !service || !service.navigatorRef ||
          !service.navigatorRef.current ||
          typeof service.navigatorRef.current.dispatch !== 'function' ||
          typeof service.navigate !== 'function') return false;
      return Reflect.apply(service.navigate, service,
        ['StandaloneView', {link: 'EMS_VIEW:' + target,
          isInternalDeeplink: true}]) !== false;
    } catch (_) { errors = bump(errors); return false; }
  }
  function submitSearchQuery(query) {
    try {
      var full = root.KfcFullOverlay;
      if (!stillInstalled() || !full ||
          typeof full.submitSearchQuery !== 'function') return false;
      var result = full.submitSearchQuery(query);
      if (!result || !result.viewId) return false;
      searchSubmissions = bump(searchSubmissions);
      if (openSearchResultInStore(result.viewId)) return true;
      routeFailures = bump(routeFailures);
      // The static Search page explains the temporary failure. Never deep
      // link the dynamic result into a fresh executor where it cannot exist.
      openView('search');
      return false;
    } catch (_) {
      errors = bump(errors);
      return false;
    }
  }
  function decorateSearch(exports) {
    var descriptor = exports && Object.getOwnPropertyDescriptor(exports, 'default');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function' || !exports.TYPE ||
        exports.TYPE.SEARCH !== 'SEARCH' ||
        exports.TYPE.WISHLIST !== 'WISHLIST') return false;
    var prior = descriptor.value;
    var next = function (type) {
      if (type === 'SEARCH' || type === 'WISHLIST') {
        if (stillInstalled()) {
          if (type === 'SEARCH') {
            routedSearch = bump(routedSearch);
            var observer = root.__kfcStoreSearchActionObserverV1;
            if (observer && typeof observer.pressFromUtility === 'function') {
              try {
                if (observer.pressFromUtility()) return true;
              } catch (_) { errors = bump(errors); }
            }
          } else routedWishlist = bump(routedWishlist);
          return openView(type === 'SEARCH' ? 'search' : 'wishlist');
        }
      }
      delegated = bump(delegated);
      return Reflect.apply(prior, this, arguments);
    };
    try {
      exports.default = next;
      if (exports.default !== next) throw new Error('readonly');
      searchExport = exports;
      originalSearch = prior;
      wrappedSearch = next;
      decorated |= 1;
      if (decorated === 3) state = 3;
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function decorateCart(exports) {
    var item = exports && exports.default;
    var descriptor = item && Object.getOwnPropertyDescriptor(item, 'cart');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') return false;
    var prior = descriptor.value;
    var next = function () {
      // The top utility button calls cart() without a checkout payload.
      if (arguments.length === 0 && stillInstalled()) {
        routedCart = bump(routedCart);
        return openView('cart');
      }
      delegated = bump(delegated);
      return Reflect.apply(prior, this, arguments);
    };
    try {
      item.cart = next;
      if (item.cart !== next) throw new Error('readonly');
      cartExport = item;
      originalCart = prior;
      wrappedCart = next;
      decorated |= 2;
      if (decorated === 3) state = 3;
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function captureLoader(req, mode) {
    if (state !== 1 || gateMode !== mode || !req ||
        typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[59] !== 'function' ||
        typeof req.m[190] !== 'function' ||
        typeof req.m[1105] !== 'function' ||
        typeof req.m[1107] !== 'function' ||
        !req.c || !req.c[606] || req.c[606].i !== 606) return false;
    captures = bump(captures);
    requireStore = req;
    moduleTable = req.m;
    stopTimer();
    state = 2;
    if (own(req.c, 59)) {
      if (!req.c[59] || req.c[59].i !== 59 ||
          !decorateSearch(req.c[59].exports)) state = 6;
    } else {
      originalSearchFactory = moduleTable[59];
      searchFactoryShim = function (module, exports, innerRequire) {
        if (moduleTable[59] === searchFactoryShim)
          moduleTable[59] = originalSearchFactory;
        var result;
        try {
          result = Reflect.apply(originalSearchFactory, this,
            [module, exports, innerRequire]);
        } catch (error) { state = 8; throw error; }
        if (state === 2 && !decorateSearch(module && module.exports)) state = 6;
        return result;
      };
      try {
        moduleTable[59] = searchFactoryShim;
        if (moduleTable[59] !== searchFactoryShim) state = 6;
      } catch (_) { errors = bump(errors); state = 6; }
    }
    if (state !== 6 && own(req.c, 190)) {
      if (!req.c[190] || req.c[190].i !== 190 ||
          !decorateCart(req.c[190].exports)) state = 6;
    } else if (state !== 6) {
      originalCartFactory = moduleTable[190];
      cartFactoryShim = function (module, exports, innerRequire) {
        if (moduleTable[190] === cartFactoryShim)
          moduleTable[190] = originalCartFactory;
        var result;
        try {
          result = Reflect.apply(originalCartFactory, this,
            [module, exports, innerRequire]);
        } catch (error) { state = 8; throw error; }
        if (state === 2 && !decorateCart(module && module.exports)) state = 6;
        return result;
      };
      try {
        moduleTable[190] = cartFactoryShim;
        if (moduleTable[190] !== cartFactoryShim) state = 6;
      } catch (_) { errors = bump(errors); state = 6; }
    }
    if (state === 6) {
      restoreFactories();
      restoreExports();
      return false;
    }
    return true;
  }
  function armWithMode(mode, digest) {
    var adapter = root.__kfcStoreFetchAdapterV1;
    var full = root.KfcFullOverlay;
    var ready = false;
    try { ready = !!(adapter && adapter.status().installed); }
    catch (_) { return false; }
    if (state !== 0 || (mode === 1 && digest !== otaSha256) ||
        (mode !== 1 && mode !== 2) || !ready ||
        !full || typeof full.utilityViewIds !== 'function' ||
        typeof full.hasCommittedUtilityViews !== 'function' ||
        !root.__kfcStoreBgsAdapterV1 ||
        !root.Reflect || typeof root.Reflect.apply !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    var ids = full.utilityViewIds();
    if (!ids || ids.search !== utilityIds.search ||
        ids.wishlist !== utilityIds.wishlist || ids.cart !== utilityIds.cart)
      return false;
    viewIds = {search: ids.search, wishlist: ids.wishlist, cart: ids.cart};
    gateMode = mode;
    state = 1;
    try {
      timer = root.setTimeout(function () {
        if (state === 1) state = 5;
        timer = null;
      }, maxArmMs);
      return true;
    } catch (_) { state = 6; errors = bump(errors); return false; }
  }
  function arm(options) {
    return armWithMode(1, options && options.verifiedHbcSha256);
  }
  function armVisualOnly() { return armWithMode(2, null); }
  function enableNativeSearchProbe() {
    if (state !== 1 && state !== 2 && state !== 3) return false;
    // The Search executor transport probe remains read-only, but Store Search
    // now opens its own KFC view. Never route a Store icon to system Search.
    legacySearchProbeRequested = true;
    return true;
  }
  function captureVerifiedLoader(req, digest) {
    return digest === otaSha256 && captureLoader(req, 1);
  }
  function captureVisualLoader(req) { return captureLoader(req, 2); }
  function finishBundle() { /* BGS may observe the OTA entry after RunScript returns. */ }
  function uninstall() {
    stopTimer();
    restoreFactories();
    restoreExports();
    requireStore = null;
    viewIds = null;
    state = 7;
  }
  function status() {
    return {state: state, gateMode: gateMode, captures: captures,
      decorated: decorated, routedSearch: routedSearch,
      searchSubmissions: searchSubmissions,
      routedWishlist: routedWishlist, routedCart: routedCart,
      delegated: delegated, routeFailures: routeFailures, errors: errors,
      legacySearchProbeRequested: legacySearchProbeRequested};
  }

  root[slot] = {arm: arm, armVisualOnly: armVisualOnly,
    enableNativeSearchProbe: enableNativeSearchProbe,
    captureVerifiedLoader: captureVerifiedLoader,
    captureVisualLoader: captureVisualLoader,
    finishBundle: finishBundle, submitSearchQuery: submitSearchQuery,
    uninstall: uninstall, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
