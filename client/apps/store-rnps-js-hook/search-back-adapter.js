/* Opt-in Back handling for KFC Search results in the original Store.
 * The stock StandaloneView exits the app on Circle. This adapter changes
 * only a verified KFC result route with Main at the stack root and the
 * matching StandaloneView at the top.
 * Evaluation is inert; the ShellUI Store gate must arm and capture it. */
(function (root) {
  'use strict';
  var slot = '__kfcStoreSearchBackAdapterV1';
  if (!root || root[slot]) return;
  var resultLink = /^EMS_VIEW:4b464353-5253-8000-8006-[0-9a-f]{12}$/i;
  var accountLink = /^EMS_(?:VIEW|CATEGORY):([0-9a-f]{8}-[0-9a-f]{4}-8[0-9a-f]{3}-8[0-9a-f]00-)(4b46434c4f47|4b46434c5047|4b46434c4143|4b46434c4156|4b46434c5057|4b46434c5355|4b4643525047|4b4643525056|4b4643524143|4b4643524156|4b4643525057|4b4643524346|4b4643525355|4b46434f5056|4b46434f5047|4b46434f4143|4b46434f4156)$/i;
  var state = 0; // 0 idle, 1 armed, 2 captured, 3 decorated, 4 missed, 5 stopped
  var requireStore = null, table = null, priorFactory = null, factoryShim = null;
  var exportObject = null, priorComponent = null, wrappedComponent = null;
  var seen = 0, eligible = 0, handled = 0, delegated = 0, errors = 0;
  function bump(n) { return n < 65535 ? n + 1 : n; }
  function emitStatus() {
    try {
      if (root.console && typeof root.console.log === 'function')
        root.console.log('kfcsback1|' + state + '|' + eligible + '|' +
          handled + '|' + delegated + '|' + errors);
    } catch (_) {}
  }
  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function stackMatches(navigation, link) {
    try {
      if (!navigation || typeof navigation.goBack !== 'function' ||
          typeof navigation.getParam !== 'function' ||
          navigation.getParam('link') !== link) return false;
      var exported = requireStore(86);
      var service = exported && exported.NavigationService;
      var ref = service && service.navigatorRef &&
        service.navigatorRef.current;
      var nav = ref && ref.state && ref.state.nav;
      var routes = nav && nav.routes;
      if (!Array.isArray(routes) || routes.length < 2 || routes.length > 4 ||
          nav.index !== routes.length - 1 ||
          !routes[0] || routes[0].routeName !== 'Main') return false;
      var top = routes[routes.length - 1];
      if (!top || top.routeName !== 'StandaloneView' ||
          !top.params || top.params.link !== link ||
          !navigation.state ||
          navigation.state.key !== top.key) return false;
      if (typeof service.getCurrentRoute === 'function' &&
          service.getCurrentRoute() !== top) return false;
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function accountBackCount(navigation, link) {
    try {
      if (root.__kfcStoreNativeLoginArmedV1 !== true ||
          !navigation || typeof navigation.getParam !== 'function' ||
          navigation.getParam('link') !== link) return 0;
      var match = accountLink.exec(link);
      if (!match) return 0;
      var prefix = match[1];
      var detail = prefix + '4b4643444554';
      var full = root.KfcFullOverlay;
      if (!full || typeof full.accountFormViewForDetail !== 'function' ||
          !full.accountFormViewForDetail(detail, 'sign_in')) return 0;
      var exported = requireStore(86);
      var service = exported && exported.NavigationService;
      var ref = service && service.navigatorRef && service.navigatorRef.current;
      var nav = ref && ref.state && ref.state.nav;
      var routes = nav && nav.routes;
      var activeIndex = nav && nav.index;
      if (!Array.isArray(routes) || routes.length < 2 || routes.length > 64 ||
          typeof activeIndex !== 'number' ||
          Math.floor(activeIndex) !== activeIndex || activeIndex < 1 ||
          activeIndex >= routes.length) return 0;
      var top = routes[activeIndex];
      if (!top || top.routeName !== 'StandaloneView' || !top.params ||
          top.params.link !== link || !navigation.state ||
          navigation.state.key !== top.key ||
          (typeof service.getCurrentRoute === 'function' &&
           service.getCurrentRoute() !== top)) return 0;
      var index = activeIndex - 1;
      while (index >= 0 && routes[index] &&
             routes[index].routeName === 'StandaloneView' &&
             routes[index].params &&
             accountLink.test(routes[index].params.link || '') &&
             accountLink.exec(routes[index].params.link)[1] === prefix) --index;
      if (index < 0 || !routes[index] ||
          routes[index].routeName !== 'StandaloneView' ||
          !routes[index].params)
        return 0;
      var originLink = routes[index].params.link;
      var utility = typeof full.utilityViewIds === 'function' &&
        typeof full.hasCommittedUtilityViews === 'function' &&
        full.hasCommittedUtilityViews() ? full.utilityViewIds() : null;
      if (originLink !== 'EMS_VIEW:' + detail &&
          (!utility || originLink !== 'EMS_VIEW:' + utility.wishlist))
        return 0;
      return activeIndex - index;
    } catch (_) { errors = bump(errors); return 0; }
  }
  function decorate(exports) {
    var descriptor = exports && Object.getOwnPropertyDescriptor(exports,
      'default');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') return false;
    var prior = descriptor.value;
    var next = function (props) {
      var element = Reflect.apply(prior, this, arguments);
      ++seen;
      try {
        var navigation = props && props.navigation;
        var link = navigation && typeof navigation.getParam === 'function' ?
          navigation.getParam('link') : '';
        var accountCount = accountBackCount(navigation, link);
        if ((!resultLink.test(link) && !accountCount) ||
            !element || !element.props ||
            typeof element.props.onBackKeyDown !== 'function') return element;
        var reactExport = requireStore(2);
        var react = reactExport && (reactExport.default || reactExport);
        if (!react || typeof react.cloneElement !== 'function') return element;
        var stockBack = element.props.onBackKeyDown;
        eligible = bump(eligible);
        if (eligible === 1 || eligible % 16 === 0) emitStatus();
        var used = false;
        return react.cloneElement(element, {onBackKeyDown: function () {
          if (used) return true;
          var accountPages = accountBackCount(navigation, link);
          if (stackMatches(navigation, link) || accountPages) {
            try {
              used = true;
              if (accountPages > 1) {
                var actionExport = requireStore(486);
                var actions = actionExport && actionExport.NavigationActions;
                var exported = requireStore(86);
                var service = exported && exported.NavigationService;
                var ref = service && service.navigatorRef &&
                  service.navigatorRef.current;
                if (!actions || typeof actions.pop !== 'function' ||
                    !ref || typeof ref.dispatch !== 'function')
                  throw new Error('account-pop-unavailable');
                if (ref.dispatch(actions.pop({n: accountPages,
                    immediate: true})) === false)
                  throw new Error('account-pop-rejected');
              } else navigation.goBack();
              if (accountPages) {
                var observer = root.__kfcStoreLoginActionObserverV1;
                if (observer && typeof observer.cancelFormFromBack ===
                    'function') observer.cancelFormFromBack(link);
              }
              handled = bump(handled);
              emitStatus();
              return true;
            } catch (_) { used = false; errors = bump(errors); }
          }
          delegated = bump(delegated);
          emitStatus();
          return Reflect.apply(stockBack, this, arguments);
        }});
      } catch (_) { errors = bump(errors); return element; }
    };
    try {
      exports.default = next;
      if (exports.default !== next) return false;
      exportObject = exports;
      priorComponent = prior;
      wrappedComponent = next;
      state = 3;
      emitStatus();
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function armVisualOnly() {
    if (state !== 0 || !root.Reflect ||
        typeof root.Reflect.apply !== 'function' ||
        !root.__kfcStoreFetchAdapterV1 ||
        !root.__kfcStoreBgsAdapterV1 || !root.KfcFullOverlay) return false;
    state = 1;
    emitStatus();
    return true;
  }
  function captureVisualLoader(req) {
    if (state !== 1 || typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[1533] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606) return false;
    requireStore = req;
    table = req.m;
    state = 2;
    emitStatus();
    if (own(req.c, 1533)) {
      if (!req.c[1533] || req.c[1533].i !== 1533 ||
          !decorate(req.c[1533].exports)) {
        state = 4;
        emitStatus();
      }
      return state === 3;
    }
    priorFactory = table[1533];
    factoryShim = function (module, exports, innerRequire) {
      if (table[1533] === factoryShim) table[1533] = priorFactory;
      var value = Reflect.apply(priorFactory, this,
        [module, exports, innerRequire]);
      if (state === 2 && !decorate(module && module.exports)) {
        state = 4;
        emitStatus();
      }
      return value;
    };
    try {
      table[1533] = factoryShim;
      return table[1533] === factoryShim;
    } catch (_) { errors = bump(errors); state = 4; emitStatus(); return false; }
  }
  function finishBundle() {
    if (state === 1) { state = 4; emitStatus(); }
  }
  function uninstall() {
    if (table && factoryShim && table[1533] === factoryShim)
      try { table[1533] = priorFactory; } catch (_) { errors = bump(errors); }
    if (exportObject && exportObject.default === wrappedComponent)
      try { exportObject.default = priorComponent; }
      catch (_) { errors = bump(errors); }
    state = 5;
    emitStatus();
  }
  function status() {
    return {state: state, seen: seen, eligible: eligible, handled: handled,
      delegated: delegated, errors: errors};
  }
  root[slot] = {armVisualOnly: armVisualOnly,
    captureVisualLoader: captureVisualLoader, finishBundle: finishBundle,
    uninstall: uninstall, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
