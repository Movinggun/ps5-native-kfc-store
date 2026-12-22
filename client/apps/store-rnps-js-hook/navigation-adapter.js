/* Opt-in Store-only NAVIGATE PRODUCT rewrite for NPXS40047 OTA module #524.
 * It shares the BGS shim's exact #606 loader capture. Only installed KFC
 * product IDs with validated EMS detail views become NAVIGATE EMS_VIEW.
 * Evaluation alone is inert; Sony and other actions pass through unchanged.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreNavigationAdapterV1';
  if (!root || root[slot]) return;

  var otaSha256 = '88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb';
  var maxArmMs = 2000;
  // 0 idle, 1 armed, 2 factory captured, 3 ready, 4 missed,
  // 5 expired, 6 unsupported shape, 7 stopped, 8 factory failed.
  var state = 0;
  // 0 none, 1 verified active HBC digest, 2 OTA loader shape only.
  var gateMode = 0;
  var moduleTable = null;
  var originalFactory = null;
  var factoryShim = null;
  var exportObject = null;
  var originalExecute = null;
  var wrappedExecute = null;
  var timer = null;
  var captures = 0;
  var rewrittenCalls = 0;
  var rewrittenActions = 0;
  var delegatedCalls = 0;
  var unmappedKfcActions = 0;
  var errors = 0;

  function bump(number) { return number < 65535 ? number + 1 : 65535; }
  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function copy(object) {
    var result = {};
    var keys = Object.keys(object);
    for (var i = 0; i < keys.length; ++i) result[keys[i]] = object[keys[i]];
    return result;
  }
  function stopTimer() {
    if (timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
  }
  function restoreFactory() {
    if (moduleTable && factoryShim && moduleTable[524] === factoryShim) {
      try { moduleTable[524] = originalFactory; }
      catch (_) { errors = bump(errors); }
    }
  }
  function restoreExport() {
    if (exportObject && wrappedExecute &&
        exportObject.executeActions === wrappedExecute) {
      try { exportObject.executeActions = originalExecute; }
      catch (_) { errors = bump(errors); }
    }
  }

  function decorate(exports) {
    var descriptor = exports &&
      Object.getOwnPropertyDescriptor(exports, 'executeActions');
    if (!descriptor || !descriptor.writable ||
        typeof descriptor.value !== 'function') {
      state = 6;
      return;
    }
    var prior = descriptor.value;
    var next = function (actions) {
      if (state !== 3 || !Array.isArray(actions)) {
        delegatedCalls = bump(delegatedCalls);
        return Reflect.apply(prior, this, arguments);
      }
      var adapter = root.__kfcStoreFetchAdapterV1;
      if (!adapter || !adapter.status().detailViewsEnabled) {
        delegatedCalls = bump(delegatedCalls);
        return Reflect.apply(prior, this, arguments);
      }
      var changed = null;
      for (var i = 0; i < actions.length; ++i) {
        var action = actions[i];
        if (!action || action.type !== 'NAVIGATE' ||
            action.targetType !== 'PRODUCT' ||
            typeof action.target !== 'string') continue;
        var viewId = adapter.syntheticDetailViewId(action.target);
        if (!viewId) {
          if (adapter.isSyntheticProductId(action.target)) {
            unmappedKfcActions = bump(unmappedKfcActions);
          }
          continue;
        }
        if (!changed) changed = actions.slice();
        var replacement = copy(action);
        replacement.targetType = 'EMS_VIEW';
        replacement.target = viewId;
        changed[i] = replacement;
        rewrittenActions = bump(rewrittenActions);
      }
      if (!changed) {
        delegatedCalls = bump(delegatedCalls);
        return Reflect.apply(prior, this, arguments);
      }
      rewrittenCalls = bump(rewrittenCalls);
      var args = Reflect.apply(Array.prototype.slice, arguments, []);
      args[0] = changed;
      return Reflect.apply(prior, this, args);
    };
    try {
      exports.executeActions = next;
      if (exports.executeActions !== next) throw new Error('readonly');
      exportObject = exports;
      originalExecute = prior;
      wrappedExecute = next;
      state = 3;
    } catch (_) {
      errors = bump(errors);
      state = 6;
    }
  }

  function armWithMode(options, mode) {
    var adapter = root.__kfcStoreFetchAdapterV1;
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (state !== 0 ||
        (mode === 1 && (!options ||
          options.verifiedHbcSha256 !== otaSha256)) ||
        (mode !== 1 && mode !== 2) ||
        !adapter || typeof adapter.syntheticDetailViewId !== 'function' ||
        typeof adapter.isSyntheticProductId !== 'function' ||
        !adapter.status().installed ||
        !bgs || typeof bgs.armVisualOnly !== 'function' ||
        !root.Reflect || typeof root.Reflect.apply !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    gateMode = mode;
    state = 1;
    try {
      timer = root.setTimeout(function () {
        if (state === 1) state = 5;
        timer = null;
      }, maxArmMs);
      return true;
    } catch (_) {
      errors = bump(errors);
      state = 6;
      return false;
    }
  }

  function arm(options) { return armWithMode(options, 1); }
  function armVisualOnly() { return armWithMode(null, 2); }

  // Called only by bgs-adapter.js after its strict #606 entry capture.
  function captureLoader(req, mode) {
    if (state !== 1 || gateMode !== mode || !req ||
        typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[524] !== 'function' ||
        typeof req.m[1105] !== 'function' ||
        typeof req.m[1107] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606 ||
        own(req.c, 524)) return false;
    captures = bump(captures);
    moduleTable = req.m;
    originalFactory = moduleTable[524];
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
      moduleTable[524] = factoryShim;
      state = moduleTable[524] === factoryShim ? 2 : 6;
      // The two-second deadline gates loader capture only. Module #524 may
      // first be imported much later, when the user selects a product card.
      if (state === 2) stopTimer();
      return state === 2;
    } catch (_) {
      errors = bump(errors);
      state = 6;
      return false;
    }
  }

  function captureVerifiedLoader(req, digest) {
    return digest === otaSha256 && captureLoader(req, 1);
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
    restoreExport();
    stopTimer();
    state = 7;
  }
  function status() {
    return {state: state, gateMode: gateMode, captures: captures,
      rewrittenCalls: rewrittenCalls, rewrittenActions: rewrittenActions,
      delegatedCalls: delegatedCalls, unmappedKfcActions: unmappedKfcActions,
      errors: errors};
  }

  root[slot] = {arm: arm, armVisualOnly: armVisualOnly,
                captureVerifiedLoader: captureVerifiedLoader,
                captureVisualLoader: captureVisualLoader,
                finishBundle: finishBundle, uninstall: uninstall,
                status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
