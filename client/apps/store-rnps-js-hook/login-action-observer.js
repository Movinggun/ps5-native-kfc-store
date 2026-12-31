/* Login-only Store action observer. No credentials or pairing token enter JS.
 * Installed only by the opt-in native-login payload. The live sign-in route
 * uses an exact product-derived EMS_CATEGORY fetch to emit a bounded nonce
 * marker for ShellUI. The older #524 EMS_VIEW fallback remains inert when
 * that action module is not imported by the Store renderer. */
(function (root) {
  'use strict';
  var slot = '__kfcStoreLoginActionObserverV1';
  if (!root || root[slot]) return;
  var marker = '4b464353-4947-8000-8005-4b4643534947';
  var detailPattern = /^([0-9a-f]{8})-([0-9a-f]{4})-8([0-9a-f]{3})-8([0-9a-f])00-4b4643444554$/;
  var productPattern = /^KF0000-KFCB00000_00-[0-9A-F]{16}$/;
  var noncePattern = /^[0-9a-f]{32}$/;
  // #524 emits the short URL. Store deep links may include localizedKey.
  var accountCategoryUrl = /^psgamestore:browse\?categoryId=([0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12})(?:&localizedKey=[^&]{0,80})?&context=elysion$/i;
  var state = 'idle', nonce = '', sequence = 0;
  var table = null, storeRequire = null, priorFactory = null, factoryShim = null;
  var exportsObject = null, priorExecute = null, executeShim = null;
  var currentDetail = '', presses = 0, rejected = 0, errors = 0;
  var categoryRequests = 0, categoryEmits = 0, categoryFired = false;
  var firedAccountState = '', firedCategory = '', firedKind = '', firedAt = 0;
  var categoryDiagnosticSequence = 0;
  var statusNonce = '', statusTimer = null, statusInFlight = false;
  var statusGeneration = 0;
  var statusRequestId = 0, statusWatchdog = null;
  var statusController = null, statusStranded = 0, statusTimeouts = 0;
  var statusRevision = -1, statusPolls = 0;
  var accountCacheDirty = false;
  var formTarget = '', formMode = '', formKind = '', formBaseRevision = -1;
  var formEditingSeen = false, formRouteReady = true;
  // The keyboard's Go/X input can reach a newly mounted form after IME close.
  // Give that transition time to settle before accepting another field link.
  var fieldQuietUntil = 0, fieldQuietRevision = -1;
  var routeDiagnosticSequence = 0, routeShapeSequence = 0;
  var systemRouteSequence = 0;
  var statusFetchAttempts = 0;
  var statusResponses = 0, statusFailures = 0;
  var installArmResponses = 0, installArmAccepted = 0;
  var installArmRejected = 0, installArmReplayOutcome = 9;
  var installArmReplayAttempts = 0;
  var routeAttempts = 0, routeSuccesses = 0, routeMissingRequire = 0;
  var routeStackMisses = 0;
  var systemNavigatorRef = null;
  var systemRefAttempted = false, systemCaptureStage = 0;
  var systemDispatchOwner = null, systemPriorDispatch = null;
  var systemDispatchShim = null, systemDispatchWasOwn = false;
  var accountRouteRefreshDepth = 0;
  var openUrlModule = null, priorOpenUrl = null, openUrlShim = null;
  var linkingModule = null, priorLinkingOpenUrl = null;
  var linkingOpenUrlShim = null;
  var linkingOpenUrlWasOwn = false;
  var priorLinkingFactory = null, linkingFactoryShim = null;
  var openUrlShape = 0, openUrlHandled = 0, openUrlDelegated = 0;
  var openUrlDiagnosticSequence = 0;

  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function bump(value) { return value < 65535 ? value + 1 : value; }
  function hex8(value) { return ('00000000' + (value >>> 0).toString(16)).slice(-8); }
  function hex4(value) { return ('0000' + (value >>> 0).toString(16)).slice(-4); }
  function productForDetail(view) {
    var parts = typeof view === 'string' ? detailPattern.exec(view) : null;
    if (!parts) return '';
    var product = 'KF0000-KFCB00000_00-' +
      (parts[1] + parts[2] + parts[3] + parts[4]).toUpperCase();
    var adapter = root.__kfcStoreFetchAdapterV1;
    return adapter && typeof adapter.syntheticDetailViewId === 'function' &&
      adapter.syntheticDetailViewId(product) === view ? product : '';
  }
  function knownDetail(view) {
    return productForDetail(view) ? view : '';
  }
  function linkText(link) {
    if (typeof link === 'string') return link;
    if (link && typeof link === 'object' &&
        (link.type === 'EMS_VIEW' || link.type === 'EMS_CATEGORY') &&
        typeof link.id === 'string' && link.id.length === 36)
      return link.type + ':' + link.id;
    return '';
  }
  function accountRoute(link, prefix) {
    link = linkText(link);
    var suffix = link.slice(9);
    if (link.indexOf('EMS_VIEW:') !== 0 &&
        link.indexOf('EMS_CATEGORY:') !== 0) return false;
    if (link.indexOf('EMS_CATEGORY:') === 0) suffix = link.slice(13);
    if (suffix.slice(0, 24) !== prefix) return false;
    var role = suffix.slice(24);
    return ['4b46434c4f47', '4b46434c5047', '4b4643525047',
      '4b4643525056', '4b46434f5056', '4b46434f5047',
      '4b46434c4143', '4b46434c4156', '4b46434c5057',
      '4b46434c5355', '4b4643524143', '4b4643524156',
      '4b4643525057', '4b4643524346', '4b4643525355',
      '4b46434f4143', '4b46434f4156'].indexOf(role) !== -1;
  }
  function actionRoute(link, prefix, kind) {
    link = linkText(link);
    var role = {
      sign_in: '4b46434c4143', sign_in_password: '4b46434c5057',
      sign_in_submit: '4b46434c5355',
      register_account: '4b4643524143',
      register_password: '4b4643525057',
      register_confirm: '4b4643524346',
      register_submit: '4b4643525355',
      sign_out: '4b46434f4143'
    }[kind];
    if (!role) return false;
    // The category action resolves through defaultView before navigation. RNPS
    // may retain either the selected category link or its exact action view.
    var viewRole = kind === 'sign_out' ? '4b46434f4156' :
      kind.slice(0, 8) === 'register' ?
        '4b4643524156' : '4b46434c4156';
    return link === 'EMS_CATEGORY:' + prefix + role ||
      link === 'EMS_VIEW:' + prefix + viewRole;
  }
  function formRoute(link, prefix, mode, target) {
    link = linkText(link);
    var pageRole = mode === 'register' ? '4b4643525047' :
      mode === 'sign_in' ? '4b46434c4f47' :
      mode === 'sign_out' ? '4b46434f5056' : '';
    return !!pageRole && (link === 'EMS_VIEW:' + target ||
      link === 'EMS_CATEGORY:' + prefix + pageRole);
  }
  function sameActiveRoute(left, right) {
    return left === right || !!(left && right &&
      typeof left.key === 'string' && left.key.length > 0 &&
      left.key === right.key && left.routeName === right.routeName &&
      left.params && right.params &&
      linkText(left.params.link) === linkText(right.params.link));
  }
  function accountStack(service, target) {
    var ref = service.navigatorRef.current;
    var nav = ref && ref.state && ref.state.nav;
    var routes = nav && nav.routes;
    var activeIndex = nav && nav.index;
    if (!Array.isArray(routes) || routes.length < 2 || routes.length > 64 ||
        typeof activeIndex !== 'number' ||
        Math.floor(activeIndex) !== activeIndex || activeIndex < 1 ||
        activeIndex >= routes.length ||
        !knownDetail(currentDetail) ||
        target.slice(0, 24) !== currentDetail.slice(0, 24)) return null;
    var prefix = currentDetail.slice(0, 24);
    var top = routes[activeIndex];
    if (!top || top.routeName !== 'StandaloneView' || !top.params ||
        !actionRoute(top.params.link, prefix, formKind) ||
        (typeof service.getCurrentRoute === 'function' &&
         !sameActiveRoute(service.getCurrentRoute(), top))) return null;
    var detailIndex = activeIndex - 1;
    while (detailIndex >= 0 && routes[detailIndex] &&
           routes[detailIndex].routeName === 'StandaloneView' &&
           routes[detailIndex].params &&
           accountRoute(routes[detailIndex].params.link, prefix))
      --detailIndex;
    if (detailIndex < 0 || !routes[detailIndex] ||
        routes[detailIndex].routeName !== 'StandaloneView' ||
        !routes[detailIndex].params) return null;
    var originLink = routes[detailIndex].params.link;
    var full = root.KfcFullOverlay;
    var utility = full && typeof full.utilityViewIds === 'function' &&
      typeof full.hasCommittedUtilityViews === 'function' &&
      full.hasCommittedUtilityViews() ? full.utilityViewIds() : null;
    if (linkText(originLink) !== 'EMS_VIEW:' + currentDetail &&
        (!utility || linkText(originLink) !== 'EMS_VIEW:' + utility.wishlist))
      return null;
    return {ref: ref, count: activeIndex - detailIndex,
      originLink: linkText(originLink)};
  }
  function routeShape(service, target) {
    var ref = service && service.navigatorRef && service.navigatorRef.current;
    var nav = ref && ref.state && ref.state.nav;
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    var validRoutes = Array.isArray(routes) && routes.length <= 64;
    var validIndex = validRoutes && typeof index === 'number' &&
      Math.floor(index) === index && index >= 0 && index < routes.length;
    var top = validIndex ? routes[index] : null;
    var current = typeof service.getCurrentRoute === 'function' ?
      service.getCurrentRoute() : null;
    var prefix = currentDetail.slice(0, 24);
    var verifiedScreen = function (item) {
      return item && item.routeName === 'StandaloneView' && item.params &&
        (actionRoute(item.params.link, prefix, formKind) ||
         formRoute(item.params.link, prefix, formMode, target));
    };
    var active = current || top;
    var link = linkText(active && active.params && active.params.link);
    var topRole = 0;
    if (active) {
      if (active.routeName !== 'StandaloneView') topRole = 7;
      else if (actionRoute(link, prefix, formKind))
        topRole = link.indexOf('EMS_CATEGORY:') === 0 ? 1 : 2;
      else if (accountRoute(link, prefix)) topRole = 3;
      else if (link === 'EMS_VIEW:' + currentDetail) topRole = 4;
      else {
        var full = root.KfcFullOverlay;
        var utility = full && typeof full.utilityViewIds === 'function' &&
          typeof full.hasCommittedUtilityViews === 'function' &&
          full.hasCommittedUtilityViews() ? full.utilityViewIds() : null;
        topRole = utility && link === 'EMS_VIEW:' + utility.wishlist ? 5 : 6;
      }
    }
    var result = {ref: ref, routes: routes, index: index,
      depth: validRoutes ? routes.length : 65535,
      active: validIndex ? index : 65535,
      topRole: topRole, safe: false, reason: 0};
    if (!knownDetail(currentDetail) || !target ||
        target.slice(0, 24) !== prefix) result.reason = 3;
    else if (!ref || !nav || !Array.isArray(routes)) result.reason = 1;
    else if (!validRoutes || !validIndex) result.reason = 2;
    else if (!verifiedScreen(top))
      result.reason = 4;
    else if (current && !verifiedScreen(current))
      result.reason = 4;
    else if (current && !sameActiveRoute(current, top)) result.reason = 5;
    else if (formRoute(top.params.link, prefix, formMode, target))
      result.reason = 4;
    // A verified current action or form permits pruning only the contiguous
    // same-product account tail. Unknown routes remain untouched.
    result.safe = result.reason === 0 ||
      (result.reason === 4 && validIndex &&
       top && top.params &&
       formRoute(top.params.link, prefix, formMode, target) &&
       (!current || sameActiveRoute(current, top)));
    if (result.safe && validIndex) {
      // Do not expose a different product's detail beneath the refreshed form.
      for (var i = index - 1; i >= 0; --i) {
        var item = routes[i];
        var itemLink = linkText(item && item.params && item.params.link);
        if (typeof itemLink === 'string' &&
            itemLink.indexOf('EMS_VIEW:') === 0 &&
            detailPattern.test(itemLink.slice(9)) &&
            itemLink !== 'EMS_VIEW:' + currentDetail) {
          result.safe = false;
          result.reason = 6;
          break;
        }
      }
    }
    return result;
  }
  function accountTail(shape) {
    if (!shape || !shape.safe || !Array.isArray(shape.routes) ||
        shape.active === 65535) return null;
    var prefix = currentDetail.slice(0, 24);
    var index = shape.active;
    var count = 0;
    while (index >= 0) {
      var item = shape.routes[index];
      var link = item && item.params && item.params.link;
      if (!item || item.routeName !== 'StandaloneView' ||
          !accountRoute(link, prefix)) break;
      --index;
      ++count;
    }
    // Pop only account routes belonging to this product. A preceding unknown
    // route is never removed by this fallback.
    return count > 0 && index >= 0 && count <= 63 ?
      {ref: shape.ref, count: count, prior: shape.routes[index]} : null;
  }
  function fallbackOrigin(prior) {
    var detailLink = 'EMS_VIEW:' + currentDetail;
    var full = root.KfcFullOverlay;
    var utility = full && typeof full.utilityViewIds === 'function' &&
      typeof full.hasCommittedUtilityViews === 'function' &&
      full.hasCommittedUtilityViews() ? full.utilityViewIds() : null;
    var wishlistLink = utility && 'EMS_VIEW:' + utility.wishlist;
    var link = linkText(prior && prior.routeName === 'StandaloneView' &&
      prior.params && prior.params.link);
    return link === detailLink || link === wishlistLink ? link : null;
  }
  function replaceVerifiedRoot(shape, target, complete, actions) {
    if (!shape || !shape.safe || shape.depth !== 1 || shape.active !== 0 ||
        !shape.ref || !Array.isArray(shape.routes)) return null;
    var top = shape.routes[0];
    var rawLink = top && top.params && top.params.link;
    var prefix = currentDetail.slice(0, 24);
    if (!top || top.routeName !== 'StandaloneView' ||
        typeof top.key !== 'string' || !top.key || top.key.length > 100 ||
        !rawLink || typeof rawLink !== 'object' || Array.isArray(rawLink) ||
        typeof rawLink.id !== 'string' ||
        (rawLink.type !== 'EMS_CATEGORY' && rawLink.type !== 'EMS_VIEW') ||
        !(actionRoute(rawLink, prefix, formKind) ||
          formRoute(rawLink, prefix, formMode, target))) return null;
    var replace = actions && actions.NavigationActions &&
      actions.NavigationActions.replace;
    if (typeof replace !== 'function') return null;
    var params = {link: 'EMS_VIEW:' + (complete ? currentDetail : target),
      isInternalDeeplink: true};
    if (top.params.exitOnBack === true) params.exitOnBack = true;
    var operation = Reflect.apply(replace, actions.NavigationActions,
      [{key: top.key, routeName: 'StandaloneView', params: params,
        immediate: true}]);
    return Reflect.apply(shape.ref.dispatch, shape.ref, [operation]) !== false;
  }
  function remountVerifiedOrigin(ref, link, actions) {
    var nav = ref && ref.state && ref.state.nav;
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    var top = Array.isArray(routes) && typeof index === 'number' &&
      index >= 0 && index < routes.length ? routes[index] : null;
    var replace = actions && actions.NavigationActions &&
      actions.NavigationActions.replace;
    if (!top || top.routeName !== 'StandaloneView' || !top.params ||
        linkText(top.params.link) !== link ||
        typeof top.key !== 'string' || !top.key || top.key.length > 100 ||
        typeof replace !== 'function') return false;
    var params = {link: link, isInternalDeeplink: true};
    if (top.params.exitOnBack === true) params.exitOnBack = true;
    var operation = Reflect.apply(replace, actions.NavigationActions,
      [{key: top.key, routeName: 'StandaloneView', params: params,
        immediate: true}]);
    return Reflect.apply(ref.dispatch, ref, [operation]) !== false;
  }
  function replaceOtaAccountTop(ref, expectedKey, expectedLink,
                                targetLink, actions) {
    var nav = ref && ref.state && ref.state.nav;
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    var top = Array.isArray(routes) && typeof index === 'number' &&
      Math.floor(index) === index && index === routes.length - 1 ?
      routes[index] : null;
    var replace = actions && actions.NavigationActions &&
      actions.NavigationActions.replace;
    if (!top || top.routeName !== 'StandaloneView' || !top.params ||
        top.key !== expectedKey ||
        linkText(top.params.link) !== expectedLink ||
        typeof replace !== 'function') return false;
    var params = {link: targetLink, isInternalDeeplink: true};
    if (top.params.exitOnBack === true) params.exitOnBack = true;
    var operation = Reflect.apply(replace, actions.NavigationActions,
      [{key: top.key, routeName: 'StandaloneView', params: params,
        immediate: true}]);
    return Reflect.apply(ref.dispatch, ref, [operation]) !== false;
  }
  function ownValue(object, key) {
    if (!object || (typeof object !== 'object' &&
        typeof object !== 'function')) return null;
    var descriptor = Object.getOwnPropertyDescriptor(object, key);
    return descriptor && own(descriptor, 'value') ? descriptor.value : null;
  }
  function systemRef() {
    if (systemNavigatorRef) return systemNavigatorRef;
    if (systemRefAttempted) return null;
    systemRefAttempted = true;
    var application = ownValue(root, 'application');
    var app = ownValue(application, 'default');
    if (typeof app !== 'function') { systemCaptureStage = 1; return null; }
    // Captured system #639 App is hook-free. The fourth child is Navigator,
    // whose ref is the private #1501 singleton used by Store action pages.
    var element = Reflect.apply(app, undefined, []);
    for (var i = 0; i < 4; ++i) {
      var props = ownValue(element, 'props');
      element = ownValue(props, 'children');
      if (!element) { systemCaptureStage = 2; return null; }
    }
    var ref = ownValue(element, 'ref');
    if (!ref || typeof ref !== 'object' || !own(ref, 'current')) {
      systemCaptureStage = 3; return null;
    }
    systemNavigatorRef = ref;
    systemCaptureStage = 4;
    return ref;
  }
  function systemDispatch(ref, action) {
    var current = ref && ref.current;
    return current && typeof current.dispatch === 'function' &&
      Reflect.apply(current.dispatch, current, [action]) !== false;
  }
  function systemNav(ref) {
    var current = ref && ref.current;
    // Captured Navigator commits _navState before its asynchronous setState.
    // Reading state.nav immediately after POP can still return the old top.
    return current && (current._navState ||
      (current.state && current.state.nav));
  }
  function systemActive(ref) {
    var nav = systemNav(ref);
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    return Array.isArray(routes) && routes.length >= 1 &&
      routes.length <= 64 && typeof index === 'number' &&
      Math.floor(index) === index && index >= 0 &&
      index === routes.length - 1 &&
      routes[index] && routes[index].routeName === 'StandaloneView' &&
      typeof routes[index].key === 'string' &&
      routes[index].key.length > 0 && routes[index].key.length <= 100 ?
      routes[index] : null;
  }
  function restoreSystemBackObserver() {
    var owner = systemDispatchOwner;
    if (owner && owner.dispatch === systemDispatchShim) {
      try {
        if (systemDispatchWasOwn) owner.dispatch = systemPriorDispatch;
        else delete owner.dispatch;
      } catch (_) { errors = bump(errors); }
    }
    systemDispatchOwner = systemPriorDispatch = systemDispatchShim = null;
    systemDispatchWasOwn = false;
  }
  function systemAccountBackCount(ref, top) {
    if (!top || !knownDetail(currentDetail)) return 0;
    var nav = systemNav(ref);
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    if (!Array.isArray(routes) || routes.length < 2 ||
        routes.length > 64 || index !== routes.length - 1) return 0;
    var prefix = currentDetail.slice(0, 24);
    if (routes[index] !== top ||
        !accountRoute(top.params && top.params.link, prefix)) return 0;
    var originIndex = index;
    while (originIndex >= 0) {
      var route = routes[originIndex];
      if (!route || route.routeName !== 'StandaloneView' ||
          !route.params || !accountRoute(route.params.link, prefix)) break;
      if (typeof route.key !== 'string' || !route.key ||
          route.key.length > 100) return 0;
      --originIndex;
    }
    if (originIndex < 0) return 0;
    var origin = routes[originIndex];
    var main = origin && origin.routeName === 'Main' &&
      typeof origin.key === 'string' && !!origin.key &&
      origin.key.length <= 100 && originIndex === 0;
    if (!main && !fallbackOrigin(origin)) return 0;
    return index - originIndex;
  }
  function installSystemBackObserver() {
    var ref = systemRef();
    var owner = ref && ref.current;
    if (!owner || typeof owner.dispatch !== 'function') return false;
    if (owner === systemDispatchOwner && owner.dispatch === systemDispatchShim)
      return true;
    if (systemDispatchOwner) restoreSystemBackObserver();
    var descriptor = Object.getOwnPropertyDescriptor(owner, 'dispatch');
    if (descriptor && (!own(descriptor, 'value') ||
        descriptor.writable !== true)) return false;
    var prior = owner.dispatch;
    var shim = function (action) {
      var back = action && typeof action === 'object' &&
        (action.type === 'Navigation/BACK' ||
         action.type === 'Navigation/POP');
      var top = back && !accountRouteRefreshDepth ? systemActive(ref) : null;
      var link = linkText(top && top.params && top.params.link);
      var verified = !!(top && knownDetail(currentDetail) &&
        accountRoute(link, currentDetail.slice(0, 24)));
      if (verified && action.type === 'Navigation/BACK') {
        var accountPages = systemAccountBackCount(ref, top);
        if (accountPages > 1) {
          var collapsed = Reflect.apply(prior, this,
            [{type: 'Navigation/POP', n: accountPages,
              immediate: true}]);
          if (collapsed !== false) {
            cancelFormFromBack(link);
            return collapsed;
          }
        }
      }
      var result = Reflect.apply(prior, this, arguments);
      if (verified && result !== false) {
        var next = systemActive(ref);
        var nextLink = linkText(next && next.params && next.params.link);
        if (action.type === 'Navigation/BACK' ||
            !accountRoute(nextLink, currentDetail.slice(0, 24)))
          cancelFormFromBack(link);
      }
      return result;
    };
    try {
      owner.dispatch = shim;
      if (owner.dispatch !== shim) return false;
      systemDispatchOwner = owner;
      systemPriorDispatch = prior;
      systemDispatchShim = shim;
      systemDispatchWasOwn = !!descriptor;
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function systemNeutralMain(ref) {
    var nav = systemNav(ref);
    var routes = nav && nav.routes;
    var main = Array.isArray(routes) && routes.length === 1 &&
      nav.index === 0 ? routes[0] : null;
    return !!(main && main.routeName === 'Main' &&
      typeof main.key === 'string' && main.key &&
      main.key.length <= 100);
  }
  function emitSystemRoute(stage, ref, target) {
    if (!nonce || systemRouteSequence >= 32 || !root.console ||
        typeof root.console.warn !== 'function') return;
    var nav = systemNav(ref);
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    var depth = Array.isArray(routes) && routes.length <= 65535 ?
      routes.length : 65535;
    var active = Array.isArray(routes) && typeof index === 'number' &&
      Math.floor(index) === index && index >= 0 && index < routes.length ?
      index : 65535;
    var top = active !== 65535 ? routes[active] : null;
    var link = linkText(top && top.params && top.params.link);
    var prefix = currentDetail.slice(0, 24);
    var role = 0;
    if (top) {
      if (top.routeName !== 'StandaloneView') role = 7;
      else if (actionRoute(link, prefix, formKind))
        role = link.indexOf('EMS_CATEGORY:') === 0 ? 1 : 2;
      else if (link === 'EMS_VIEW:' + target) role = 3;
      else if (link === 'EMS_VIEW:' + currentDetail) role = 4;
      else {
        var full = root.KfcFullOverlay;
        var utility = full && typeof full.utilityViewIds === 'function' &&
          typeof full.hasCommittedUtilityViews === 'function' &&
          full.hasCommittedUtilityViews() ? full.utilityViewIds() : null;
        role = utility && link === 'EMS_VIEW:' + utility.wishlist ? 5 : 6;
      }
    }
    var next = systemRouteSequence + 1;
    try {
      root.console.warn('kfcln1|' + nonce + '|' + hex8(next) + '|' +
        hex4(stage) + '|' + hex4(depth) + '|' + hex4(active) + '|' +
        hex4(role));
      systemRouteSequence = next;
    } catch (_) { errors = bump(errors); }
  }
  function systemReplace(ref, expectedLink, targetLink, expectedKey) {
    var top = systemActive(ref);
    if (!top || !top.params ||
        linkText(top.params.link) !== expectedLink ||
        (expectedKey && top.key !== expectedKey)) return false;
    var params = {link: targetLink, isInternalDeeplink: true};
    if (top.params.exitOnBack === true) params.exitOnBack = true;
    return systemDispatch(ref, {type: 'Navigation/REPLACE',
      key: top.key, routeName: 'StandaloneView', params: params,
      immediate: true});
  }
  function mountedAccountRoute(detailId, mode, formId,
                               allowDetail, allowOtherForm) {
    var prefix = detailId.slice(0, 24);
    var full = root.KfcFullOverlay;
    var otherMode = mode === 'sign_in' ? 'register' :
      mode === 'register' ? 'sign_in' : '';
    var otherForm = allowOtherForm && otherMode && full &&
      typeof full.accountFormViewForDetail === 'function' ?
      full.accountFormViewForDetail(detailId, otherMode) : '';
    var matches = function (link) {
      return (allowDetail && link === 'EMS_VIEW:' + detailId) ||
        formRoute(link, prefix, mode, formId) ||
        (otherForm && formRoute(link, prefix, otherMode, otherForm));
    };
    var ref = systemRef();
    if (ref && ref.current && !systemNeutralMain(ref)) {
      var top = systemActive(ref);
      var systemLink = linkText(top && top.params && top.params.link);
      return top && top.params && matches(systemLink) ?
        {kind: 'system', ref: ref, top: top, link: systemLink} : null;
    }
    if (!storeRequire) return null;
    try {
      var navigation = storeRequire(86);
      var service = navigation && navigation.NavigationService;
      var current = service && service.navigatorRef &&
        service.navigatorRef.current;
      var nav = current && current.state && current.state.nav;
      var routes = nav && nav.routes;
      var index = nav && nav.index;
      if (!current || !Array.isArray(routes) || routes.length < 1 ||
          routes.length > 64 || typeof index !== 'number' ||
          Math.floor(index) !== index || index !== routes.length - 1 ||
          typeof current.dispatch !== 'function' ||
          typeof service.getCurrentRoute !== 'function') return null;
      var otaTop = routes[index];
      var otaLink = linkText(otaTop && otaTop.params && otaTop.params.link);
      if (!otaTop || otaTop.routeName !== 'StandaloneView' ||
          typeof otaTop.key !== 'string' || !otaTop.key ||
          otaTop.key.length > 100 || !matches(otaLink) ||
          !sameActiveRoute(service.getCurrentRoute(), otaTop)) return null;
      return {kind: 'ota', service: service, ref: current,
        top: otaTop, link: otaLink};
    } catch (_) { errors = bump(errors); return null; }
  }
  function navigateAccountForm(mounted, target) {
    var destination = 'EMS_VIEW:' + target;
    if (mounted.kind === 'system') {
      var before = systemNav(mounted.ref);
      var replace = accountRoute(mounted.link, target.slice(0, 24));
      var action = replace ?
        {type: 'Navigation/REPLACE', key: mounted.top.key,
          routeName: 'StandaloneView',
          params: {link: destination, isInternalDeeplink: true},
          immediate: true} :
        {type: 'Navigation/NAVIGATE', routeName: 'StandaloneView',
          params: {link: destination, isInternalDeeplink: true}};
      if (!systemDispatch(mounted.ref, action)) return false;
      var after = systemNav(mounted.ref);
      var top = systemActive(mounted.ref);
      if (after === before || !top || !top.params ||
          linkText(top.params.link) !== destination) {
        // The accepted dispatch may commit asynchronously. Never open a
        // second executor after it, even if its state is not yet visible.
        errors = bump(errors);
      }
      return true;
    }
    if (mounted.kind !== 'ota') return false;
    try {
      var service = mounted.service;
      var replaceOta = accountRoute(mounted.link, target.slice(0, 24));
      var method = replaceOta ? service.replace : service.navigate;
      if (typeof method !== 'function') return false;
      return Reflect.apply(method, service,
        ['StandaloneView', {link: destination,
          isInternalDeeplink: true}]) !== false;
    } catch (_) { errors = bump(errors); return false; }
  }
  function initialAccountMode(categoryId, detailId, full) {
    var product = productForDetail(detailId);
    if (!product || !full ||
        typeof full.loginCategoryId !== 'function' ||
        typeof full.registerCategoryId !== 'function' ||
        typeof full.signOutCategoryId !== 'function') return '';
    if (full.loginCategoryId(product) === categoryId &&
        typeof full.loginCategoryDetailView === 'function' &&
        full.loginCategoryDetailView(categoryId) === detailId)
      return 'sign_in';
    if (full.registerCategoryId(product) === categoryId)
      return 'register';
    return full.signOutCategoryId(product) === categoryId ?
      'sign_out' : '';
  }
  function nativeAccountEditBusy() {
    var form = root.__kfcStoreNativeFormStateV1;
    return statusRevision >= 0 && form && typeof form === 'object' &&
      !Array.isArray(form) &&
      form.revision === statusRevision &&
      (form.phase === 'editing' || form.phase === 'submitting');
  }
  function accountInputSettling() {
    return fieldQuietUntil > Date.now();
  }
  function isCredentialField(kind) {
    return kind === 'sign_in' || kind === 'sign_in_password' ||
      kind === 'register_account' || kind === 'register_password' ||
      kind === 'register_confirm';
  }
  function accountFieldPending() {
    return !!formTarget && isCredentialField(formKind);
  }
  function interceptAccountOpenUrl(url) {
    if (!nonce || !storeRequire ||
        root.__kfcStoreNativeLoginArmedV1 !== true ||
        typeof url !== 'string' || url.length > 160) return false;
    var match = accountCategoryUrl.exec(url);
    if (!match) return false;
    var categoryId = match[1].toLowerCase();
    var full = root.KfcFullOverlay;
    var adapter = root.__kfcStoreFetchAdapterV1;
    if (!full || typeof full.hasCommittedUtilityViews !== 'function' ||
        !full.hasCommittedUtilityViews() || !adapter ||
        !adapter.status().installed ||
        !adapter.status().detailViewsEnabled ||
        typeof full.accountFormViewForDetail !== 'function') return false;
    var account = root.__kfcStoreAccountStateV1;
    var accountState = account && account.state;
    var kind = typeof full.accountActionCategoryKind === 'function' ?
      full.accountActionCategoryKind(categoryId) : null;
    if (kind) {
      if (kind === 'sign_out' && account && account.consoleId) return 2;
      if (kind === 'sign_out' ? accountState !== 'signed_in' :
          accountState !== 'signed_out' && accountState !== 'pending' &&
          accountState !== 'error') return false;
      // Native IME owns focus until its status leaves editing. Swallow exact
      // account actions during that interval; navigating to another form
      // would leave a route that the native worker necessarily rejects.
      if (nativeAccountEditBusy()) return 2;
      var detailId = typeof full.accountActionCategoryDetailView ===
        'function' ? full.accountActionCategoryDetailView(categoryId) : '';
      if (!knownDetail(detailId)) return false;
      var mode = kind === 'sign_out' ? 'sign_out' :
        kind.indexOf('register') === 0 ? 'register' : 'sign_in';
      var formId = mode === 'sign_out' &&
        typeof full.signOutPageViewId === 'function' ?
        full.signOutPageViewId(productForDetail(detailId)) :
        full.accountFormViewForDetail(detailId, mode);
      if (!formId || formId.slice(0, 24) !== detailId.slice(0, 24))
        return false;
      var form = mountedAccountRoute(detailId, mode, formId, false);
      if (!form) return false;
      if (kind !== 'sign_out' &&
          (accountFieldPending() || accountInputSettling())) return 2;
      if (categoryFired && categoryId === firedCategory &&
          kind === firedKind && accountState === firedAccountState &&
          Date.now() - firedAt <= 2000) return 2;
      return pressFromCategoryFetch(categoryId, detailId, kind, true) ?
        2 : 0;
    }
    // The detail action enters a form in the existing executor when an exact
    // committed KFC detail is mounted. Other Store URLs retain native routing.
    var prefix = categoryId.slice(0, 24);
    var candidate = prefix + '4b4643444554';
    if (!knownDetail(candidate)) return false;
    var initial = initialAccountMode(categoryId, candidate, full);
    if (!initial) return false;
    if (initial === 'sign_out' && account && account.consoleId) return 1;
    if (initial === 'sign_out' ? accountState !== 'signed_in' :
        accountState !== 'signed_out' && accountState !== 'pending' &&
        accountState !== 'error') return false;
    if (nativeAccountEditBusy()) return 1;
    var initialForm = initial === 'sign_out' &&
      typeof full.signOutPageViewId === 'function' ?
      full.signOutPageViewId(productForDetail(candidate)) :
      full.accountFormViewForDetail(candidate, initial);
    if (!initialForm || initialForm.slice(0, 24) !== prefix) return false;
    var mounted = mountedAccountRoute(candidate, initial,
      initialForm, true, true);
    if (!mounted) return false;
    if (accountFieldPending()) return 1;
    currentDetail = candidate;
    return navigateAccountForm(mounted, initialForm) ? 1 : 0;
  }
  function installAccountOpenUrl() {
    if (openUrlModule && openUrlModule.OpenURL === openUrlShim)
      return true;
    try {
      var base = root.base_dll;
      if (typeof base !== 'function') {
        openUrlShape = 1; emitOpenUrlDiagnostic(2); return false;
      }
      var bundle = Reflect.apply(base, root, ['NiSiE5q6']);
      var native = bundle && bundle.NativeModules &&
        bundle.NativeModules.VshNMApplicationLinkingPSModule;
      if (!native) {
        openUrlShape = 2; emitOpenUrlDiagnostic(2); return false;
      }
      var descriptor = Object.getOwnPropertyDescriptor(native, 'OpenURL');
      if (!descriptor || !descriptor.writable ||
          typeof descriptor.value !== 'function') {
        openUrlShape = 3; emitOpenUrlDiagnostic(2); return false;
      }
      var prior = descriptor.value;
      var shim = function (url) {
        var handled = 0;
        if (this === native && arguments.length === 1) {
          try { handled = interceptAccountOpenUrl(url); }
          catch (_) { errors = bump(errors); }
        }
        if (handled) {
          openUrlHandled = bump(openUrlHandled);
          emitOpenUrlDiagnostic(handled === 1 ? 3 : 4);
          return;
        }
        if (typeof url === 'string' && url.length <= 160) {
          var match = accountCategoryUrl.exec(url);
          var role = match && match[1].slice(24).toLowerCase();
          if (role && ['4b46434c4f47', '4b4643525047',
              '4b46434c4143', '4b46434c5057', '4b46434c5355',
              '4b4643524143', '4b4643525057', '4b4643524346',
              '4b4643525355'].indexOf(role) !== -1) {
            openUrlDelegated = bump(openUrlDelegated);
            emitOpenUrlDiagnostic(5);
          }
        }
        return Reflect.apply(prior, this, arguments);
      };
      native.OpenURL = shim;
      if (native.OpenURL !== shim) {
        openUrlShape = 4; emitOpenUrlDiagnostic(2); return false;
      }
      openUrlModule = native;
      priorOpenUrl = prior;
      openUrlShim = shim;
      openUrlShape = 0;
      emitOpenUrlDiagnostic(1);
      return true;
    } catch (_) {
      errors = bump(errors);
      openUrlShape = 5;
      emitOpenUrlDiagnostic(2);
      return false;
    }
  }
  function installLinkingOpenUrl(exports) {
    if (linkingModule && linkingModule.openURL === linkingOpenUrlShim)
      return true;
    // Captured Store #44 calls #11 LinkingPS.openURL. Hook that exact
    // exported method as well as the native fallback above: #641 can retain
    // a NativeModules object different from a later base_dll lookup.
    var linking = exports && exports.LinkingPS;
    var ownDescriptor = linking &&
      Object.getOwnPropertyDescriptor(linking, 'openURL');
    var descriptor = ownDescriptor;
    var prototype = linking && Object.getPrototypeOf(linking);
    for (var depth = 0; !descriptor && prototype && depth < 4; ++depth) {
      descriptor = Object.getOwnPropertyDescriptor(prototype, 'openURL');
      if (!descriptor) prototype = Object.getPrototypeOf(prototype);
    }
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') return false;
    var prior = descriptor.value;
    var shim = function (url) {
      var handled = 0;
      if (this === linking && arguments.length === 1) {
        try { handled = interceptAccountOpenUrl(url); }
        catch (_) { errors = bump(errors); }
      }
      if (handled) {
        openUrlHandled = bump(openUrlHandled);
        emitOpenUrlDiagnostic(handled === 1 ? 7 : 8);
        // LinkingPS.openURL is a Promise-returning API. Preserve that shape
        // when a verified account route is handled without a native URL.
        return root.Promise && typeof root.Promise.resolve === 'function' ?
          root.Promise.resolve(true) : true;
      }
      return Reflect.apply(prior, this, arguments);
    };
    try {
      linking.openURL = shim;
      if (linking.openURL !== shim) return false;
      linkingModule = linking;
      priorLinkingOpenUrl = prior;
      linkingOpenUrlShim = shim;
      linkingOpenUrlWasOwn = !!ownDescriptor;
      emitOpenUrlDiagnostic(6);
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function captureLinkingOpenUrl(req) {
    var cached = req.c && req.c[11];
    if (cached && cached.i === 11) {
      installLinkingOpenUrl(cached.exports);
      return;
    }
    if (!req.m || typeof req.m[11] !== 'function') return;
    priorLinkingFactory = req.m[11];
    linkingFactoryShim = function (module, exports, innerRequire) {
      if (req.m[11] === linkingFactoryShim)
        req.m[11] = priorLinkingFactory;
      var result = Reflect.apply(priorLinkingFactory, this,
        [module, exports, innerRequire]);
      installLinkingOpenUrl(module && module.exports);
      return result;
    };
    try { req.m[11] = linkingFactoryShim; }
    catch (_) { errors = bump(errors); }
  }
  function systemRouteForm(target, complete) {
    var ref = systemRef();
    if (!ref) {
      emitSystemRoute(systemCaptureStage || 1, null, target);
      return null;
    }
    if (!ref.current) { emitSystemRoute(6, ref, target); return null; }
    var top = systemActive(ref);
    if (!top) {
      if (systemNeutralMain(ref)) return null;
      emitSystemRoute(7, ref, target);
      return false;
    }
    if (!top.params || !knownDetail(currentDetail) ||
        target.slice(0, 24) !== currentDetail.slice(0, 24)) {
      emitSystemRoute(8, ref, target); return false;
    }
    var currentLink = linkText(top.params.link);
    var prefix = currentDetail.slice(0, 24);
    var verified = actionRoute(currentLink, prefix, formKind) ||
      formRoute(currentLink, prefix, formMode, target);
    if (!verified) {
      // A live system navigator is authoritative. Never operate on an OTA
      // navigator when this active route cannot be verified.
      var offset = currentLink.indexOf('EMS_VIEW:') === 0 ? 9 :
        currentLink.indexOf('EMS_CATEGORY:') === 0 ? 13 : -1;
      var otherPrefix = offset >= 0 ?
        currentLink.slice(offset, offset + 24) : '';
      if (otherPrefix.length === 24 && otherPrefix !== prefix &&
          accountRoute(currentLink, otherPrefix)) {
        emitSystemRoute(13, ref, target);
        return false;
      }
      emitSystemRoute(8, ref, target);
      return false;
    }
    var nav = systemNav(ref);
    var index = nav.index;
    var count = 0;
    while (index >= 0 && nav.routes[index] &&
           nav.routes[index].routeName === 'StandaloneView' &&
           nav.routes[index].params &&
           accountRoute(nav.routes[index].params.link, prefix)) {
      --index;
      ++count;
    }
    if (count < 1 || count > 64) {
      emitSystemRoute(7, ref, target); return false;
    }
    var prior = index >= 0 ? nav.routes[index] : null;
    var origin = fallbackOrigin(prior);
    var mainOrigin = prior && prior.routeName === 'Main' &&
      typeof prior.key === 'string' && !!prior.key &&
      prior.key.length <= 100;
    if (complete && prior && !origin && !mainOrigin) {
      emitSystemRoute(14, ref, target); return false;
    }
    if (complete) {
      if (!prior || mainOrigin) {
        var rootSurvivor = nav.routes[index + 1];
        var rootSurvivorLink = linkText(rootSurvivor &&
          rootSurvivor.params && rootSurvivor.params.link);
        if (!rootSurvivor || !accountRoute(rootSurvivorLink, prefix) ||
            typeof rootSurvivor.key !== 'string' || !rootSurvivor.key ||
            rootSurvivor.key.length > 100 ||
            (count > 1 && !systemDispatch(ref,
              {type: 'Navigation/POP', n: count - 1, immediate: true}))) {
          emitSystemRoute(10, ref, target); return false;
        }
        var rootComplete = systemReplace(ref, rootSurvivorLink,
          'EMS_VIEW:' + currentDetail, rootSurvivor.key);
        emitSystemRoute(rootComplete ? 12 : 11, ref, target);
        return rootComplete;
      }
      if (!systemDispatch(ref, {type: 'Navigation/POP', n: count,
            immediate: true})) {
        emitSystemRoute(10, ref, target); return false;
      }
      // A successful POP must expose the exact verified origin, not a stale
      // action route left in state.nav while setState is still pending.
      var completed = systemReplace(ref, origin, origin, prior.key);
      emitSystemRoute(completed ? 12 : 11, ref, target);
      return completed;
    }
    var survivor = nav.routes[index + 1];
    var survivorLink = linkText(survivor && survivor.params &&
      survivor.params.link);
    if (!survivor || typeof survivor.key !== 'string' || !survivor.key ||
        !accountRoute(survivorLink, prefix)) {
      emitSystemRoute(7, ref, target); return false;
    }
    if (count > 1 && !systemDispatch(ref,
        {type: 'Navigation/POP', n: count - 1, immediate: true})) {
      emitSystemRoute(10, ref, target);
      return false;
    }
    var refreshedResult = systemReplace(ref, survivorLink,
      'EMS_VIEW:' + target, survivor.key);
    emitSystemRoute(refreshedResult ? 12 : 11, ref, target);
    return refreshedResult;
  }
  function emitRouteShape(reason, shape) {
    if (!nonce || routeShapeSequence >= 32 || !root.console ||
        typeof root.console.warn !== 'function') return;
    var next = routeShapeSequence + 1;
    try {
      root.console.warn('kfclr1|' + nonce + '|' + hex8(next) + '|' +
        hex4(reason) + '|' + hex4(shape ? shape.depth : 65535) + '|' +
        hex4(shape ? shape.active : 65535) + '|' +
        hex4(shape ? shape.topRole : 0));
      routeShapeSequence = next;
    } catch (_) { errors = bump(errors); }
  }
  function routeForm(target, complete) {
    routeAttempts = bump(routeAttempts);
    ++accountRouteRefreshDepth;
    try {
      var systemResult = systemRouteForm(target, complete);
      if (systemResult !== null) {
        if (systemResult) routeSuccesses = bump(routeSuccesses);
        else emitRouteShape(8);
        emitRouteDiagnostic();
        return systemResult;
      }
      if (!storeRequire || !target || !root.KfcFullOverlay) {
        routeMissingRequire = bump(routeMissingRequire);
        emitRouteShape(10);
        emitRouteDiagnostic();
        return false;
      }
      var routes = storeRequire(178);
      var navigation = storeRequire(86);
      var service = navigation && navigation.NavigationService;
      var actions = storeRequire(486);
      var pop = actions && actions.NavigationActions &&
        actions.NavigationActions.pop;
      if (!routes || !routes.ROUTE ||
          routes.ROUTE.STANDALONE_VIEW !== 'StandaloneView' ||
          !service || !service.navigatorRef ||
          !service.navigatorRef.current ||
          typeof service.navigatorRef.current.dispatch !== 'function' ||
          typeof service.navigate !== 'function' ||
          typeof pop !== 'function') {
        emitRouteShape(10);
        emitRouteDiagnostic();
        return false;
      }
      var stack = accountStack(service, target);
      if (!stack) {
        routeStackMisses = bump(routeStackMisses);
        var shape = routeShape(service, target);
        var rootRefresh = replaceVerifiedRoot(shape, target, complete, actions);
        if (rootRefresh !== null) {
          if (rootRefresh) routeSuccesses = bump(routeSuccesses);
          else emitRouteShape(8, shape);
          emitRouteDiagnostic();
          return rootRefresh;
        }
        emitRouteShape(shape.reason || 6, shape);
        var tail = accountTail(shape);
        if (tail) {
          var returnLink = complete ? fallbackOrigin(tail.prior) : null;
          var neutralMain = complete && !returnLink && tail.prior &&
            tail.prior.routeName === 'Main' &&
            typeof tail.prior.key === 'string' &&
            !!tail.prior.key && tail.prior.key.length <= 100 &&
            shape.routes.length === tail.count + 1;
          if (complete && !returnLink && !neutralMain) {
            emitRouteShape(6, shape);
            emitRouteDiagnostic();
            return false;
          }
          if (neutralMain) {
            var keep = shape.routes[1];
            var keepLink = linkText(keep && keep.params &&
              keep.params.link);
            if (!keep || keep.routeName !== 'StandaloneView' ||
                typeof keep.key !== 'string' || !keep.key ||
                keep.key.length > 100 ||
                !accountRoute(keepLink, currentDetail.slice(0, 24)) ||
                (tail.count > 1 && Reflect.apply(tail.ref.dispatch,
                  tail.ref, [Reflect.apply(pop, actions.NavigationActions,
                    [{n: tail.count - 1, immediate: true}])]) === false)) {
              emitRouteShape(7, shape);
              emitRouteDiagnostic();
              return false;
            }
            var mainResult = replaceOtaAccountTop(tail.ref, keep.key,
              keepLink, 'EMS_VIEW:' + currentDetail, actions);
            if (mainResult) routeSuccesses = bump(routeSuccesses);
            else emitRouteShape(8, shape);
            emitRouteDiagnostic();
            return mainResult;
          }
          if (Reflect.apply(tail.ref.dispatch, tail.ref,
              [Reflect.apply(pop, actions.NavigationActions,
                [{n: tail.count, immediate: true}])]) === false) {
            emitRouteShape(7, shape);
            emitRouteDiagnostic();
            return false;
          }
          var directLink = complete ? returnLink :
            'EMS_VIEW:' + target;
          var direct = complete ?
            remountVerifiedOrigin(tail.ref, directLink, actions) :
            Reflect.apply(service.navigate, service,
              ['StandaloneView', {link: directLink,
                isInternalDeeplink: true}]) !== false;
          if (direct) routeSuccesses = bump(routeSuccesses);
          else emitRouteShape(complete ? 8 : 9, shape);
          emitRouteDiagnostic();
          return direct;
        }
        emitRouteDiagnostic();
        return false;
      }
      if (Reflect.apply(stack.ref.dispatch, stack.ref,
          [Reflect.apply(pop, actions.NavigationActions,
            [{n: stack.count, immediate: true}])]) === false) {
        emitRouteShape(7, routeShape(service, target));
        emitRouteDiagnostic();
        return false;
      }
      if (complete) {
        var replaced = remountVerifiedOrigin(stack.ref,
          stack.originLink, actions);
        if (replaced) routeSuccesses = bump(routeSuccesses);
        else emitRouteShape(8, routeShape(service, target));
        emitRouteDiagnostic();
        return replaced;
      }
      var navigated = Reflect.apply(service.navigate, service,
        ['StandaloneView', {link: 'EMS_VIEW:' + target,
          isInternalDeeplink: true}]) !== false;
      if (navigated) routeSuccesses = bump(routeSuccesses);
      else emitRouteShape(9, routeShape(service, target));
      emitRouteDiagnostic();
      return navigated;
    } catch (_) {
      errors = bump(errors);
      emitRouteShape(11);
      emitRouteDiagnostic();
      return false;
    } finally {
      --accountRouteRefreshDepth;
    }
  }
  function validFormStatus(value) {
    var account = value && value.account;
    var validAccount = account === undefined || account === null ||
      (account && typeof account === 'object' && !Array.isArray(account) &&
       ['signed_out', 'pending', 'signed_in', 'error'].indexOf(account.state) !== -1 &&
       (account.consoleId === undefined ||
        (typeof account.consoleId === 'string' &&
         /^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$/.test(account.consoleId))));
    return validAccount && value && value.v === 1 &&
      typeof value.revision === 'number' && value.revision >= 0 &&
      value.revision <= 4294967295 &&
      Math.floor(value.revision) === value.revision &&
      (value.mode === 'sign_in' || value.mode === 'register') &&
      typeof value.usernameEntered === 'boolean' &&
      typeof value.passwordEntered === 'boolean' &&
      typeof value.confirmEntered === 'boolean' &&
      typeof value.signedOut === 'boolean' &&
      ['idle', 'editing', 'submitting', 'error', 'complete'].indexOf(value.phase) !== -1 &&
      typeof value.message === 'string' && value.message.length <= 100 &&
      !/[\u0000-\u001f\u007f-\u009f]/.test(value.message);
  }
  function publicFormStatus(value) {
    // The native install capability is read only in the callback below. It
    // must not be retained in the global form state or a cached Store view.
    return {v: value.v, revision: value.revision, mode: value.mode,
      usernameEntered: value.usernameEntered,
      passwordEntered: value.passwordEntered,
      confirmEntered: value.confirmEntered, signedOut: value.signedOut,
      phase: value.phase, message: value.message, account: value.account};
  }
  function validInstallArm(value) {
    if (!value || typeof value !== 'object' || Array.isArray(value) ||
        value.v !== 1 || !/^[0-9a-f]{16}$/.test(value.epochHex) ||
        !noncePattern.test(value.capability) ||
        !Array.isArray(value.productIds) ||
        value.productIds.length < 1 || value.productIds.length > 1000)
      return false;
    var seen = Object.create(null);
    for (var i = 0; i < value.productIds.length; ++i) {
      var id = value.productIds[i];
      if (typeof id !== 'string' || !productPattern.test(id) ||
          own(seen, id)) return false;
      seen[id] = true;
    }
    return true;
  }
  function applyInstallArm(value, account) {
    if (value === undefined || value === null) return;
    installArmResponses = bump(installArmResponses);
    if (!validInstallArm(value) || !statusNonce || !account ||
        account.state !== 'signed_in') {
      installArmRejected = bump(installArmRejected);
      return;
    }
    var observer = root.__kfcStoreInstallPressObserverV1;
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (!observer || typeof observer.status !== 'function' ||
        typeof observer.armShapeAndNativeConfirmation !== 'function' ||
        typeof observer.setStatusNonce !== 'function' ||
        !bgs || typeof bgs.replayInstallObserver !== 'function') return;
    var current = observer.status();
    if (!current || (current.state !== 'idle' &&
        current.epochHex !== value.epochHex)) {
      installArmRejected = bump(installArmRejected);
      return;
    }
    if (current.state === 'idle') {
      if (!observer.armShapeAndNativeConfirmation({
          shapeAndNativeConfirmationVerified: true,
          capability: value.capability, epochHex: value.epochHex,
          productIds: value.productIds})) {
        installArmRejected = bump(installArmRejected);
        return;
      }
      installArmAccepted = bump(installArmAccepted);
      current = observer.status();
    }
    if ((current.state === 'armed' || current.state === 'captured' ||
         current.state === 'ready') && !current.statusNonceReady &&
        !observer.setStatusNonce(statusNonce)) {
      installArmRejected = bump(installArmRejected);
      return;
    }
    // A status reply may precede BGS #606. Retry only while the verified
    // loader has not appeared; capture of uncached #524 completes on import.
    if (current.state !== 'armed' || installArmReplayAttempts >= 20 ||
        installArmReplayOutcome === 3 || installArmReplayOutcome === 4)
      return;
    installArmReplayAttempts = bump(installArmReplayAttempts);
    try {
      var outcome = bgs.replayInstallObserver();
      if (typeof outcome !== 'number' || Math.floor(outcome) !== outcome ||
          outcome < 0 || outcome > 4) return;
      installArmReplayOutcome = outcome;
      if (root.console && typeof root.console.warn === 'function')
        root.console.warn('kfcrp1|' + outcome);
    } catch (_) { installArmRejected = bump(installArmRejected); }
  }
  function resumeInstallStatusFromAccount(account) {
    if (!statusNonce || !account || account.state !== 'signed_in') return;
    var observer = root.__kfcStoreInstallPressObserverV1;
    if (!observer || typeof observer.status !== 'function') return;
    var current = observer.status();
    if (!current || (current.state !== 'armed' &&
        current.state !== 'captured' && current.state !== 'ready')) return;
    // The native account listener can still be healthy after the install
    // listener has had two fetches that never settled. Its nonce is already
    // native-issued; this read-only nudge cannot grant install permission.
    if (!current.statusNonceReady &&
        typeof observer.setStatusNonce === 'function')
      observer.setStatusNonce(statusNonce);
    if (current.state === 'ready' &&
        typeof observer.resumeStatusPoll === 'function')
      observer.resumeStatusPoll(statusNonce);
  }
  function accountStateFromStatus(value) {
    if (value.signedOut === true && value.phase === 'idle' &&
        !value.usernameEntered && !value.passwordEntered &&
        !value.confirmEntered) return 'signed_out';
    return value.signedOut === false && value.phase === 'complete' ?
      'signed_in' : '';
  }
  function syncAccountState(value) {
    var live = value.account && typeof value.account === 'object' ?
      value.account : null;
    var next = live ? live.state : accountStateFromStatus(value);
    if (!next) return false;
    var previous = root.__kfcStoreAccountStateV1;
    var consoleId = live ? live.consoleId : previous && previous.consoleId;
    if (previous && previous.state === next &&
        previous.consoleId === consoleId) return false;
    root.__kfcStoreAccountStateV1 = {state: next};
    if (typeof consoleId === 'string' &&
        /^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$/i.test(consoleId))
      root.__kfcStoreAccountStateV1.consoleId = consoleId;
    return true;
  }
  function refreshAccountCache() {
    var bgs = root.__kfcStoreBgsAdapterV1;
    return !!(bgs && typeof bgs.refreshAccountViews === 'function' &&
      bgs.refreshAccountViews());
  }
  function refreshMountedDetail() {
    if (!storeRequire || !knownDetail(currentDetail)) return false;
    var full = root.KfcFullOverlay;
    var adapter = root.__kfcStoreFetchAdapterV1;
    if (!full || typeof full.accountFormViewForDetail !== 'function' ||
        typeof full.hasCommittedUtilityViews !== 'function' ||
        !full.hasCommittedUtilityViews() || !adapter ||
        !adapter.status().installed ||
        !adapter.status().detailViewsEnabled) return false;
    var form = full.accountFormViewForDetail(currentDetail, 'sign_in');
    if (!form) return false;
    var mounted = mountedAccountRoute(currentDetail, 'sign_in',
      form, true, false);
    if (!mounted || mounted.link !== 'EMS_VIEW:' + currentDetail)
      return false;
    if (mounted.kind === 'system')
      return systemReplace(mounted.ref, mounted.link,
        mounted.link, mounted.top.key);
    try {
      var actions = storeRequire(486);
      return replaceOtaAccountTop(mounted.ref, mounted.top.key,
        mounted.link, mounted.link, actions);
    } catch (_) { errors = bump(errors); return false; }
  }
  function completedFormAction(value) {
    if (value.phase === 'error' || value.phase === 'complete') return true;
    if (value.phase !== 'idle') return false;
    if (formKind === 'sign_in' || formKind === 'register_account')
      return value.usernameEntered && value.message === 'Username entered.';
    if (formKind === 'sign_in_password' || formKind === 'register_password')
      return value.passwordEntered && value.message === 'Password entered.';
    if (formKind === 'register_confirm')
      return value.confirmEntered && value.message === 'Confirmation entered.';
    return false;
  }
  function scheduleStatus(delay, settleAction) {
    if (!statusNonce || statusTimer !== null ||
        typeof root.setTimeout !== 'function') return;
    var generation = statusGeneration;
    statusTimer = root.setTimeout(function () {
      if (generation !== statusGeneration) return;
      if (settleAction) formRouteReady = true;
      pollStatus();
    }, delay);
  }
  function clearStatusWatchdog() {
    if (statusWatchdog !== null &&
        typeof root.clearTimeout === 'function')
      root.clearTimeout(statusWatchdog);
    statusWatchdog = null;
  }
  function stopStatusRequest() {
    ++statusRequestId;
    clearStatusWatchdog();
    if (statusController) try { statusController.abort(); } catch (_) {}
    statusController = null;
    statusInFlight = false;
    statusStranded = 0;
  }
  function pollStatus() {
    statusTimer = null;
    // The system Navigator ref can mount after the Store loader is captured.
    // Retry this narrow Back observer while the account status loop is live.
    installSystemBackObserver();
    if (!statusNonce || statusInFlight || statusStranded >= 2 ||
        typeof root.fetch !== 'function') return;
    statusPolls = bump(statusPolls);
    statusFetchAttempts = bump(statusFetchAttempts);
    statusInFlight = true;
    var generation = statusGeneration;
    var requestId = ++statusRequestId;
    var timedOut = false;
    var currentRequest = function () {
      return generation === statusGeneration &&
        requestId === statusRequestId;
    };
    var settleRequest = function () {
      if (!currentRequest()) return false;
      clearStatusWatchdog();
      statusController = null;
      statusInFlight = false;
      return true;
    };
    var lateSettled = function () {
      if (!timedOut || generation !== statusGeneration) return;
      if (statusStranded > 0) --statusStranded;
      if (!statusInFlight && statusTimer === null) scheduleStatus(0);
    };
    if (formTarget && (statusFetchAttempts <= 4 ||
        statusFetchAttempts % 8 === 0)) emitRouteDiagnostic();
    try {
      var options = {method: 'GET', credentials: 'omit',
        cache: 'no-store'};
      if (typeof root.AbortController === 'function') {
        try {
          statusController = new root.AbortController();
          options.signal = statusController.signal;
        } catch (_) { statusController = null; }
      }
      var response = root.fetch('http://127.0.0.1:19182/kfc-store-account/v1/' +
        statusNonce, options);
      if (!response || typeof response.then !== 'function') throw new Error('account-status-fetch');
      if (typeof root.clearTimeout === 'function')
        statusWatchdog = root.setTimeout(function () {
          if (!currentRequest() || !statusInFlight) return;
          statusWatchdog = null;
          timedOut = true;
          ++statusStranded;
          statusTimeouts = bump(statusTimeouts);
          ++statusRequestId;
          statusInFlight = false;
          var controller = statusController;
          statusController = null;
          if (controller) try { controller.abort(); } catch (_) {}
          errors = bump(errors);
          statusFailures = bump(statusFailures);
          if (formTarget) emitRouteDiagnostic();
          if (statusStranded < 2)
            scheduleStatus(formTarget ? 500 : 3000);
        }, 2500);
      response.then(function (value) {
        if (!currentRequest()) return null;
        if (!value || value.status !== 200 || typeof value.json !== 'function')
          throw new Error('account-status-response');
        return value.json();
      }).then(function (value) {
        if (!settleRequest()) return;
        if (!validFormStatus(value)) {
          errors = bump(errors);
          statusFailures = bump(statusFailures);
          if (formTarget) emitRouteDiagnostic();
          scheduleStatus(3000);
          return;
        }
        statusResponses = bump(statusResponses);
        applyInstallArm(value.installArm, value.account);
        resumeInstallStatusFromAccount(value.account);
        if (value.revision >= statusRevision) {
          statusRevision = value.revision;
          if (!(formTarget && formKind.indexOf('submit') !== -1 &&
                value.revision <= formBaseRevision))
            root.__kfcStoreNativeFormStateV1 = publicFormStatus(value);
          var accountChanged = syncAccountState(value);
          // The detail CTA is baked into the cached experience. If replacing
          // that cache fails, keep the form mounted and retry on the next
          // status poll instead of returning to a stale Sign in/Sign out CTA.
          if (accountChanged) accountCacheDirty = true;
          var accountCacheRefreshed = false;
          if (accountCacheDirty && refreshAccountCache()) {
            accountCacheDirty = false;
            accountCacheRefreshed = true;
          }
          var accountRouted = false;
          if (formTarget && formKind === 'sign_out' &&
              formRouteReady && value.revision > formBaseRevision) {
            if (value.signedOut === true && value.phase === 'idle' &&
                !value.usernameEntered && !value.passwordEntered &&
                !value.confirmEntered) {
              root.__kfcStoreSignOutFailedV1 = false;
              if (!accountCacheDirty && routeForm(formTarget, true)) {
                accountRouted = true;
                formTarget = '';
                formKind = '';
                categoryFired = false;
              }
            } else if (value.phase === 'error') {
              root.__kfcStoreSignOutFailedV1 = true;
              if (routeForm(formTarget, false)) {
                accountRouted = true;
                formTarget = '';
                formKind = '';
                categoryFired = false;
              }
            }
          }
          if (formTarget && value.mode === formMode) {
            if (value.phase === 'editing' || value.phase === 'submitting')
              formEditingSeen = true;
            else if (formRouteReady && value.revision > formBaseRevision &&
                     (formEditingSeen || completedFormAction(value))) {
              if (isCredentialField(formKind) &&
                  value.revision !== fieldQuietRevision) {
                fieldQuietRevision = value.revision;
                fieldQuietUntil = Date.now() + 1000;
              }
              var signedIn = value.phase === 'complete' &&
                (formKind === 'sign_in_submit' ||
                 formKind === 'register_submit');
              if ((!signedIn || !accountCacheDirty) &&
                  routeForm(formTarget, signedIn)) {
                accountRouted = true;
                formTarget = '';
                formKind = '';
                categoryFired = false;
              }
            }
          }
          if ((accountChanged || accountCacheRefreshed) &&
              !accountRouted && !accountCacheDirty) refreshMountedDetail();
        }
        if (formTarget && (statusResponses <= 4 ||
            statusResponses % 8 === 0)) emitRouteDiagnostic();
        scheduleStatus(formTarget ? 300 : 1500);
      }, function () {
        if (!settleRequest()) return;
        errors = bump(errors);
        statusFailures = bump(statusFailures);
        if (formTarget) emitRouteDiagnostic();
        scheduleStatus(formTarget ? 500 : 3000);
      }).then(lateSettled, lateSettled);
    } catch (_) {
      if (!settleRequest()) return;
      errors = bump(errors);
      statusFailures = bump(statusFailures);
      if (formTarget) emitRouteDiagnostic();
      scheduleStatus(formTarget ? 500 : 3000);
    }
  }
  function navigateDetail(action) {
    var adapter = root.__kfcStoreFetchAdapterV1;
    if (!action || action.type !== 'NAVIGATE' || !adapter) return '';
    if (action.targetType === 'PRODUCT' &&
        productPattern.test(action.target || '') &&
        typeof adapter.syntheticDetailViewId === 'function')
      return adapter.syntheticDetailViewId(action.target) || '';
    if (action.targetType === 'EMS_VIEW') return knownDetail(action.target);
    return '';
  }
  function nudgeInstallAvailability(detailId) {
    if (!detailId || !statusNonce || !knownDetail(detailId)) return;
    var account = root.__kfcStoreAccountStateV1;
    if (!account || account.state !== 'signed_in') return;
    var install = root.__kfcStoreInstallStateV1;
    if (install && ['dispatching', 'submitting', 'accepted',
        'transferring', 'finalizing', 'completed', 'failed', 'uncertain']
        .indexOf(install.state) !== -1) return;
    var observer = root.__kfcStoreInstallPressObserverV1;
    var observed = observer && typeof observer.status === 'function' ?
      observer.status() : null;
    if (install && install.queueOpen === true &&
        (install.state === 'ready' || install.state === 'armed') &&
        observed && observed.state === 'ready' &&
        observed.statusNonceReady === true &&
        (root.__kfcStoreRuntimeFamilyActionCandidateV1 !== true ||
          observed.nativeFresh === true)) return;
    // Read-only account/arm and install-status checks can run as soon as an
    // exact committed detail opens. They cannot enable Install themselves.
    if (!statusInFlight && statusTimer !== null &&
        typeof root.clearTimeout === 'function') {
      root.clearTimeout(statusTimer);
      statusTimer = null;
    }
    if (!statusInFlight) scheduleStatus(0);
    if (observer && typeof observer.resumeStatusPoll === 'function')
      observer.resumeStatusPoll(statusNonce, true);
  }
  function emit(kind, inPlace) {
    if (sequence === 0xffffffff || !root.console ||
        typeof root.console.warn !== 'function') return false;
    kind = kind || 'sign_in';
    var next = sequence + 1;
    try {
      var prefixes = {
        sign_in: 'kfcsl1|', sign_in_password: 'kfclp1|',
        sign_in_submit: 'kfcls1|', register_account: 'kfcsr1|',
        register_password: 'kfcrp1|', register_confirm: 'kfcrc1|',
        register_submit: 'kfcrs1|', sign_out: 'kfclo1|',
        cancel_form: 'kfclx1|'
      };
      var prefix = prefixes[kind];
      if (!prefix) return false;
      root.console.warn(prefix + nonce + '|' + currentDetail + '|' +
        hex8(next) + (inPlace ? '|1' : ''));
      sequence = next;
      presses = bump(presses);
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function cancelFormFromBack(link) {
    if (!nonce || !storeRequire ||
        root.__kfcStoreNativeLoginArmedV1 !== true ||
        !knownDetail(currentDetail) ||
        !accountRoute(link, currentDetail.slice(0, 24))) return false;
    if (!emit('cancel_form', false)) return false;
    formTarget = '';
    formKind = '';
    formMode = '';
    formEditingSeen = false;
    formRouteReady = true;
    categoryFired = false;
    fieldQuietUntil = 0;
    return true;
  }
  function emitCategoryDiagnostic() {
    if (!nonce || categoryDiagnosticSequence >= 32 || !root.console ||
        typeof root.console.warn !== 'function') return;
    var next = categoryDiagnosticSequence + 1;
    try {
      root.console.warn('kfclc1|' + nonce + '|' + hex8(next) + '|' +
        hex4(categoryRequests) + '|' + hex4(categoryEmits) + '|' +
        hex4(rejected));
      categoryDiagnosticSequence = next;
    } catch (_) { errors = bump(errors); }
  }
  function emitRouteDiagnostic() {
    if (!nonce || routeDiagnosticSequence >= 32 || !root.console ||
        typeof root.console.warn !== 'function') return;
    var next = routeDiagnosticSequence + 1;
    try {
      // Fixed, nonce-bound numeric status only. Account text and credentials
      // never enter Store JS or this console marker.
      root.console.warn('kfcld1|' + nonce + '|' + hex8(next) + '|' +
        hex4(statusFetchAttempts) + '|' + hex4(statusResponses) + '|' +
        hex4(statusFailures) + '|' + hex4(routeAttempts) + '|' +
        hex4(routeSuccesses) + '|' + hex4(routeMissingRequire) + '|' +
        hex4(routeStackMisses));
      routeDiagnosticSequence = next;
    } catch (_) { errors = bump(errors); }
  }
  function emitOpenUrlDiagnostic(event) {
    if (!nonce || openUrlDiagnosticSequence >= 32 || !root.console ||
        typeof root.console.warn !== 'function') return;
    var next = openUrlDiagnosticSequence + 1;
    try {
      root.console.warn('kfcul1|' + nonce + '|' + hex8(next) + '|' +
        hex4(event) + '|' + hex4(openUrlShape) + '|' +
        hex4(openUrlHandled) + '|' + hex4(openUrlDelegated));
      openUrlDiagnosticSequence = next;
    } catch (_) { errors = bump(errors); }
  }
  function accountActionError(kind, message) {
    // A rejected duplicate or stale action cannot overwrite a live IME
    // status. The native prompt still owns focus and its accepted field data.
    if (kind === 'sign_out' || nativeAccountEditBusy()) return;
    var previous = root.__kfcStoreNativeFormStateV1 || {};
    root.__kfcStoreNativeFormStateV1 = {
      v: 1, revision: 0,
      mode: kind.indexOf('register') === 0 ? 'register' : 'sign_in',
      usernameEntered: previous.usernameEntered === true,
      passwordEntered: previous.passwordEntered === true,
      confirmEntered: previous.confirmEntered === true,
      phase: 'error', message: message
    };
  }
  function decorate(exports) {
    var descriptor = exports &&
      Object.getOwnPropertyDescriptor(exports, 'executeActions');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') {
      state = 'unsupported_export';
      return;
    }
    var prior = descriptor.value;
    var next = function (actions) {
      var openedDetail = '';
      if (state === 'ready' && Array.isArray(actions) && actions.length === 1 &&
          actions[0] && actions[0].type === 'NAVIGATE') {
        var action = actions[0];
        if (action.targetType === 'EMS_VIEW' && action.target === marker) {
          var account = root.__kfcStoreAccountStateV1;
          if (statusNonce && root.__kfcStoreNativeLoginArmedV1 === true &&
              account && (account.state === 'signed_out' ||
                          account.state === 'pending' ||
                          account.state === 'error') && currentDetail &&
              knownDetail(currentDetail)) {
            emit();
          } else rejected = bump(rejected);
          return; // Never delegate the internal sign-in marker to Sony.
        }
        currentDetail = navigateDetail(action);
        openedDetail = currentDetail;
      }
      var result = Reflect.apply(prior, this, arguments);
      if (openedDetail) nudgeInstallAvailability(openedDetail);
      return result;
    };
    try {
      exports.executeActions = next;
      if (exports.executeActions !== next) throw new Error('readonly');
      exportsObject = exports;
      priorExecute = prior;
      executeShim = next;
      state = 'ready';
    } catch (_) { state = 'unsupported_export'; }
  }
  function arm(options) {
    if ((state !== 'idle' && state !== 'armed' &&
         state !== 'captured' && state !== 'ready') || !options ||
        !noncePattern.test(options.nonce) || !root.Reflect ||
        typeof root.Reflect.apply !== 'function') return false;
    nonce = options.nonce;
    // Capture the system App's stable #1501 ref before OTA #606 may replace
    // global.application. A null current is expected until App mounts.
    try { systemRef(); } catch (_) { systemCaptureStage = 5; }
    ++statusGeneration;
    statusNonce = noncePattern.test(options.statusNonce) ?
      options.statusNonce : '';
    stopStatusRequest();
    statusTimeouts = 0;
    statusRevision = -1;
    statusPolls = 0;
    accountCacheDirty = false;
    routeDiagnosticSequence = routeShapeSequence = systemRouteSequence =
      statusFetchAttempts =
      statusResponses = 0;
    openUrlDiagnosticSequence = openUrlHandled = openUrlDelegated = 0;
    statusFailures = routeAttempts = routeSuccesses = 0;
    installArmResponses = installArmAccepted = installArmRejected = 0;
    installArmReplayOutcome = 9;
    installArmReplayAttempts = 0;
    routeMissingRequire = routeStackMisses = 0;
    formTarget = '';
    formMode = '';
    formKind = '';
    formBaseRevision = -1;
    formEditingSeen = false;
    formRouteReady = true;
    fieldQuietUntil = 0;
    fieldQuietRevision = -1;
    if (statusTimer !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(statusTimer);
    statusTimer = null;
    sequence = 0;
    categoryRequests = 0;
    categoryEmits = 0;
    categoryFired = false;
    firedAccountState = '';
    firedCategory = firedKind = '';
    firedAt = 0;
    categoryDiagnosticSequence = 0;
    if (state === 'idle') state = 'armed';
    if (openUrlModule && openUrlModule.OpenURL === openUrlShim)
      emitOpenUrlDiagnostic(1);
    if (linkingModule && linkingModule.openURL === linkingOpenUrlShim)
      emitOpenUrlDiagnostic(6);
    scheduleStatus(0);
    return true;
  }

  // Called only by the Store fetch adapter for an exact synthetic
  // EMS_CATEGORY defaultView GET. The category encodes one committed KFC
  // product, so an unrelated request cannot open the native login prompt.
  function pressFromCategoryFetch(categoryId, detailId, kind, inPlace) {
    kind = kind || 'sign_in';
    inPlace = inPlace === true;
    categoryRequests = bump(categoryRequests);
    if (state === 'armed' && nonce && !storeRequire) {
      routeAttempts = bump(routeAttempts);
      routeMissingRequire = bump(routeMissingRequire);
    }
    var account = root.__kfcStoreAccountStateV1;
    var accountState = account && account.state || '';
    if (kind === 'sign_out' && account && account.consoleId) {
      rejected = bump(rejected);
      return false;
    }
    if (categoryFired && (accountState !== firedAccountState ||
        Date.now() - firedAt > 2000)) categoryFired = false;
    if (categoryFired && (categoryId !== firedCategory ||
        kind !== firedKind)) categoryFired = false;
    if (categoryFired || !nonce || !storeRequire ||
        ['captured', 'ready'].indexOf(state) === -1 ||
        root.__kfcStoreNativeLoginArmedV1 !== true ||
        typeof categoryId !== 'string' ||
        typeof detailId !== 'string') {
      if (!categoryFired)
        accountActionError(kind, 'Sign-in unavailable. Reopen the Store.');
      rejected = bump(rejected);
      emitCategoryDiagnostic();
      emitRouteDiagnostic();
      return false;
    }
    try {
      var adapter = root.__kfcStoreFetchAdapterV1;
      var full = root.KfcFullOverlay;
      var expected = !full ? null : kind === 'sign_in' ?
        full.loginActionCategoryDetailView(categoryId) :
        (typeof full.accountActionCategoryDetailView === 'function' ?
          full.accountActionCategoryDetailView(categoryId) : null);
      var expectedKind = full && typeof full.accountActionCategoryKind === 'function' ?
        full.accountActionCategoryKind(categoryId) : 'sign_in';
      var allowedState = kind === 'sign_out' ? accountState === 'signed_in' :
        accountState === 'signed_out' || accountState === 'pending' ||
        accountState === 'error';
      if (!adapter || !adapter.status().installed ||
          !adapter.status().detailViewsEnabled || !full ||
          !full.hasCommittedUtilityViews() ||
          expected !== detailId || expectedKind !== kind ||
          !knownDetail(detailId) || !account ||
          !allowedState) {
        accountActionError(kind, 'Sign-in unavailable. Reopen the Store.');
        rejected = bump(rejected);
        emitCategoryDiagnostic();
        return false;
      }
      if (nativeAccountEditBusy() ||
          (kind !== 'sign_out' && accountFieldPending()) ||
          (kind !== 'sign_out' && inPlace && accountInputSettling())) {
        rejected = bump(rejected);
        emitCategoryDiagnostic();
        return false;
      }
      currentDetail = detailId;
      // In-place Sign out needs the same nonce-bound status channel to prove
      // vault revocation before its account page can be replaced.
      if (!statusNonce) {
        accountActionError(kind,
          'Account status unavailable. Reopen the Store.');
        rejected = bump(rejected);
        emitCategoryDiagnostic();
        emitRouteDiagnostic();
        return false;
      }
      if (kind === 'sign_out' && inPlace) {
        var beforeSignOut = root.__kfcStoreNativeFormStateV1;
        if (statusRevision < 0 ||
            !validFormStatus(beforeSignOut) ||
            beforeSignOut.revision !== statusRevision ||
            beforeSignOut.signedOut !== false) {
          rejected = bump(rejected);
          emitCategoryDiagnostic();
          return false;
        }
      }
      if (inPlace && (typeof root.setTimeout !== 'function' ||
          typeof root.clearTimeout !== 'function' ||
          (kind === 'sign_out' ?
            typeof full.signOutPageViewId !== 'function' :
            typeof full.accountFormViewForDetail !== 'function')))
        return false;
      if (inPlace) {
        if (kind === 'sign_out') root.__kfcStoreSignOutFailedV1 = false;
        if (statusPolls >= 240) statusPolls = 0;
        formMode = kind === 'sign_out' ? 'sign_out' :
          kind.indexOf('register') === 0 ? 'register' : 'sign_in';
        formKind = kind;
        formTarget = kind === 'sign_out' ?
          full.signOutPageViewId(productForDetail(detailId)) || '' :
          full.accountFormViewForDetail(detailId, formMode) || '';
        if (!formTarget) return false;
        var latestForm = root.__kfcStoreNativeFormStateV1 || {};
        formBaseRevision = Math.max(statusRevision < 0 ? 0 : statusRevision,
          typeof latestForm.revision === 'number' ?
            latestForm.revision : 0);
        formEditingSeen = false;
        formRouteReady = true;
        if (kind === 'sign_in_submit' || kind === 'register_submit') {
          root.__kfcStoreNativeFormStateV1 = {
            v: 1, revision: formBaseRevision, mode: formMode,
            usernameEntered: latestForm.usernameEntered === true,
            passwordEntered: latestForm.passwordEntered === true,
            confirmEntered: latestForm.confirmEntered === true,
            phase: 'submitting', message: kind === 'register_submit' ?
              'Creating account...' : 'Signing in...'
          };
        }
        if (statusTimer !== null) {
          root.clearTimeout(statusTimer);
          statusTimer = null;
        }
        scheduleStatus(0);
      }
      if (!emit(kind, inPlace && kind !== 'sign_out')) {
        accountActionError(kind, 'Sign-in unavailable. Reopen the Store.');
        emitCategoryDiagnostic();
        // The native logger may have queued a marker before reporting an
        // exception. Never launch a second executor for that same press.
        return inPlace;
      }
      categoryFired = true;
      firedAccountState = accountState;
      firedCategory = categoryId;
      firedKind = kind;
      firedAt = Date.now();
      if (!inPlace &&
          typeof full.accountFormViewForDetail === 'function' &&
          typeof full.signOutPageViewId === 'function') {
        // Resume polling after a long idle Store session. The request cap is
        // for idle traffic, not a limit on later deliberate form actions.
        if (statusPolls >= 240) statusPolls = 0;
        formMode = kind === 'sign_out' ? 'sign_out' :
          kind.indexOf('register') === 0 ? 'register' : 'sign_in';
        formKind = kind;
        formTarget = kind === 'sign_out' ?
          full.signOutPageViewId(productForDetail(detailId)) || '' :
          full.accountFormViewForDetail(detailId, formMode) || '';
        var lastStatus = root.__kfcStoreNativeFormStateV1;
        formBaseRevision = Math.max(statusRevision < 0 ? 0 : statusRevision,
          validFormStatus(lastStatus) ? lastStatus.revision : 0);
        formEditingSeen = false;
        formRouteReady = false;
        if (kind === 'sign_out') root.__kfcStoreSignOutFailedV1 = false;
        if (kind === 'sign_in_submit' || kind === 'register_submit') {
          var priorForm = root.__kfcStoreNativeFormStateV1 || {};
          root.__kfcStoreNativeFormStateV1 = {
            v: 1, revision: formBaseRevision, mode: formMode,
            usernameEntered: priorForm.usernameEntered === true,
            passwordEntered: priorForm.passwordEntered === true,
            confirmEntered: priorForm.confirmEntered === true,
            phase: 'submitting', message: kind === 'register_submit' ?
              'Creating account...' : 'Signing in...'
          };
        }
        // The category fetch is still navigating to its action page. Give
        // that route time to mount before a completed IME status may replace
        // it with the refreshed form. The in-flight fetch is undisturbed.
        if (statusTimer !== null && typeof root.clearTimeout === 'function') {
          root.clearTimeout(statusTimer);
          statusTimer = null;
        }
        scheduleStatus(900, true);
      }
      categoryEmits = bump(categoryEmits);
      emitCategoryDiagnostic();
      emitRouteDiagnostic();
      return true;
    } catch (_) {
      errors = bump(errors);
      emitCategoryDiagnostic();
      return inPlace && categoryFired && firedCategory === categoryId &&
        firedKind === kind;
    }
  }
  function captureVisualLoader(req) {
    if (state !== 'armed' || typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606) return false;
    // #606 verifies the Store loader used for account navigation. #524 is an
    // optional legacy action hook and may already be cached or never import.
    table = req.m;
    storeRequire = req;
    state = 'captured';
    if (!systemNavigatorRef) {
      systemRefAttempted = false;
      try { systemRef(); } catch (_) { systemCaptureStage = 5; }
    }
    installSystemBackObserver();
    installAccountOpenUrl();
    captureLinkingOpenUrl(req);
    if (own(req.c, 524)) {
      if (req.c[524] && req.c[524].i === 524)
        decorate(req.c[524].exports);
      if (state !== 'ready') state = 'captured';
      return true;
    }
    if (typeof table[524] !== 'function') return true;
    priorFactory = table[524];
    factoryShim = function (module, exports, innerRequire) {
      if (table[524] === factoryShim) table[524] = priorFactory;
      var result = Reflect.apply(priorFactory, this,
        [module, exports, innerRequire]);
      if (state === 'captured') {
        decorate(module && module.exports);
        if (state !== 'ready') state = 'captured';
      }
      return result;
    };
    try {
      table[524] = factoryShim;
    } catch (_) { errors = bump(errors); }
    return true;
  }
  function finishBundle() { if (state === 'armed') state = 'entry_missed'; }
  function uninstall() {
    restoreSystemBackObserver();
    ++statusGeneration;
    stopStatusRequest();
    if (statusTimer !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(statusTimer);
    statusTimer = null;
    statusNonce = '';
    accountCacheDirty = false;
    formTarget = '';
    formKind = '';
    formRouteReady = true;
    fieldQuietUntil = 0;
    fieldQuietRevision = -1;
    if (openUrlModule && openUrlShim &&
        openUrlModule.OpenURL === openUrlShim)
      try { openUrlModule.OpenURL = priorOpenUrl; }
      catch (_) { errors = bump(errors); }
    openUrlModule = priorOpenUrl = openUrlShim = null;
    if (linkingModule && linkingOpenUrlShim &&
        linkingModule.openURL === linkingOpenUrlShim)
      try {
        if (linkingOpenUrlWasOwn)
          linkingModule.openURL = priorLinkingOpenUrl;
        else delete linkingModule.openURL;
      }
      catch (_) { errors = bump(errors); }
    linkingModule = priorLinkingOpenUrl = linkingOpenUrlShim = null;
    linkingOpenUrlWasOwn = false;
    if (table && linkingFactoryShim && table[11] === linkingFactoryShim)
      try { table[11] = priorLinkingFactory; }
      catch (_) { errors = bump(errors); }
    priorLinkingFactory = linkingFactoryShim = null;
    if (table && factoryShim && table[524] === factoryShim)
      try { table[524] = priorFactory; } catch (_) { errors = bump(errors); }
    if (exportsObject && executeShim &&
        exportsObject.executeActions === executeShim)
      try { exportsObject.executeActions = priorExecute; }
      catch (_) { errors = bump(errors); }
    nonce = '';
    currentDetail = '';
    categoryFired = false;
    firedCategory = firedKind = '';
    storeRequire = null;
    state = 'stopped';
  }
  function status() {
    return {state: state, presses: presses, rejected: rejected,
      errors: errors, detailTracked: !!currentDetail,
      categoryRequests: categoryRequests, categoryEmits: categoryEmits,
      categoryDiagnosticSequence: categoryDiagnosticSequence,
      navigationRequireReady: !!storeRequire,
      statusFetchAttempts: statusFetchAttempts,
      statusResponses: statusResponses, statusFailures: statusFailures,
      statusTimeouts: statusTimeouts, statusStranded: statusStranded,
      installArmResponses: installArmResponses,
      installArmAccepted: installArmAccepted,
      installArmRejected: installArmRejected,
      installArmReplayOutcome: installArmReplayOutcome,
      installArmReplayAttempts: installArmReplayAttempts,
      routeAttempts: routeAttempts, routeSuccesses: routeSuccesses,
      routeMissingRequire: routeMissingRequire,
      routeStackMisses: routeStackMisses,
      openUrlShape: openUrlShape,
      openUrlInstalled: !!(openUrlModule &&
        openUrlModule.OpenURL === openUrlShim),
      linkingOpenUrlInstalled: !!(linkingModule &&
        linkingModule.openURL === linkingOpenUrlShim),
      openUrlHandled: openUrlHandled,
      openUrlDelegated: openUrlDelegated,
      systemCaptureStage: systemCaptureStage,
      systemRefLive: !!(systemNavigatorRef &&
        systemNavigatorRef.current)};
  }
  root[slot] = {arm: arm, captureVisualLoader: captureVisualLoader,
    finishBundle: finishBundle, pressFromCategoryFetch: pressFromCategoryFetch,
    cancelFormFromBack: cancelFormFromBack,
    uninstall: uninstall, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
