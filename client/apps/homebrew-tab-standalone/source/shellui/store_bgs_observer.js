/* Store-only diagnostic. The native caller checks the Elysion executor name.
 * Observe the exact startup entry call; never replace webpack modules, BGS
 * methods, cache objects, or responses. Finish immediately after RunScript.
 */
(function (root) {
  'use strict';
  var slot = '__kfcStoreBgsObserverV1';
  if (!root || root[slot]) return;
  var originalCall = Function.prototype.call;
  var wrappedCall = null;
  var timer = null;
  var state = 0; // 0 unavailable, 1 observing, 2 captured, 3 timed out
  var entry = 0;
  var table = 0;
  var factory = 0;
  var systemEntry = 0;
  var systemTable = 0;
  var systemFactory = 0;
  var restored = 0;

  function restore() {
    if (wrappedCall && Function.prototype.call === wrappedCall) {
      Function.prototype.call = originalCall;
      restored = Function.prototype.call === originalCall ? 1 : 0;
    }
    if (timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
  }
  function observe(thisArg) {
    if (state === 1 && arguments.length === 4) {
      try {
        var module = arguments[1];
        var exports = arguments[2];
        var req = arguments[3];
        if (module && module.i === 606 && module.exports === exports &&
            thisArg === exports &&
            typeof req === 'function' && req.s === 606 &&
            req.c && req.c[606] === module) {
          entry = 1;
          if (Array.isArray(req.m) && req.m.length === 1774 &&
              req.m[606] === this) {
            table = 1;
            if (typeof req.m[1107] === 'function' &&
                !Object.prototype.hasOwnProperty.call(req.c, 1107)) {
              factory = 1;
            }
          }
        } else if (module && module.i === 638 &&
                   module.exports === exports && thisArg === exports &&
                   typeof req === 'function' && req.s === 638 &&
                   req.c && req.c[638] === module) {
          systemEntry = 1;
          if (Array.isArray(req.m) && req.m.length === 1904 &&
              req.m[638] === this) {
            systemTable = 1;
            if (typeof req.m[940] === 'function') systemFactory = 1;
          }
        }
        if (table === 1 || systemTable === 1) {
          state = 2;
          restore();
        }
      } catch (_) { /* Observation must never change the original call. */ }
    }
    return Reflect.apply(originalCall, this, arguments);
  }
  function finish() {
    // RunScript can return before its entry factory executes. Keep the
    // observer for its fixed two-second timer when no exact entry was seen.
    if (state !== 1) restore();
  }
  function status() {
    return {state: state, entry: entry, table: table,
      factory: factory, systemEntry: systemEntry,
      systemTable: systemTable, systemFactory: systemFactory,
      restored: restored};
  }
  if (root.Reflect && typeof root.Reflect.apply === 'function' &&
      typeof root.setTimeout === 'function' &&
      typeof root.clearTimeout === 'function') {
    try {
      wrappedCall = observe;
      Function.prototype.call = wrappedCall;
      if (Function.prototype.call === wrappedCall) {
        state = 1;
        timer = root.setTimeout(function () {
          if (state === 1) state = 3;
          restore();
        }, 2000);
      } else {
        restore();
      }
    } catch (_) { restore(); }
  }
  root[slot] = {finish: finish, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
