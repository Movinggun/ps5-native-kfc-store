/* Inert until the native host arms the exact-HBC mode or the explicit
 * native-gated mode with a per-helper-epoch press capability. It observes
 * the Store action dispatcher and requires the exact active game detail.
 * It never calls the installer, fetches a ticket, or exposes the helper key.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreInstallPressObserverV1';
  if (!root || root[slot]) return;
  var otaSha256 = '88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb';
  var productPattern = /^KF0000-KFCB00000_00-[0-9A-F]{16}$/;
  var capabilityPattern = /^[0-9a-f]{32}$/;
  var epochPattern = /^[0-9a-f]{16}$/;
  var state = 'idle';
  var gateMode = 0;
  var capability = '';
  var epochHex = '';
  var allowed = null;
  var retained = null;
  var table = null;
  var priorFactory = null;
  var factoryShim = null;
  var storeRequire = null;
  var actionExport = null;
  var priorExecute = null;
  var executeShim = null;
  var systemNavigatorRef = null;
  var systemCaptureAttempts = 0;
  var calls = 0;
  var presses = 0;
  var rejected = 0;
  var errors = 0;
  var sequence = 0;
  var readyReported = false;
  var confirmations = null;
  var details = null;
  var statusNonce = '';
  var pendingProduct = '';
  var pendingKind = '';
  var rejectedProduct = '';
  var tracking = false;
  var pressGeneration = 0;
  var completedProducts = [];
  // Keep a bounded history even after a proven uninstall removes the current
  // completion tombstone. If the proof disappears, a stale Store detail must
  // not offer another install from the old completed session.
  var completedHistory = [];
  var reinstallableProducts = [];
  var statusTimer = null;
  var pendingTimeout = null;
  var feedbackTimer = null;
  var blockedRefreshTimer = null;
  var backTimer = null;
  var statusObserved = false;
  var statusInFlight = false;
  var statusRequestId = 0;
  var statusWatchdog = null;
  var statusController = null;
  var statusStranded = 0;
  var statusOpenRequests = 0;
  // A timed-out fetch may never settle, even after abort(). Keep counting
  // those promises and allow only bounded, account-triggered recovery reads.
  var statusRecoveryPending = false;
  var statusRecoveryHealthy = false;
  var nextStatusRecoveryAt = 0;
  var statusLifecycle = 0;
  var maxStatusStranded = 4;
  var statusRecoveryBackoffMs = 30000;
  var statusTimeouts = 0;
  var statusPolls = 0;
  var statusSettles = 0;
  var statusFailures = 0;
  var statusHeartbeat = 0;
  var statusDiagnosticEmissions = 0;
  var statusDiagnosticTimer = null;
  var completedProgressSlot = '__kfcStoreLastCompletedProgressV1';
  var completedProgressLifetimeMs = 120000;
  var lastRendered = '';
  var lastDecisionPhase = '';
  var lastRefreshedReinstallableProducts = [];
  var lastActiveMilestone = '';
  var duplicatePresses = 0;
  var selectedProducts = 0;
  var routeFallbacks = 0;
  var lastGateReason = 0;
  var dispatchingAttempts = 0;
  var dispatchingShown = false;
  var dispatchingRefreshes = 0;
  var lateArmNonce = '';
  var lateArmTimer = null;
  var lateArmWatchdog = null;
  var lateArmController = null;
  var lateArmInFlight = false;
  var lateArmRequestId = 0;
  var lateArmGeneration = 0;
  var lateArmOpenRequests = 0;
  var lateArmPolls = 0;
  var lateArmAccepted = 0;
  var lateArmReplayOutcome = 9;

  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function bump(value) { return value < 65535 ? value + 1 : 65535; }
  function stopLateArm() {
    ++lateArmGeneration;
    ++lateArmRequestId;
    if (lateArmTimer !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(lateArmTimer);
    if (lateArmWatchdog !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(lateArmWatchdog);
    lateArmTimer = null;
    lateArmWatchdog = null;
    if (lateArmController) try { lateArmController.abort(); } catch (_) {}
    lateArmController = null;
    lateArmInFlight = false;
    lateArmNonce = '';
  }
  function scheduleLateArm(delay) {
    if (!lateArmNonce || lateArmTimer !== null ||
        typeof root.setTimeout !== 'function') return;
    lateArmTimer = root.setTimeout(function () {
      lateArmTimer = null;
      pollLateArm();
    }, delay);
  }
  function replayLateArm() {
    if (state === 'ready' || state === 'captured') {
      stopLateArm();
      return;
    }
    if (state !== 'armed') {
      stopLateArm();
      return;
    }
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (bgs && typeof bgs.replayInstallObserver === 'function') {
      try {
        var outcome = bgs.replayInstallObserver();
        if (typeof outcome === 'number' && Math.floor(outcome) === outcome &&
            outcome >= 0 && outcome <= 4) lateArmReplayOutcome = outcome;
      } catch (_) { errors = bump(errors); }
    }
    if (state === 'ready' || state === 'captured') stopLateArm();
    else scheduleLateArm(250);
  }
  function pollLateArm() {
    if (!lateArmNonce) return;
    if (state !== 'idle') {
      replayLateArm();
      return;
    }
    if (lateArmInFlight || lateArmOpenRequests >= 2 ||
        typeof root.fetch !== 'function') return;
    lateArmInFlight = true;
    lateArmPolls = bump(lateArmPolls);
    var generation = lateArmGeneration;
    var requestId = ++lateArmRequestId;
    var open = false;
    var timedOut = false;
    function current() {
      return generation === lateArmGeneration &&
        requestId === lateArmRequestId && !!lateArmNonce;
    }
    function settled() {
      if (open) {
        open = false;
        if (lateArmOpenRequests > 0) --lateArmOpenRequests;
      }
      if (!current() || !lateArmInFlight) return false;
      if (lateArmWatchdog !== null && typeof root.clearTimeout === 'function')
        root.clearTimeout(lateArmWatchdog);
      lateArmWatchdog = null;
      lateArmController = null;
      lateArmInFlight = false;
      return true;
    }
    try {
      var options = {method: 'GET', credentials: 'omit', cache: 'no-store'};
      if (typeof root.AbortController === 'function') {
        lateArmController = new root.AbortController();
        options.signal = lateArmController.signal;
      }
      var response = root.fetch(
        'http://127.0.0.1:19182/kfc-store-account/v1/' + lateArmNonce,
        options);
      if (!response || typeof response.then !== 'function')
        throw new Error('install-arm-fetch');
      open = true;
      ++lateArmOpenRequests;
      if (typeof root.setTimeout === 'function')
        lateArmWatchdog = root.setTimeout(function () {
          if (!current() || !lateArmInFlight) return;
          lateArmWatchdog = null;
          timedOut = true;
          ++lateArmRequestId;
          lateArmInFlight = false;
          var controller = lateArmController;
          lateArmController = null;
          if (controller) try { controller.abort(); } catch (_) {}
          if (lateArmOpenRequests < 2) scheduleLateArm(750);
        }, 2500);
      response.then(function (value) {
        if (!current()) return null;
        if (!value || value.status !== 200 ||
            typeof value.json !== 'function')
          throw new Error('install-arm-response');
        return value.json();
      }).then(function (value) {
        if (!settled()) return;
        var arm = value && value.installArm;
        var account = value && value.account;
        if (!value || value.v !== 1 || !account ||
            account.state !== 'signed_in' || !arm || arm.v !== 1 ||
            !epochPattern.test(arm.epochHex) ||
            !capabilityPattern.test(arm.capability) ||
            !Array.isArray(arm.productIds)) {
          scheduleLateArm(350);
          return;
        }
        if (!armShapeAndNativeConfirmation({
            shapeAndNativeConfirmationVerified: true,
            capability: arm.capability, epochHex: arm.epochHex,
            productIds: arm.productIds}) ||
            !setStatusNonce(lateArmNonce)) {
          errors = bump(errors);
          stopLateArm();
          return;
        }
        lateArmAccepted = bump(lateArmAccepted);
        replayLateArm();
      }, function () {
        if (settled() && !timedOut) scheduleLateArm(750);
      });
    } catch (_) {
      errors = bump(errors);
      if (settled()) scheduleLateArm(750);
    }
  }
  function startLateArm(nonce) {
    if (!capabilityPattern.test(nonce) || state === 'stopped') return false;
    if (state === 'ready') return true;
    if (lateArmNonce && lateArmNonce !== nonce) stopLateArm();
    lateArmNonce = nonce;
    if (state === 'armed' || state === 'captured') {
      if (!statusNonce) setStatusNonce(nonce);
      replayLateArm();
    } else if (state === 'idle') scheduleLateArm(0);
    return true;
  }
  function nextPressSequence() {
    // The Store can create a new JS realm without restarting the native
    // helper. A local counter would then replay 1 against its live channel.
    // Millisecond wall time leaves 10 low bits for presses in one realm.
    // Invalid/backward time in a new realm fails the native replay gate.
    var now = Date.now();
    if (typeof now !== 'number' || !isFinite(now) || now < 1 ||
        now > 8796093022206) return 0;
    var clockSequence = Math.floor(now) * 1024;
    var next = Math.max(sequence + 1, clockSequence);
    return next <= 9007199254740991 ? next : 0;
  }
  function hex16(value) {
    return ('0000000000000000' + value.toString(16)).slice(-16);
  }
  function detailViewId(product) {
    var suffix = product.slice(-16).toLowerCase();
    return suffix.slice(0, 8) + '-' + suffix.slice(8, 12) + '-8' +
      suffix.slice(12, 15) + '-8' + suffix.slice(15) +
      '00-4b4643444554';
  }
  function confirmationViewId(product) {
    return detailViewId(product).slice(0, 24) + '4b4643494e53';
  }
  function ownValue(object, key) {
    if (!object || (typeof object !== 'object' &&
        typeof object !== 'function')) return null;
    var descriptor = Object.getOwnPropertyDescriptor(object, key);
    return descriptor && own(descriptor, 'value') ? descriptor.value : null;
  }
  function captureSystemRef() {
    if (systemNavigatorRef || systemCaptureAttempts >= 2) return;
    ++systemCaptureAttempts;
    try {
      // The system App's fourth child carries its mounted Navigator ref.
      // Capture it before OTA #606 can replace global.application.
      var app = ownValue(ownValue(root, 'application'), 'default');
      if (typeof app !== 'function') return;
      var element = Reflect.apply(app, undefined, []);
      for (var i = 0; i < 4; ++i)
        element = ownValue(ownValue(element, 'props'), 'children');
      var ref = ownValue(element, 'ref');
      if (ref && typeof ref === 'object' && own(ref, 'current'))
        systemNavigatorRef = ref;
    } catch (_) { errors = bump(errors); }
  }
  function linkText(link) {
    if (typeof link === 'string') return link;
    if (link && typeof link === 'object' && !Array.isArray(link) &&
        link.type === 'EMS_VIEW' && typeof link.id === 'string')
      return 'EMS_VIEW:' + link.id;
    return '';
  }
  function activeTop(nav) {
    var routes = nav && nav.routes;
    var index = nav && nav.index;
    return Array.isArray(routes) && routes.length >= 1 &&
      routes.length <= 64 && typeof index === 'number' &&
      Math.floor(index) === index && index >= 0 &&
      index === routes.length - 1 ? routes[index] : null;
  }
  function knownKfcProduct(top) {
    if (!top || top.routeName !== 'StandaloneView' ||
        typeof top.key !== 'string' || !top.key || top.key.length > 100)
      return '';
    var link = linkText(top.params && top.params.link);
    if (link.slice(0, 9) !== 'EMS_VIEW:') return '';
    var id = link.slice(9);
    if (details && own(details, id)) return details[id];
    if (confirmations && own(confirmations, id)) return confirmations[id];
    if (retained) for (var product in retained)
      if (own(retained, product) &&
          (id === detailViewId(product) ||
           id === confirmationViewId(product))) return product;
    return '';
  }
  function currentProgressRoute(product) {
    var system = systemNavigatorRef && systemNavigatorRef.current;
    var top = activeTop(system && (system._navState ||
      (system.state && system.state.nav)));
    var cached = storeRequire && storeRequire.c && storeRequire.c[86];
    var service = cached && cached.i === 86 && cached.exports &&
      cached.exports.NavigationService;
    var ota = service && service.navigatorRef &&
      service.navigatorRef.current;
    var otaTop = activeTop(ota && ota.state && ota.state.nav);
    if (top && top.routeName !== 'Main') {
      var systemProduct = knownKfcProduct(top);
      var otaLink = linkText(otaTop && otaTop.params && otaTop.params.link);
      // After Back, the system ref can retain a prior KFC detail while OTA
      // owns the newly opened detail. Accept only that exact second product.
      // An unrelated system page or a same-product progress page never falls
      // through to a cached OTA route.
      if (product && systemProduct && systemProduct !== product && otaTop &&
          otaTop.routeName === 'StandaloneView' &&
          (otaLink === 'EMS_VIEW:' + detailViewId(product) ||
           otaLink === 'EMS_VIEW:' + confirmationViewId(product)) &&
          typeof otaTop.key === 'string' && otaTop.key &&
          otaTop.key.length <= 100) {
        routeFallbacks = bump(routeFallbacks);
        return {ref: ota, top: otaTop};
      }
      return {ref: system, top: top};
    }
    return {ref: ota, top: otaTop};
  }
  function replaceProgress(product, viewKey) {
    var route = currentProgressRoute(product);
    var ref = route.ref;
    var top = route.top;
    var detailLink = 'EMS_VIEW:' + detailViewId(product);
    var progressLink = 'EMS_VIEW:' + confirmationViewId(product);
    var link = linkText(top && top.params && top.params.link);
    if (!ref || typeof ref.dispatch !== 'function' || !top ||
        top.routeName !== 'StandaloneView' ||
        (link !== detailLink && link !== progressLink) ||
        typeof top.key !== 'string' || !top.key || top.key.length > 100 ||
        (link === progressLink &&
         lastRendered === product + ':' + viewKey)) return false;
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (!bgs || typeof bgs.refreshInstallViews !== 'function' ||
        bgs.refreshInstallViews(product) !== true) return false;
    var params = {link: progressLink, isInternalDeeplink: true};
    if (top.params.exitOnBack === true) params.exitOnBack = true;
    try {
      var result = Reflect.apply(ref.dispatch, ref, [{
        type: 'Navigation/REPLACE', key: top.key,
        routeName: 'StandaloneView', params: params, immediate: true
      }]);
      if (result === false) return false;
      lastRendered = product + ':' + viewKey;
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function refreshPendingOnMountedDetail(product, kind) {
    var route = currentProgressRoute(product);
    var ref = route.ref;
    var top = route.top;
    var link = 'EMS_VIEW:' + detailViewId(product);
    if (!ref || typeof ref.dispatch !== 'function' || !top ||
        top.routeName !== 'StandaloneView' ||
        linkText(top.params && top.params.link) !== link ||
        typeof top.key !== 'string' || !top.key || top.key.length > 100)
      return false;
    // This refreshes the existing detail after a press or a read-only native
    // dispatching status. It never claims the installer accepted the job.
    if (kind === 'install') root.__kfcStoreInstallStateV1 =
      {state: 'submitting', productId: product};
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (!bgs || typeof bgs.refreshInstallViews !== 'function' ||
        bgs.refreshInstallViews(product) !== true) return false;
    var params = {link: link, isInternalDeeplink: true};
    if (top.params.exitOnBack === true) params.exitOnBack = true;
    try {
      return Reflect.apply(ref.dispatch, ref, [{
        type: 'Navigation/REPLACE', key: top.key,
        routeName: 'StandaloneView', params: params, immediate: true
      }]) !== false;
    } catch (_) { errors = bump(errors); return false; }
  }
  function refreshBlockedDetail(product) {
    if (blockedRefreshTimer !== null ||
        typeof root.setTimeout !== 'function') return;
    blockedRefreshTimer = root.setTimeout(function () {
      blockedRefreshTimer = null;
      if (!pendingProduct || pendingProduct === product ||
          !exactDetailRoute(product)) return;
      var route = currentProgressRoute(product);
      var ref = route.ref;
      var top = route.top;
      var link = 'EMS_VIEW:' + detailViewId(product);
      if (!ref || typeof ref.dispatch !== 'function' || !top ||
          top.routeName !== 'StandaloneView' ||
          linkText(top.params && top.params.link) !== link ||
          typeof top.key !== 'string' || !top.key ||
          top.key.length > 100) return;
      var bgs = root.__kfcStoreBgsAdapterV1;
      if (!bgs || typeof bgs.refreshAccountViews !== 'function' ||
          bgs.refreshAccountViews() !== true) return;
      var params = {link: link, isInternalDeeplink: true};
      if (top.params.exitOnBack === true) params.exitOnBack = true;
      try {
        Reflect.apply(ref.dispatch, ref, [{
          type: 'Navigation/REPLACE', key: top.key,
          routeName: 'StandaloneView', params: params, immediate: true
        }]);
      } catch (_) { errors = bump(errors); }
    }, 0);
  }
  function validStatus(value) {
    var states = ['unavailable', 'ready', 'accepted', 'transferring',
      'finalizing', 'completed', 'failed', 'uncertain', 'dispatching'];
    var hasReceipt = value && own(value, 'pressReceipt');
    if (!value || typeof value !== 'object' || Array.isArray(value) ||
        Object.keys(value).length !== (hasReceipt ? 11 : 10) ||
        value.v !== 1 ||
        typeof value.queueOpen !== 'boolean' ||
        !Array.isArray(value.queue) || value.queue.length > 64 ||
        !Array.isArray(value.completedProductIds) ||
        value.completedProductIds.length > 32 ||
        !Array.isArray(value.reinstallableProductIds) ||
        value.reinstallableProductIds.length > 32) return false;
    if (hasReceipt && value.pressReceipt !== null) {
      var receipt = value.pressReceipt;
      if (!receipt || typeof receipt !== 'object' ||
          Array.isArray(receipt) || Object.keys(receipt).length !== 2 ||
          typeof receipt.sequence !== 'string' ||
          !/^[0-9a-f]{16}$/.test(receipt.sequence) ||
          (receipt.state !== 'queued' && receipt.state !== 'rejected'))
        return false;
    }
    var seen = Object.create(null);
    for (var i = 0; i < value.queue.length; ++i) {
      var item = value.queue[i];
      if (!item || typeof item !== 'object' || Array.isArray(item) ||
          Object.keys(item).length !== 2 ||
          !productPattern.test(item.productId) ||
          (!allowed[item.productId] && !retained[item.productId]) ||
          (item.productId === value.productId &&
           value.state !== 'failed' &&
           !(value.state === 'completed' &&
             value.completedProductIds.indexOf(item.productId) !== -1)) ||
          own(seen, item.productId) ||
          item.position !== i + 1) return false;
      seen[item.productId] = true;
    }
    var completedSeen = Object.create(null);
    for (var j = 0; j < value.completedProductIds.length; ++j) {
      var completed = value.completedProductIds[j];
      if (typeof completed !== 'string' || !productPattern.test(completed) ||
          own(completedSeen, completed)) return false;
      completedSeen[completed] = true;
    }
    var rearmSeen = Object.create(null);
    for (var j = 0; j < value.reinstallableProductIds.length; ++j) {
      var rearm = value.reinstallableProductIds[j];
      if (typeof rearm !== 'string' || !productPattern.test(rearm) ||
          (!allowed[rearm] && !retained[rearm]) ||
          !own(completedSeen, rearm) || own(rearmSeen, rearm))
        return false;
      rearmSeen[rearm] = true;
    }
    return states.indexOf(value.state) !== -1 &&
      typeof value.productId === 'string' &&
      (!value.productId || (productPattern.test(value.productId) &&
         (allowed[value.productId] || retained[value.productId]))) &&
      typeof value.progress === 'number' && isFinite(value.progress) &&
      Math.floor(value.progress) === value.progress &&
      value.progress >= 0 && value.progress <= 100 &&
      typeof value.bytes === 'number' && isFinite(value.bytes) &&
      Math.floor(value.bytes) === value.bytes && value.bytes >= 0 &&
      typeof value.total === 'number' && isFinite(value.total) &&
      Math.floor(value.total) === value.total && value.total >= value.bytes &&
      value.total <= 9007199254740991;
  }
  function eligibleReinstallable(value) {
    var active = ['dispatching', 'accepted', 'transferring', 'finalizing',
      'uncertain'].indexOf(value.state) !== -1 ? value.productId : '';
    var result = [];
    for (var i = 0; i < value.reinstallableProductIds.length; ++i) {
      var id = value.reinstallableProductIds[i];
      // A stale probe may race a new native submission. Keep the status poll,
      // but never let its old absence proof re-enable an active or queued ID.
      if (id !== active && id !== pendingProduct &&
          !queuedPosition(value, id)) result.push(id);
    }
    return result;
  }
  function scheduleStatus(delay) {
    if (!tracking || !statusNonce || statusTimer !== null ||
        typeof root.setTimeout !== 'function') return;
    statusTimer = root.setTimeout(function () {
      statusTimer = null;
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
    ++statusLifecycle;
    ++statusRequestId;
    clearStatusWatchdog();
    if (statusController) try { statusController.abort(); } catch (_) {}
    statusController = null;
    statusInFlight = false;
    // Timed-out promises from earlier nonces can still be unresolved in this
    // JS realm. Preserve their count across native rearming and uninstall.
    statusRecoveryPending = false;
    statusRecoveryHealthy = false;
    if (statusStranded < 2) nextStatusRecoveryAt = 0;
  }
  function showUnconfirmedStatus() {
    var display = root.__kfcStoreInstallStateV1;
    if (pendingProduct && pendingKind === 'queue' && display &&
        display.pendingProductId === pendingProduct) {
      display.pendingPhase = 'checking';
    } else if (pendingProduct && pendingKind === 'install') {
      root.__kfcStoreInstallStateV1 =
        {state: 'checking', productId: pendingProduct};
    } else if (display && display.queueOpen === true) {
      display.queueOpen = false;
    }
    // A loopback timeout is not a new install decision. Keep the native
    // action gate closed, then let the next verified status repaint the
    // catalog. Rebuilding every detail while ShellUI is busy compounds a
    // transient status outage and can disturb the mounted progress route.
    if (pendingProduct && exactDetailRoute(pendingProduct))
      refreshPendingOnMountedDetail(pendingProduct,
        pendingKind === 'queue' ? 'queue' : 'checking');
  }
  function stopStatusDiagnostic() {
    if (statusDiagnosticTimer !== null &&
        typeof root.clearInterval === 'function')
      root.clearInterval(statusDiagnosticTimer);
    statusDiagnosticTimer = null;
  }
  function emitStatusDiagnostic() {
    if (!tracking || !statusNonce || statusDiagnosticEmissions >= 360) {
      stopStatusDiagnostic();
      return;
    }
    statusHeartbeat = bump(statusHeartbeat);
    statusDiagnosticEmissions += 1;
    try {
      if (root.console && typeof root.console.warn === 'function')
        root.console.warn('kfcis1|' + statusHeartbeat + '|' +
          statusPolls + '|' + statusSettles + '|' + statusFailures + '|' +
          (statusInFlight ? 1 : 0) + '|' + (statusTimer !== null ? 1 : 0));
    } catch (_) {}
    if (statusDiagnosticEmissions >= 360) stopStatusDiagnostic();
  }
  function startStatusDiagnostic() {
    if (statusDiagnosticTimer !== null || !tracking || !statusNonce ||
        statusDiagnosticEmissions >= 360 ||
        typeof root.setInterval !== 'function' ||
        typeof root.clearInterval !== 'function') return;
    try { statusDiagnosticTimer = root.setInterval(emitStatusDiagnostic, 5000); }
    catch (_) { statusDiagnosticTimer = null; }
  }
  function queuedPosition(value, product) {
    for (var i = 0; i < value.queue.length; ++i)
      if (value.queue[i].productId === product)
        return value.queue[i].position;
    return 0;
  }
  function acknowledgePending() {
    if (pendingTimeout !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(pendingTimeout);
    pendingTimeout = null;
    pendingProduct = '';
    pendingKind = '';
    statusObserved = true;
  }
  function reconcilePendingFromDisplay() {
    if (!pendingProduct) return;
    var display = root.__kfcStoreInstallStateV1;
    // The request-local submitting/checking object has no queue snapshot.
    // A later native pre-BGS display may prove the exact old product was
    // accepted or queued even when this observer missed its HTTP status.
    if (!display || typeof display !== 'object' ||
        typeof display.queueOpen !== 'boolean' ||
        !Array.isArray(display.queue) || display.queue.length > 64) return;
    var active = display.productId === pendingProduct &&
      ['accepted', 'transferring', 'finalizing', 'completed', 'failed',
       'uncertain'].indexOf(display.state) !== -1;
    if (active || queuedPosition(display, pendingProduct) > 0)
      acknowledgePending();
  }
  function mountedProgressProduct() {
    var display = root.__kfcStoreInstallStateV1;
    var route = currentProgressRoute(display && display.productId);
    var top = route.top;
    if (!top || top.routeName !== 'StandaloneView') return '';
    var link = linkText(top.params && top.params.link);
    for (var product in allowed)
      if (own(allowed, product) &&
          link === 'EMS_VIEW:' + confirmationViewId(product)) return product;
    for (product in retained)
      if (own(retained, product) &&
          link === 'EMS_VIEW:' + confirmationViewId(product)) return product;
    return '';
  }
  function pollStatus() {
    if (!tracking || !statusNonce || statusInFlight ||
        statusOpenRequests >= maxStatusStranded ||
        (statusStranded >= 2 && !statusRecoveryHealthy &&
         !statusRecoveryPending) ||
        typeof root.fetch !== 'function') return;
    statusRecoveryPending = false;
    statusInFlight = true;
    statusPolls = bump(statusPolls);
    var generation = pressGeneration;
    var lifecycle = statusLifecycle;
    var requestId = ++statusRequestId;
    var timedOut = false;
    var openRequest = false;
    var currentRequest = function () {
      return requestId === statusRequestId;
    };
    var settleRequest = function () {
      if (!currentRequest() || !statusInFlight) return false;
      clearStatusWatchdog();
      statusController = null;
      statusInFlight = false;
      statusSettles = bump(statusSettles);
      return true;
    };
    var lateSettled = function () {
      if (openRequest) {
        openRequest = false;
        if (statusOpenRequests > 0) --statusOpenRequests;
      }
      if (!timedOut) return;
      if (statusStranded > 0) --statusStranded;
      statusSettles = bump(statusSettles);
      if (lifecycle === statusLifecycle && tracking && statusNonce &&
          !statusInFlight &&
          (statusStranded < 2 || statusRecoveryHealthy) &&
          statusTimer === null) scheduleStatus(0);
    };
    try {
      var options = {method: 'GET', credentials: 'omit',
        cache: 'no-store'};
      if (typeof root.AbortController === 'function') {
        try {
          statusController = new root.AbortController();
          options.signal = statusController.signal;
        } catch (_) { statusController = null; }
      }
      var response = root.fetch(
        'http://127.0.0.1:19182/kfc-store-install/v1/' + statusNonce,
        options);
      if (!response || typeof response.then !== 'function')
        throw new Error('install-status-fetch');
      openRequest = true;
      ++statusOpenRequests;
      if (typeof root.setTimeout === 'function' &&
          typeof root.clearTimeout === 'function')
        statusWatchdog = root.setTimeout(function () {
          if (!currentRequest() || !statusInFlight) return;
          statusWatchdog = null;
          timedOut = true;
          ++statusStranded;
          if (statusStranded >= 2) {
            statusRecoveryHealthy = false;
            nextStatusRecoveryAt = Date.now() +
              statusRecoveryBackoffMs;
          }
          statusTimeouts = bump(statusTimeouts);
          ++statusRequestId;
          statusInFlight = false;
          var controller = statusController;
          statusController = null;
          if (controller) try { controller.abort(); } catch (_) {}
          statusFailures = bump(statusFailures);
          showUnconfirmedStatus();
          if (statusStranded < 2) scheduleStatus(500);
        }, 2500);
      response.then(function (value) {
        if (!currentRequest()) return null;
        if (!value || value.status !== 200 ||
            typeof value.json !== 'function')
          throw new Error('install-status-response');
        return value.json();
      }).then(function (value) {
        if (!currentRequest()) return;
        if (!validStatus(value)) throw new Error('install-status-shape');
        if (!settleRequest()) return;
        statusRecoveryHealthy = true;
        if (generation !== pressGeneration) {
          scheduleStatus(0);
          return;
        }
        // A later read can fail its account or scene gate even though native
        // KFCQS already proved this install completed. Preserve only that
        // historical progress fact; the live install and queue gates below
        // still follow the new native status and fail closed.
        var account = root.__kfcStoreAccountStateV1;
        var accountId = account && typeof account.consoleId === 'string' ?
          account.consoleId : '';
        var completedProof = root[completedProgressSlot];
        if (completedProof &&
            (account && account.state === 'signed_out' ||
             accountId && accountId !== completedProof.consoleId ||
             value.reinstallableProductIds.indexOf(
               completedProof.productId) !== -1 ||
             value.productId === completedProof.productId &&
               ['dispatching', 'accepted', 'transferring', 'finalizing',
                'failed', 'uncertain'].indexOf(value.state) !== -1)) {
          root[completedProgressSlot] = null;
        }
        if (value.state === 'completed' && value.productId &&
            value.reinstallableProductIds.indexOf(value.productId) === -1 &&
            account && account.state === 'signed_in' && accountId &&
            (!completedProof ||
             completedProof.consoleId === accountId &&
               completedProof.productId !== value.productId)) {
          root[completedProgressSlot] = {
            productId: value.productId, consoleId: accountId,
            expiresAt: Date.now() + completedProgressLifetimeMs
          };
        }
        statusFailures = 0;
        var nativeRejected = !!pendingProduct &&
          value.pressReceipt && value.pressReceipt.state === 'rejected' &&
          value.pressReceipt.sequence === hex16(sequence);
        if (nativeRejected) {
          rejectedProduct = pendingProduct;
          acknowledgePending();
        }
        var acknowledged = pendingProduct &&
          ((value.productId === pendingProduct &&
            ['accepted', 'transferring', 'finalizing', 'completed',
             'failed', 'uncertain'].indexOf(value.state) !== -1) ||
           queuedPosition(value, pendingProduct) > 0) ? pendingProduct : '';
        if (acknowledged) {
          acknowledgePending();
        }
        if (rejectedProduct &&
            ((value.productId === rejectedProduct &&
              ['accepted', 'transferring', 'finalizing', 'completed']
                .indexOf(value.state) !== -1) ||
             queuedPosition(value, rejectedProduct) > 0))
          rejectedProduct = '';
        // A status for the previous job cannot replace this unacknowledged
        // install's Starting/Checking page, even if it is terminal.
        if (pendingProduct && pendingKind === 'install' &&
            !acknowledged) {
          if (value.state === 'dispatching' &&
              value.productId === pendingProduct &&
              !dispatchingShown && dispatchingAttempts < 3) {
            ++dispatchingAttempts;
            if (refreshPendingOnMountedDetail(pendingProduct, 'install')) {
              dispatchingShown = true;
              dispatchingRefreshes = bump(dispatchingRefreshes);
            }
          }
          scheduleStatus(statusPolls < 12 ? 500 : 750);
          return;
        }
        reinstallableProducts = eligibleReinstallable(value);
        completedHistory = value.completedProductIds.slice(0);
        if (value.state === 'completed' && value.productId) {
          if (completedHistory.indexOf(value.productId) === -1) {
            completedHistory.push(value.productId);
            if (completedHistory.length > 32) completedHistory.shift();
          }
        }
        completedProducts = completedHistory.filter(function (id) {
          return reinstallableProducts.indexOf(id) === -1;
        });
        var previous = root.__kfcStoreInstallStateV1 || {};
        // The native pre-BGS hint replaces the whole display object and has
        // no queue fields. Recover its cached detail even when the native
        // decision is identical to the last poll in this JS session.
        var displayGateChanged = previous.queueOpen !== value.queueOpen ||
          !Array.isArray(previous.queue);
        var display = {
          state: value.state, productId: value.productId,
          progress: value.progress, bytes: value.bytes, total: value.total,
          queueOpen: value.queueOpen, queue: value.queue,
          completedProductIds: completedProducts.slice(0),
          reinstallableProductIds: reinstallableProducts.slice(0),
          rejectedProductId: rejectedProduct
        };
        if (pendingProduct && pendingKind === 'queue') {
          display.pendingProductId = pendingProduct;
          display.pendingKind = 'queue';
          display.pendingPhase = previous.pendingPhase || 'submitting';
        }
        root.__kfcStoreInstallStateV1 = display;
        var decisionState = ['accepted', 'transferring', 'finalizing']
          .indexOf(value.state) !== -1 ? 'active' : value.state;
        var decisionPhase = decisionState + ':' + value.productId + ':' +
          value.queueOpen + ':' +
          value.queue.map(function (item) {
            return item.productId + ':' + item.position;
          }).join(',') + ':' + completedProducts.join(',') + ':' +
          reinstallableProducts.join(',') + ':' +
          pendingProduct + ':' + rejectedProduct;
        var adapter = root.__kfcStoreBgsAdapterV1;
        if ((decisionPhase !== lastDecisionPhase || displayGateChanged) &&
            adapter &&
            typeof adapter.refreshAccountViews === 'function' &&
            adapter.refreshAccountViews() === true) {
          lastDecisionPhase = decisionPhase;
          var newReinstallable = reinstallableProducts.filter(function (id) {
            return lastRefreshedReinstallableProducts.indexOf(id) === -1;
          });
          lastRefreshedReinstallableProducts = reinstallableProducts.slice(0);
          if (!pendingProduct && !acknowledged) {
            if (nativeRejected || displayGateChanged ||
                (!statusObserved && value.state === 'ready'))
              refreshCurrentDetail();
            else if (newReinstallable.length)
              refreshCurrentDetail(newReinstallable);
          }
        }
        var milestone = value.productId + ':' + value.state + ':' +
          Math.floor(value.progress / 10);
        // Only native KFCQS status can claim acceptance, queueing or completion.
        // The route replacement updates an existing progress view in place.
        var viewed = acknowledged || mountedProgressProduct();
        var rendered = false;
        if (viewed) {
          var position = queuedPosition(value, viewed);
          var bucket = Math.floor(value.progress / 10);
          rendered = replaceProgress(viewed,
            value.state + ':' + value.productId + ':' +
            bucket + ':queue:' + position + ':' + value.queueOpen);
        }
        if (value.productId && milestone !== lastActiveMilestone &&
            (viewed !== value.productId || !rendered) && adapter &&
            typeof adapter.refreshInstallViews === 'function' &&
            adapter.refreshInstallViews(value.productId) === true)
          lastActiveMilestone = milestone;
        else if (value.productId && viewed === value.productId && rendered)
          lastActiveMilestone = milestone;
        var activeJob = !!pendingProduct || value.queue.length > 0 ||
          ['accepted', 'transferring', 'finalizing'].indexOf(value.state)
            !== -1;
        scheduleStatus(activeJob ? 750 :
          (statusObserved ? 2000 : (statusPolls < 12 ? 500 : 2000)));
      }).catch(function () {
        if (!settleRequest() && !currentRequest()) return;
        statusFailures = bump(statusFailures);
        if (statusStranded >= 2) {
          statusRecoveryHealthy = false;
          nextStatusRecoveryAt = Date.now() + statusRecoveryBackoffMs;
        }
        if (statusFailures >= 3 && root.__kfcStoreInstallStateV1 &&
            root.__kfcStoreInstallStateV1.queueOpen === true) {
          root.__kfcStoreInstallStateV1.queueOpen = false;
          // The failed read cannot justify replacing all Store views. A
          // successful poll will refresh them from authoritative state.
        }
        if (statusStranded < 2)
          scheduleStatus(statusFailures < 5 ? 2500 : 5000);
      }).then(lateSettled, lateSettled);
    } catch (_) {
      if (openRequest) {
        openRequest = false;
        if (statusOpenRequests > 0) --statusOpenRequests;
      }
      if (!settleRequest()) return;
      statusFailures = bump(statusFailures);
      scheduleStatus(3000);
    }
  }
  function exactDetailRoute(product) {
    var expected = 'EMS_VIEW:' + detailViewId(product);
    // A press handler reads only the refs captured during arming. It never
    // renders the system App or calls into React Navigation synchronously.
    var top = currentProgressRoute(product).top;
    return !!top && top.routeName === 'StandaloneView' && top.params &&
      linkText(top.params.link) === expected &&
      typeof top.key === 'string' && !!top.key && top.key.length <= 100;
  }
  function liveDetail(product) {
    var account = root.__kfcStoreAccountStateV1;
    var install = root.__kfcStoreInstallStateV1;
    var adapter = root.__kfcStoreFetchAdapterV1;
    var full = root.KfcFullOverlay;
    var initial = install &&
      (install.state === 'armed' || install.state === 'ready') &&
      typeof install.untilMs === 'number' &&
      isFinite(install.untilMs) && install.untilMs >= Date.now() &&
      install.untilMs - Date.now() <= 120000;
    var rearm = install && install.queueOpen === true &&
      Array.isArray(install.reinstallableProductIds) &&
      install.reinstallableProductIds.indexOf(product) !== -1 &&
      reinstallableProducts.indexOf(product) !== -1;
    if (completedHistory.indexOf(product) !== -1 && !rearm)
      initial = false;
    var failedRetry = install && install.state === 'failed' &&
      install.productId === product &&
      completedProducts.indexOf(product) === -1;
    var activeSame = install && install.productId === product &&
      ['dispatching', 'accepted', 'transferring', 'finalizing',
       'uncertain'].indexOf(install.state) !== -1;
    var queueOpen = install && install.queueOpen === true &&
      Array.isArray(install.queue) &&
      install.queue.length <= 64 &&
      !activeSame && !pendingProduct &&
      (install.productId !== product || failedRetry || rearm) &&
      (completedHistory.indexOf(product) === -1 || failedRetry || rearm) &&
      !queuedPosition(install, product) &&
      ['ready', 'accepted', 'transferring', 'finalizing',
       'completed', 'failed'].indexOf(install.state) !== -1;
    var kind = initial ? 'install' : queueOpen ?
      (['accepted', 'transferring', 'finalizing'].indexOf(
        install.state) !== -1 ? 'queue' : 'install') : '';
    if (!account || account.state !== 'signed_in' ||
        !install || !kind ||
        !adapter || typeof adapter.status !== 'function' ||
        typeof adapter.syntheticDetailViewId !== 'function' ||
        !full || typeof full.status !== 'function' ||
        typeof full.detailViewId !== 'function' ||
        typeof full.confirmationViewId !== 'function' ||
         typeof full.hasCommittedUtilityViews !== 'function') {
      lastGateReason = 1;
      return '';
    }
    var adapterStatus = adapter.status();
    var fullStatus = full.status();
    if (!adapterStatus || adapterStatus.installed !== true ||
      adapterStatus.detailViewsEnabled !== true ||
      !fullStatus || fullStatus.active !== true ||
      fullStatus.detailViews <= 0 ||
      full.hasCommittedUtilityViews() !== true) {
      lastGateReason = 2;
      return '';
    }
    if (adapter.syntheticDetailViewId(product) !== detailViewId(product) ||
        full.detailViewId(product) !== detailViewId(product) ||
        full.confirmationViewId(product) !== confirmationViewId(product)) {
      lastGateReason = 3;
      return '';
    }
    if (!exactDetailRoute(product)) {
      lastGateReason = 4;
      return '';
    }
    lastGateReason = 0;
    return kind;
  }
  function selected(actions) {
    if (!Array.isArray(actions) || actions.length !== 1 || !actions[0] ||
        actions[0].type !== 'NAVIGATE' ||
        actions[0].targetType !== 'EMS_VIEW' ||
        typeof actions[0].target !== 'string') return '';
    var product = confirmations[actions[0].target];
    return product && allowed[product] &&
      actions[0].target === confirmationViewId(product) ? product : '';
  }
  function selectedProgressBack(actions) {
    if (!Array.isArray(actions) || actions.length !== 1 || !actions[0] ||
        actions[0].type !== 'NAVIGATE' ||
        actions[0].targetType !== 'EMS_VIEW' ||
        typeof actions[0].target !== 'string') return '';
    var product = details[actions[0].target];
    if (product && allowed[product] &&
        actions[0].target === detailViewId(product)) return product;
    // A removed game can still have the active native progress route. Its
    // former detail is no longer committed, so return to the Store list.
    for (product in retained)
      if (own(retained, product) &&
          actions[0].target === detailViewId(product)) return product;
    return '';
  }
  function popProgressToStore(product) {
    var route = currentProgressRoute(product);
    var ref = route.ref;
    var top = route.top;
    var progressLink = 'EMS_VIEW:' + confirmationViewId(product);
    if (!ref || typeof ref.dispatch !== 'function' || !top ||
        top.routeName !== 'StandaloneView' ||
        linkText(top.params && top.params.link) !== progressLink ||
        typeof top.key !== 'string' || !top.key ||
        top.key.length > 100 ||
        (!allowed[product] && !retained[product]))
      return false;
    try {
      // The progress route already replaced the detail. Pop it to the Store
      // list without replacing it again or adding a detail on top of it.
      return Reflect.apply(ref.dispatch, ref,
        [{type: 'Navigation/BACK'}]) !== false;
    } catch (_) { errors = bump(errors); return false; }
  }
  function emit(product) {
    var next = nextPressSequence();
    if (!next) return false;
    var message = 'kfcsi3|' + capability + '|' + product.slice(-16) +
      '|' + hex16(next);
    try {
      if (!root.console || typeof root.console.warn !== 'function') return false;
      root.console.warn(message);
      sequence = next;
      presses = bump(presses);
      return true;
    } catch (_) {
      errors = bump(errors);
      return false;
    }
  }
  function emitGateDiagnostic(reason) {
    // Diagnostic only. The native channel validates the current capability,
    // records a bounded reason code, and never turns this into install consent.
    try {
      if (root.console && typeof root.console.warn === 'function')
        root.console.warn('kfcsg1|' + capability + '|' + reason);
    } catch (_) {}
  }
  function emitReady() {
    if (readyReported || state !== 'ready') return;
    try {
      if (!root.console || typeof root.console.warn !== 'function') return;
      root.console.warn('kfcir1|' + capability + '|' + epochHex);
      readyReported = true;
      startReadOnlyStatus();
    } catch (_) { errors = bump(errors); }
  }
  function startReadOnlyStatus() {
    if (!readyReported || state !== 'ready' || !statusNonce || tracking)
      return;
    // The first native status also refreshes details that BGS cached while
    // #524 was still loading. It never submits an install.
    tracking = true;
    scheduleStatus(0);
    startStatusDiagnostic();
  }
  function refreshCurrentDetail(products) {
    var route = currentProgressRoute();
    var ref = route.ref;
    var top = route.top;
    var link = linkText(top && top.params && top.params.link);
    if (!ref || typeof ref.dispatch !== 'function' || !top ||
        top.routeName !== 'StandaloneView' ||
        typeof top.key !== 'string' || !top.key || top.key.length > 100)
      return;
    for (var product in allowed) {
      if (!own(allowed, product) ||
          (Array.isArray(products) && products.indexOf(product) === -1) ||
          link !== 'EMS_VIEW:' + detailViewId(product))
        continue;
      var params = {link: link, isInternalDeeplink: true};
      if (top.params.exitOnBack === true) params.exitOnBack = true;
      try {
        Reflect.apply(ref.dispatch, ref, [{type: 'Navigation/REPLACE',
          key: top.key, routeName: 'StandaloneView', params: params,
          immediate: true}]);
      } catch (_) { errors = bump(errors); }
      return;
    }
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
      calls = bump(calls);
      if (state === 'ready') {
        try {
          var backProduct = selectedProgressBack(actions);
          if (backProduct) {
            var progress = mountedProgressProduct();
            if (progress === backProduct &&
                typeof root.setTimeout === 'function') {
              if (backTimer === null) {
                var backThis = this;
                var backArgs = arguments;
                backTimer = root.setTimeout(function () {
                  backTimer = null;
                  if (mountedProgressProduct() !== backProduct) return;
                  if (!popProgressToStore(backProduct) &&
                      allowed[backProduct] &&
                      mountedProgressProduct() === backProduct) {
                    // Preserve a working native way out if the captured
                    // navigator refuses BACK. This fallback may add one
                    // detail route, but never retries a custom transition.
                    try { Reflect.apply(prior, backThis, backArgs); }
                    catch (_) { errors = bump(errors); }
                  }
                }, 0);
              }
              return;
            }
          }
          var product = selected(actions);
          if (product) {
            selectedProducts = bump(selectedProducts);
            reconcilePendingFromDisplay();
            if (pendingProduct && exactDetailRoute(product)) {
              lastGateReason = statusNonce ? 5 : 7;
              duplicatePresses = bump(duplicatePresses);
              emitGateDiagnostic(lastGateReason);
              if (product !== pendingProduct)
                refreshBlockedDetail(product);
              return; // An accepted request can never be emitted twice.
            }
            var kind = liveDetail(product);
            if (kind && emit(product)) {
              rejectedProduct = '';
              lastGateReason = 0;
              emitGateDiagnostic(lastGateReason);
              pendingProduct = product;
              pendingKind = kind;
              tracking = true;
              ++pressGeneration;
              statusObserved = false;
              dispatchingAttempts = 0;
              dispatchingShown = false;
              if (statusTimer !== null &&
                  typeof root.clearTimeout === 'function')
                root.clearTimeout(statusTimer);
              statusTimer = null;
              if (kind === 'queue') {
                root.__kfcStoreInstallStateV1.pendingProductId = product;
                root.__kfcStoreInstallStateV1.pendingKind = 'queue';
                root.__kfcStoreInstallStateV1.pendingPhase = 'submitting';
              } else {
                root.__kfcStoreInstallStateV1 =
                  {state: 'submitting', productId: product};
              }
              scheduleStatus(250);
              if (feedbackTimer === null &&
                  typeof root.setTimeout === 'function')
                feedbackTimer = root.setTimeout(function () {
                  feedbackTimer = null;
                  if (pendingProduct !== product || pendingKind !== kind ||
                      !exactDetailRoute(product)) return;
                  if (refreshPendingOnMountedDetail(product, kind))
                    dispatchingShown = true;
                }, 0);
              if (typeof root.setTimeout === 'function') {
                pendingTimeout = root.setTimeout(function () {
                  pendingTimeout = null;
                  if (statusObserved || !pendingProduct) return;
                  if (pendingKind === 'queue') {
                    root.__kfcStoreInstallStateV1.pendingPhase = 'checking';
                  } else {
                    root.__kfcStoreInstallStateV1 =
                      {state: 'checking', productId: pendingProduct};
                  }
                  var adapter = root.__kfcStoreBgsAdapterV1;
                  if (adapter && typeof adapter.refreshAccountViews ===
                      'function') adapter.refreshAccountViews();
                  // Keep the detail mounted until native status confirms the
                  // install or queue admission. A pending marker alone must
                  // never replace the active Store route.
                }, 20000);
              }
              return; // Only the native status may claim acceptance.
            }
            if (kind) lastGateReason = 6;
            emitGateDiagnostic(lastGateReason);
            rejected = bump(rejected);
          }
        } catch (_) { errors = bump(errors); rejected = bump(rejected); }
      }
      return Reflect.apply(prior, this, arguments);
    };
    try {
      exports.executeActions = next;
      if (exports.executeActions !== next) throw new Error('readonly');
      actionExport = exports;
      priorExecute = prior;
      executeShim = next;
      state = 'ready';
      emitReady();
    } catch (_) {
      try { if (exports.executeActions === next)
        exports.executeActions = prior; } catch (_) {}
      state = 'unsupported_export';
    }
  }
  function captureVerifiedLoader(req, digest) {
    if (gateMode !== 1 || digest !== otaSha256) return false;
    return captureLoader(req);
  }
  function captureShapeLoader(req) {
    if (gateMode !== 2) return false;
    return captureLoader(req);
  }
  function captureLoader(req) {
    if (state !== 'armed' || !req ||
        typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[524] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606)
      return false;
    table = req.m;
    storeRequire = req;
    captureSystemRef();
    if (own(req.c, 524)) {
      var cachedAction = req.c[524];
      if (!cachedAction || cachedAction.i !== 524) return false;
      state = 'captured';
      decorate(cachedAction.exports);
      return state === 'ready';
    }
    priorFactory = table[524];
    factoryShim = function (module, exports, innerRequire) {
      if (table[524] === factoryShim) table[524] = priorFactory;
      var result = Reflect.apply(priorFactory, this,
                                 [module, exports, innerRequire]);
      if (state === 'captured') decorate(module && module.exports);
      return result;
    };
    try {
      table[524] = factoryShim;
      state = table[524] === factoryShim ? 'captured' : 'unsupported_table';
      return state === 'captured';
    } catch (_) {
      state = 'unsupported_table';
      return false;
    }
  }
  function armWithMode(options, mode) {
    if (state !== 'idle' || !options ||
        (mode === 1 && options.verifiedHbcSha256 !== otaSha256) ||
        (mode === 2 && options.shapeAndNativeConfirmationVerified !== true) ||
        (mode !== 1 && mode !== 2) ||
        !capabilityPattern.test(options.capability) ||
        !epochPattern.test(options.epochHex) ||
        !Array.isArray(options.productIds) ||
        options.productIds.length < 1 || options.productIds.length > 1000 ||
        !root.Reflect || typeof root.Reflect.apply !== 'function')
      return false;
    var ids = Object.create(null);
    var byConfirmation = Object.create(null);
    var byDetail = Object.create(null);
    for (var i = 0; i < options.productIds.length; ++i) {
      var id = options.productIds[i];
      if (typeof id !== 'string' || !productPattern.test(id) || own(ids, id))
        return false;
      ids[id] = true;
      byConfirmation[confirmationViewId(id)] = id;
      byDetail[detailViewId(id)] = id;
    }
    allowed = ids;
    retained = Object.create(null);
    confirmations = byConfirmation;
    details = byDetail;
    capability = options.capability;
    epochHex = options.epochHex;
    gateMode = mode;
    state = 'armed';
    captureSystemRef();
    return true;
  }
  // BGS calls this only after its adapter, full experience, and cache have
  // committed the same live projection. It is not a native install grant:
  // each marker still requires the exact detail route and fresh native checks.
  function replaceCommittedCatalog(productIds, experienceId) {
    if ((state !== 'armed' && state !== 'captured' && state !== 'ready') ||
        !allowed || !retained ||
        !Array.isArray(productIds) || productIds.length < 1 ||
        productIds.length > 1000 || typeof experienceId !== 'string')
      return null;
    var adapter = root.__kfcStoreFetchAdapterV1;
    var full = root.KfcFullOverlay;
    if (!adapter || typeof adapter.status !== 'function' ||
        typeof adapter.syntheticDetailViewId !== 'function' ||
        !full || typeof full.status !== 'function' ||
        typeof full.detailViewId !== 'function' ||
        typeof full.confirmationViewId !== 'function' ||
        typeof full.syntheticView !== 'function' ||
        typeof full.hasCommittedUtilityViews !== 'function') return null;
    try {
      var adapterStatus = adapter.status();
      var fullStatus = full.status();
      if (!adapterStatus || adapterStatus.installed !== true ||
          adapterStatus.detailViewsEnabled !== true ||
          !fullStatus || fullStatus.active !== true ||
          fullStatus.detailViews !== productIds.length ||
          full.hasCommittedUtilityViews() !== true) return null;
      var next = Object.create(null);
      var nextConfirmations = Object.create(null);
      var nextDetails = Object.create(null);
      for (var i = 0; i < productIds.length; ++i) {
        var id = productIds[i];
        if (typeof id !== 'string' || !productPattern.test(id) ||
            own(next, id)) return null;
        var detailId = detailViewId(id);
        var confirmationId = confirmationViewId(id);
        var detailView = full.syntheticView(experienceId, detailId);
        var confirmationView = full.syntheticView(experienceId,
          confirmationId);
        if (adapter.syntheticDetailViewId(id) !== detailId ||
            full.detailViewId(id) !== detailId ||
            full.confirmationViewId(id) !== confirmationId ||
            !detailView || detailView.id !== detailId ||
            detailView.type !== 'STORE_STANDARD_VIEW' ||
            !confirmationView || confirmationView.id !== confirmationId ||
            confirmationView.type !== 'STORE_STANDARD_VIEW') return null;
        next[id] = true;
        nextConfirmations[confirmationId] = id;
        nextDetails[detailId] = id;
      }
      var nextRetained = Object.create(null);
      var display = root.__kfcStoreInstallStateV1;
      function retain(id) {
        if (typeof id === 'string' && productPattern.test(id) &&
            !own(next, id) && (own(allowed, id) || own(retained, id)))
          nextRetained[id] = true;
      }
      if (display && typeof display === 'object') {
        retain(display.productId);
        retain(display.pendingProductId);
        if (Array.isArray(display.queue) && display.queue.length <= 64)
          for (i = 0; i < display.queue.length; ++i)
            retain(display.queue[i] && display.queue[i].productId);
      }
      retain(pendingProduct);
      var previous = {allowed: allowed, retained: retained,
        confirmations: confirmations, details: details};
      allowed = next;
      retained = nextRetained;
      confirmations = nextConfirmations;
      details = nextDetails;
      return function () {
        if (allowed !== next || retained !== nextRetained) return false;
        allowed = previous.allowed;
        retained = previous.retained;
        confirmations = previous.confirmations;
        details = previous.details;
        return true;
      };
    } catch (_) { errors = bump(errors); return null; }
  }
  function arm(options) { return armWithMode(options, 1); }
  // The mode flag is only a native-gated routing assertion. The native
  // foreground, session, action, and fresh catalog checks remain mandatory.
  function armShapeAndNativeConfirmation(options) {
    return armWithMode(options, 2);
  }
  function finishBundle() {
    if (state === 'armed') state = 'entry_missed';
  }
  function uninstall() {
    stopLateArm();
    if (table && factoryShim && table[524] === factoryShim)
      try { table[524] = priorFactory; } catch (_) { errors = bump(errors); }
    if (actionExport && executeShim &&
        actionExport.executeActions === executeShim)
      try { actionExport.executeActions = priorExecute; }
      catch (_) { errors = bump(errors); }
    capability = '';
    epochHex = '';
    gateMode = 0;
    allowed = null;
    retained = null;
    confirmations = null;
    details = null;
    storeRequire = null;
    if (statusTimer !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(statusTimer);
    statusTimer = null;
    stopStatusRequest();
    stopStatusDiagnostic();
    if (pendingTimeout !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(pendingTimeout);
    pendingTimeout = null;
    if (feedbackTimer !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(feedbackTimer);
    feedbackTimer = null;
    if (blockedRefreshTimer !== null &&
        typeof root.clearTimeout === 'function')
      root.clearTimeout(blockedRefreshTimer);
    blockedRefreshTimer = null;
    if (backTimer !== null && typeof root.clearTimeout === 'function')
      root.clearTimeout(backTimer);
    backTimer = null;
    statusObserved = false;
    tracking = false;
    ++pressGeneration;
    statusNonce = '';
    pendingProduct = '';
    pendingKind = '';
    rejectedProduct = '';
    dispatchingAttempts = 0;
    dispatchingShown = false;
    completedProducts = [];
    completedHistory = [];
    reinstallableProducts = [];
    root[completedProgressSlot] = null;
    lastDecisionPhase = '';
    lastRefreshedReinstallableProducts = [];
    lastActiveMilestone = '';
    state = 'stopped';
  }
  function setStatusNonce(value) {
    if ((state !== 'armed' && state !== 'captured' && state !== 'ready') ||
        !capabilityPattern.test(value)) return false;
    if (statusNonce && statusNonce !== value) stopStatusRequest();
    statusNonce = value;
    if (tracking) resumeStatusPoll(value);
    else startReadOnlyStatus();
    startStatusDiagnostic();
    return true;
  }
  function resumeStatusPoll(value) {
    if (state !== 'ready' || !readyReported || !tracking ||
        !capabilityPattern.test(value) || value !== statusNonce ||
        statusInFlight || statusOpenRequests >= maxStatusStranded ||
        typeof root.setTimeout !== 'function') return false;
    if (statusStranded >= 2 && !statusRecoveryHealthy) {
      if (Date.now() < nextStatusRecoveryAt || statusRecoveryPending)
        return false;
      statusRecoveryPending = true;
      nextStatusRecoveryAt = Date.now() + statusRecoveryBackoffMs;
    }
    scheduleStatus(0);
    if (statusTimer === null) {
      statusRecoveryPending = false;
      return false;
    }
    return true;
  }
  function status() {
    var allowedProducts = allowed ? Object.keys(allowed).length : 0;
    var retainedProducts = retained ? Object.keys(retained).length : 0;
    return {state: state, epochHex: epochHex,
            calls: calls, presses: presses,
            rejected: rejected, errors: errors,
            duplicatePresses: duplicatePresses,
            selectedProducts: selectedProducts,
            routeFallbacks: routeFallbacks,
            lastGateReason: lastGateReason,
            dispatchingRefreshes: dispatchingRefreshes,
            dispatchingAttempts: dispatchingAttempts,
            statusPolls: statusPolls, statusSettles: statusSettles,
            statusFailures: statusFailures,
            statusTimeouts: statusTimeouts,
            statusStranded: statusStranded,
            statusOpenRequests: statusOpenRequests,
            statusRecoveryPending: statusRecoveryPending,
            statusRecoveryHealthy: statusRecoveryHealthy,
            statusHeartbeat: statusHeartbeat,
            statusInFlight: statusInFlight,
            statusTimerArmed: statusTimer !== null,
            statusNonceReady: !!statusNonce,
            lateArmPolls: lateArmPolls,
            lateArmAccepted: lateArmAccepted,
            lateArmReplayOutcome: lateArmReplayOutcome,
            lateArmInFlight: lateArmInFlight,
            pending: !!pendingProduct,
            rejectedProduct: !!rejectedProduct,
            reinstallableProductIds: reinstallableProducts.slice(0),
            allowedProducts: allowedProducts,
            retainedProducts: retainedProducts};
  }
  root[slot] = {arm: arm,
                armShapeAndNativeConfirmation: armShapeAndNativeConfirmation,
                captureVerifiedLoader: captureVerifiedLoader,
                captureShapeLoader: captureShapeLoader,
                finishBundle: finishBundle, uninstall: uninstall,
                setStatusNonce: setStatusNonce,
                startLateArm: startLateArm,
                resumeStatusPoll: resumeStatusPoll,
                replaceCommittedCatalog: replaceCommittedCatalog,
                status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
