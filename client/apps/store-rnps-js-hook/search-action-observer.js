/* Native Search action marker for the original Store shell. No typed query
 * enters this observer or the ConsoleLog diagnostic. */
(function (root) {
  'use strict';
  var slot = '__kfcStoreSearchActionObserverV1';
  if (!root || root[slot]) return;
  var marker = '4b464353-4541-8000-8004-4b4643534541';
  var searchView = '4b464355-544c-8000-8001-4b464355544c';
  var noncePattern = /^[0-9a-f]{32}$/;
  var state = 'idle', nonce = '', sequence = 0;
  var table = null, priorFactory = null, factoryShim = null;
  var exportsObject = null, priorExecute = null, executeShim = null;
  var presses = 0, rejected = 0, errors = 0;
  var buttonNavigations = 0, diagnosticSequence = 0;
  var postEntryTimer = null;

  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function bump(value) { return value < 65535 ? value + 1 : value; }
  function hex8(value) { return ('00000000' + (value >>> 0).toString(16)).slice(-8); }
  function hex4(value) { return ('0000' + (value >>> 0).toString(16)).slice(-4); }
  function hex1(value) { return (value & 15).toString(16); }
  function bounded(value, limit) {
    return typeof value === 'number' && value >= 0 && value <= limit &&
      Math.floor(value) === value;
  }
  function stateCode() {
    return ({idle: 0, armed: 1, captured: 2, ready: 3,
      entry_missed: 4, unsupported_export: 5,
      unsupported_table: 6, stopped: 7})[state] || 0;
  }
  // Fixed-width numeric telemetry. It never includes a query or credentials.
  function emitDiagnostic(phase) {
    if (!nonce || diagnosticSequence === 65535 || !root.console ||
        typeof root.console.warn !== 'function') return false;
    var utilityState = 15, decorated = 15, routedSearch = 0;
    var fullActive = 0, utilityViews = 0;
    try {
      var utility = root.__kfcStoreUtilityAdapterV1;
      var us = utility && typeof utility.status === 'function' ?
        utility.status() : null;
      if (us) {
        if (bounded(us.state, 15))
          utilityState = us.state;
        if (bounded(us.decorated, 15)) decorated = us.decorated;
        if (bounded(us.routedSearch, 65535)) routedSearch = us.routedSearch;
      }
      var full = root.KfcFullOverlay;
      var fs = full && typeof full.status === 'function' ? full.status() : null;
      fullActive = fs && fs.active === true ? 1 : 0;
      utilityViews = full && typeof full.hasCommittedUtilityViews ===
        'function' && full.hasCommittedUtilityViews() === true ? 1 : 0;
    } catch (_) { errors = bump(errors); }
    var next = diagnosticSequence + 1;
    try {
      root.console.warn('kfcsd1|' + nonce + '|' + hex1(phase) + '|' +
        hex4(next) + '|' + hex1(stateCode()) + '|' + hex4(presses) + '|' +
        hex4(rejected) + '|' + hex4(errors) + '|' + hex1(utilityState) +
        '|' + hex1(decorated) + '|' + hex4(routedSearch) + '|' +
        hex1(fullActive) + '|' + hex1(utilityViews) + '|' +
        hex4(buttonNavigations));
      diagnosticSequence = next;
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function clearPostEntryTimer() {
    if (postEntryTimer === null) return;
    try {
      if (typeof root.clearTimeout === 'function')
        root.clearTimeout(postEntryTimer);
    } catch (_) { errors = bump(errors); }
    postEntryTimer = null;
  }
  function schedulePostEntryDiagnostic() {
    clearPostEntryTimer();
    if (typeof root.setTimeout !== 'function') return;
    var expectedNonce = nonce;
    try {
      postEntryTimer = root.setTimeout(function () {
        postEntryTimer = null;
        if (nonce === expectedNonce && presses === 0 &&
            (state === 'captured' || state === 'ready'))
          emitDiagnostic(4);
      }, 750);
    } catch (_) { errors = bump(errors); }
  }
  function readyForSearch() {
    try {
      var adapter = root.__kfcStoreFetchAdapterV1;
      var full = root.KfcFullOverlay;
      return root.__kfcStoreNativeSearchArmedV1 === true && adapter &&
        adapter.status().installed && adapter.status().detailViewsEnabled &&
        full && full.hasCommittedUtilityViews() &&
        full.utilityViewIds().search === searchView;
    } catch (_) { errors = bump(errors); return false; }
  }
  function emit() {
    if (sequence === 0xffffffff || !root.console ||
        typeof root.console.warn !== 'function') return false;
    var next = sequence + 1;
    try {
      root.console.warn('kfcsearch1|' + nonce + '|' + searchView + '|' + hex8(next));
      sequence = next;
      presses = bump(presses);
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  function pressFromUtility() {
    // The Store's Search icon calls OTA #59 directly. Its callback is active
    // before the synthetic Search view (which may use another executor) and
    // is the stable Store-thread point for opening the native keyboard.
    if ((state !== 'captured' && state !== 'ready') || !readyForSearch()) {
      rejected = bump(rejected);
      return false;
    }
    clearPostEntryTimer();
    // #606 replaces console.log after entry. Emit one bounded post-entry
    // diagnostic via the surviving warn sink before starting the mailbox.
    // The native diagnostic parser's button count invariant applies only
    // before this first marker from the utility route.
    if (presses === 0) emitDiagnostic(4);
    var mailbox = root.__kfcStoreSearchMailboxClientV1;
    var nextSequence = sequence + 1;
    if (!mailbox || typeof mailbox.start !== 'function' ||
        nextSequence > 0xffffffff) {
      rejected = bump(rejected);
      return false;
    }
    try {
      if (!mailbox.start(nextSequence, nonce)) {
        rejected = bump(rejected);
        return false;
      }
      if (!emit()) {
        mailbox.stop();
        return false;
      }
      return true;
    } catch (_) {
      errors = bump(errors);
      return false;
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
      if (state === 'ready' && Array.isArray(actions) && actions.length === 1 &&
          actions[0] && actions[0].type === 'NAVIGATE' &&
          actions[0].targetType === 'EMS_VIEW' &&
          actions[0].target === marker) {
        buttonNavigations = bump(buttonNavigations);
        pressFromUtility();
        emitDiagnostic(6);
        return; // The private action marker must not navigate through Sony.
      }
      return Reflect.apply(prior, this, arguments);
    };
    try {
      exports.executeActions = next;
      if (exports.executeActions !== next) throw new Error('readonly');
      exportsObject = exports;
      priorExecute = prior;
      executeShim = next;
      state = 'ready';
      emitDiagnostic(3);
    } catch (_) { state = 'unsupported_export'; }
  }
  function arm(options) {
    if (['idle', 'armed', 'captured', 'ready', 'entry_missed'].indexOf(state) === -1 ||
        !options ||
        !noncePattern.test(options.nonce) || !root.Reflect ||
        typeof root.Reflect.apply !== 'function') return false;
    if (nonce && nonce === options.nonce) return false;
    clearPostEntryTimer();
    nonce = options.nonce;
    sequence = 0;
    diagnosticSequence = 0;
    presses = 0;
    rejected = 0;
    errors = 0;
    buttonNavigations = 0;
    if (state === 'idle' || state === 'entry_missed') state = 'armed';
    emitDiagnostic(1);
    if (state === 'captured' || state === 'ready')
      schedulePostEntryDiagnostic();
    return true;
  }
  function captureVisualLoader(req) {
    if (state !== 'armed') return false;
    if (typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[524] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606 || own(req.c, 524)) {
      emitDiagnostic(4);
      return false;
    }
    table = req.m;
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
      emitDiagnostic(state === 'captured' ? 2 : 4);
      if (state === 'captured') schedulePostEntryDiagnostic();
      return state === 'captured';
    } catch (_) { state = 'unsupported_table'; emitDiagnostic(4); return false; }
  }
  function finishBundle() {
    if (state === 'armed') {
      state = 'entry_missed';
      emitDiagnostic(5);
    }
  }
  function uninstall() {
    clearPostEntryTimer();
    if (table && factoryShim && table[524] === factoryShim)
      try { table[524] = priorFactory; } catch (_) { errors = bump(errors); }
    if (exportsObject && executeShim &&
        exportsObject.executeActions === executeShim)
      try { exportsObject.executeActions = priorExecute; }
      catch (_) { errors = bump(errors); }
    nonce = '';
    state = 'stopped';
  }
  function status() {
    return {state: state, presses: presses, rejected: rejected,
      errors: errors, buttonNavigations: buttonNavigations,
      diagnosticSequence: diagnosticSequence};
  }
  root[slot] = {arm: arm, captureVisualLoader: captureVisualLoader,
    pressFromUtility: pressFromUtility, finishBundle: finishBundle,
    uninstall: uninstall, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
