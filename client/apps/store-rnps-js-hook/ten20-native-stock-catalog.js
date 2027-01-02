/* Product shelves use a request class which asks a separate catalog helper
 * for pages. The opt-in dynamic path discovers the request class from exports
 * loaded by the Store itself; it never needs a firmware module map. The
 * pinned 10.20 production path below remains separate.
 */
(function (root) {
  'use strict';
  if (!root || root.KfcTen20NativeStockCatalog) return;
  var ID = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
  var active = null;
  var lastResolution = {state: 0, reason: 0, mode: 0};
  var dynamicStatus = {state: 0, reason: 0, requestCandidates: 0,
    requestModule: 99999, catalogCandidates: 0, catalogModule: 99999};
  var counts = {attached: 0, hits: 0, delegated: 0,
    rejected: 0, errors: 0};

  function object(value) {
    return value !== null && typeof value === 'object' &&
      !Array.isArray(value);
  }
  function integer(value, low, high) {
    return typeof value === 'number' && isFinite(value) &&
      value === Math.floor(value) && value >= low && value <= high;
  }
  function emit() {
    var line = 'kfct20f|1|' + counts.attached + '|' + counts.hits +
      '|' + counts.delegated + '|' + counts.rejected + '|' + counts.errors;
    try {
      if (typeof root.__kfcTen20NativeDiagnosticLogV1 === 'function')
        root.__kfcTen20NativeDiagnosticLogV1(line);
      else if (root.console && typeof root.console.log === 'function')
        root.console.log(line);
    } catch (_) {}
  }
  function bump(key) {
    if (counts[key] < 99) { counts[key]++; emit(); }
  }
  function pageObserved(source, offset, limit, page, started, failed) {
    try {
      var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
      if (reporter && typeof reporter.categoryPage === 'function')
        reporter.categoryPage(source, offset, limit,
          page && Array.isArray(page.products) ? page.products.length : 0,
          page && page.totalNumProducts || 0,
          Math.max(0, Date.now() - started), failed);
    } catch (_) {}
  }
  function stop() {
    var held = active;
    if (!held) return;
    active = null;
    if (held.dynamic) {
      if (held.timer !== null && typeof root.clearTimeout === 'function')
        try { root.clearTimeout(held.timer); } catch (_) {}
      if (held.pollTimer !== null && typeof root.clearTimeout === 'function')
        try { root.clearTimeout(held.pollTimer); } catch (_) {}
      if (held.callWrapper && Function.prototype.call === held.callWrapper)
        try { Function.prototype.call = held.originalCall; } catch (_) {}
      if (held.selectTarget && held.selectWrapper &&
          held.selectTarget.onSelect === held.selectWrapper)
        try {
          Object.defineProperty(held.selectTarget, 'onSelect',
            held.selectDescriptor);
        } catch (_) {}
      if (held.categoryTarget && held.categoryWrapper &&
          held.categoryTarget.getCategory === held.categoryWrapper)
        try {
          Object.defineProperty(held.categoryTarget, 'getCategory',
            held.categoryDescriptor);
        } catch (_) {}
      if (held.prototype && held.prototype.request === held.wrapper)
        try { held.prototype.request = held.original; } catch (_) {}
      counts.attached = 0;
      emit();
      return;
    }
    if (held.factory && held.req.m[held.catalogModule] === held.factory)
      try { held.req.m[held.catalogModule] = held.originalFactory; } catch (_) {}
    if (held.wrapper && held.exports.default === held.wrapper)
      try { held.exports.default = held.original; } catch (_) {}
    counts.attached = 0;
    emit();
  }

  // The production 10.20 route is retained for its checked bundle. The
  // dynamic candidate takes a different, module-number-free request seam.
  function resolveCatalog(req, bindings) {
    if (!req || typeof req !== 'function' || !Array.isArray(req.m) ||
        !object(req.c)) return null;
    if (req.s === 600 && req.m.length === 1778)
      return {catalogModule: 1403, requestModule: 512, mode: 1};
    return null;
  }

  function own(value, name) {
    if (!value || (typeof value !== 'object' &&
        typeof value !== 'function')) return undefined;
    var descriptor = Object.getOwnPropertyDescriptor(value, name);
    return descriptor && Object.prototype.hasOwnProperty.call(
      descriptor, 'value') ? descriptor.value : undefined;
  }
  function reportDynamic(state, reason, candidates, moduleId) {
    var count = integer(candidates, 0, 4096) ?
      Math.min(candidates, 99) : 0;
    var module = integer(moduleId, 0, 4095) ? moduleId : 99999;
    dynamicStatus = {state: state, reason: reason,
      requestCandidates: count, requestModule: module,
      // A request-class seam does not identify the separate catalog helper.
      catalogCandidates: 0, catalogModule: 99999};
    lastResolution = {state: state, reason: reason, mode: 3};
    var line = 'kfcdyn3|1|' + state + '|' + reason + '|' + count +
      '|' + module + '|0|99999';
    try {
      if (typeof root.__kfcTen20NativeDiagnosticLogV1 === 'function')
        root.__kfcTen20NativeDiagnosticLogV1(line);
      else if (root.console && typeof root.console.log === 'function')
        root.console.log(line);
    } catch (_) {}
  }
  function sameNativeBindings(req, bindings) {
    try {
      if (!bindings || bindings.schema !== 1 || bindings.state !== 2 ||
          bindings.ownerCount !== 1 || bindings.facadeCount !== 1 ||
          (bindings.flags & 32) !== 32 ||
          typeof req !== 'function' || !Array.isArray(req.m) ||
          req.m.length < 1 || req.m.length > 4096 ||
          !object(req.c) || req.s !== bindings.entryId ||
          req.m.length !== bindings.moduleCount) return false;
      var classifier = root.KfcNativeCapabilityClassifier;
      if (!classifier || typeof classifier.inspect !== 'function')
        return false;
      var live = classifier.inspect(req);
      return !!(live && live.state === 2 && live.ownerCount === 1 &&
        live.facadeCount === 1 && (live.flags & 32) === 32 &&
        live.entryId === bindings.entryId &&
        live.moduleCount === bindings.moduleCount &&
        live.ownerModule === bindings.ownerModule &&
        live.clientModule === bindings.clientModule &&
        live.deliveryModule === bindings.deliveryModule &&
        live.facadeModule === bindings.facadeModule);
    } catch (_) { return false; }
  }
  function requestClass(module, id) {
    try {
      if (!object(module) || module.i !== id) return null;
      var exports = own(module, 'exports');
      var klass = own(exports, 'default');
      var proto = own(klass, 'prototype');
      if (typeof klass !== 'function' || !object(proto) ||
          own(proto, 'constructor') !== klass ||
          typeof own(klass, 'factory') !== 'function' ||
          typeof own(proto, 'param') !== 'function' ||
          typeof own(proto, 'response') !== 'function' ||
          typeof own(proto, 'request') !== 'function') return null;
      var descriptor = Object.getOwnPropertyDescriptor(proto, 'request');
      if (!descriptor || !descriptor.writable || !descriptor.configurable)
        return null;
      return {id: id, klass: klass, proto: proto,
        request: descriptor.value, response: own(proto, 'response')};
    } catch (_) { return null; }
  }
  function cachedRequestClasses(req) {
    var keys = Object.keys(req.c);
    if (keys.length > 4096) return null;
    var found = [];
    for (var i = 0; i < keys.length; ++i) {
      var key = keys[i];
      if (!/^(0|[1-9][0-9]{0,3})$/.test(key)) continue;
      var id = Number(key);
      if (id >= req.m.length || typeof req.m[id] !== 'function') continue;
      var candidate = requestClass(own(req.c, key), id);
      if (candidate) found.push(candidate);
    }
    return found;
  }
  function restoreDynamicCall(held) {
    if (held.timer !== null && typeof root.clearTimeout === 'function')
      try { root.clearTimeout(held.timer); } catch (_) {}
    held.timer = null;
    if (held.callWrapper && Function.prototype.call === held.callWrapper)
      try { Function.prototype.call = held.originalCall; } catch (_) {}
    held.callWrapper = null;
  }
  function attachDynamic(req, built, promiseCtor, bindings) {
    reportDynamic(1, 0, 0, 99999);
    if (active || !sameNativeBindings(req, bindings)) {
      reportDynamic(1, 1, 0, 99999); return null;
    }
    if (!object(built) || !object(built.categories) ||
        !object(built.experience) || !ID.test(built.experience.id) ||
        !promiseCtor || typeof promiseCtor.resolve !== 'function' ||
        typeof promiseCtor.reject !== 'function' ||
        !root.KfcTen20NativeStockExperience ||
        typeof root.KfcTen20NativeStockExperience.page !== 'function' ||
        !root.Reflect || typeof root.Reflect.apply !== 'function') {
      reportDynamic(1, 2, 0, 99999); return null;
    }
    var ids = Object.keys(built.categories);
    if (!ids.length || ids.length > 100 ||
        ids.some(function (id) { return !ID.test(id); })) {
      reportDynamic(1, 2, 0, 99999); return null;
    }
    var held = {dynamic: true, req: req, built: built,
      promise: promiseCtor, original: null, wrapper: null,
      prototype: null, originalCall: null, callWrapper: null, timer: null,
      pollTimer: null, pollRounds: 0, selectTarget: null,
      selectDescriptor: null, selectWrapper: null, selectAttempts: 0,
      categoryTarget: null, categoryDescriptor: null,
      categoryWrapper: null, categoryAttempts: 0};
    active = held;
    function select(candidate, count) {
      var proto = candidate.proto;
      var original = candidate.request;
      var response = candidate.response;
      var wrapper = function () {
        if (active !== held || !this ||
            typeof this !== 'object' ||
            Object.getPrototypeOf(this) !== proto ||
            this.response !== response ||
            !Object.prototype.hasOwnProperty.call(this, 'categoryId') ||
            typeof this.categoryId !== 'string' ||
            !Object.prototype.hasOwnProperty.call(built.categories,
              this.categoryId)) {
          bump('delegated');
          return root.Reflect.apply(original, this, arguments);
        }
        // Recheck the live relationship and candidate uniqueness when a
        // shelf actually requests data. A later same-shape class refuses the
        // synthetic page rather than guessing which module is the Store one.
        var current = cachedRequestClasses(req);
        if (!sameNativeBindings(req, bindings) || !current ||
            current.length !== 1 || current[0].klass !== candidate.klass) {
          reportDynamic(1, 3, current ? current.length : 0, 99999);
          stop();
          return root.Reflect.apply(original, this, arguments);
        }
        var params = own(this, 'params');
        var offset = object(params) && params.offset !== undefined ?
          params.offset : 0;
        var limit = object(params) && params.limit !== undefined ?
          params.limit : 20;
        if (arguments.length > 1 || !object(params) ||
            !integer(offset, 0, 1000) || !integer(limit, 1, 1000)) {
          bump('rejected');
          return promiseCtor.reject(new TypeError('invalid KFC category range'));
        }
        var started = Date.now();
        var page = null;
        try {
          page = root.KfcTen20NativeStockExperience.page(
            built.categories, this.categoryId, offset, limit);
          if (!object(page) || page.categoryId !== this.categoryId ||
              page.offset !== offset || page.limit !== limit ||
              !Array.isArray(page.products))
            throw new TypeError('KFC category unavailable');
          // The Store's own request class performs the response conversion
          // that its native strand consumer expects. No catalog helper is
          // called for KFC category IDs.
          var converted = root.Reflect.apply(response, this, [page]);
          if (!object(converted) || !Array.isArray(converted.data) ||
              converted.data.length !== page.products.length ||
              converted.total !== page.totalNumProducts)
            throw new TypeError('native category response mismatch');
          pageObserved(1, offset, limit, page, started, false);
          bump('hits');
          return promiseCtor.resolve(converted);
        } catch (_) {
          pageObserved(1, offset, limit, page, started, true);
          bump('errors');
          return promiseCtor.reject(new TypeError('KFC category unavailable'));
        }
      };
      try {
        proto.request = wrapper;
        if (proto.request !== wrapper) throw new TypeError('readonly');
      } catch (_) {
        reportDynamic(1, 4, count, candidate.id); stop(); return false;
      }
      held.prototype = proto;
      held.original = original;
      held.wrapper = wrapper;
      counts.attached = 1;
      restoreDynamicCall(held);
      if (held.pollTimer !== null && typeof root.clearTimeout === 'function')
        try { root.clearTimeout(held.pollTimer); } catch (_) {}
      held.pollTimer = null;
      if (held.selectTarget && held.selectWrapper &&
          held.selectTarget.onSelect === held.selectWrapper)
        try {
          Object.defineProperty(held.selectTarget, 'onSelect',
            held.selectDescriptor);
        } catch (_) {}
      if (held.categoryTarget && held.categoryWrapper &&
          held.categoryTarget.getCategory === held.categoryWrapper)
        try {
          Object.defineProperty(held.categoryTarget, 'getCategory',
            held.categoryDescriptor);
        } catch (_) {}
      reportDynamic(2, 0, count, candidate.id);
      emit();
      return true;
    }
    function scanCached() {
      var candidates = cachedRequestClasses(req);
      if (!candidates || candidates.length > 1) {
        reportDynamic(1, 3, candidates ? candidates.length : 0, 99999);
        stop(); return false;
      }
      if (candidates.length === 1) return select(candidates[0], 1);
      return false;
    }
    function schedulePoll() {
      if (active !== held || held.wrapper || held.pollTimer !== null ||
          held.pollRounds >= 180 ||
          typeof root.setTimeout !== 'function') return;
      held.pollTimer = root.setTimeout(function () {
        held.pollTimer = null;
        if (active !== held || held.wrapper) return;
        ++held.pollRounds;
        if (!scanCached()) schedulePoll();
      }, 500);
    }
    function startCallWindow(duration) {
      if (active !== held || held.wrapper || held.callWrapper) return false;
      held.originalCall = Function.prototype.call;
      held.callWrapper = function (receiver) {
        var observed = null;
        if (active === held && arguments.length === 4) {
          var module = arguments[1], exports = arguments[2];
          var candidateReq = arguments[3];
          if (candidateReq === req && object(module) &&
              integer(module.i, 0, 4095) &&
              module.i < req.m.length && module.exports === exports &&
              receiver === exports && req.c[module.i] === module &&
              req.m[module.i] === this) observed = module;
        }
        var completed = false, result;
        try {
          result = root.Reflect.apply(held.originalCall, this, arguments);
          completed = true;
          return result;
        } finally {
          if (completed && observed && active === held &&
              requestClass(observed, observed.i)) scanCached();
        }
      };
      try {
        Function.prototype.call = held.callWrapper;
        if (Function.prototype.call !== held.callWrapper)
          throw new TypeError('call observer unavailable');
        held.timer = root.setTimeout(function () {
          if (active !== held || held.wrapper) return;
          restoreDynamicCall(held);
          reportDynamic(5, 6, 0, 99999);
          schedulePoll();
        }, duration);
        reportDynamic(3, 0, 0, 99999);
        return true;
      } catch (_) {
        restoreDynamicCall(held);
        return false;
      }
    }
    // The first Store visit can render its seeded shelves without loading a
    // category request class. Keep only a passive, exact-KFC category trigger
    // after the short startup observer expires. A later click opens one more
    // short observation window before delegating unchanged native selection.
    function armCategorySelect() {
      var ownerModule = bindings.ownerModule;
      var owner = req.c[ownerModule] && req.c[ownerModule].exports;
      var client = owner && own(owner, 'client');
      var hooks = client && own(client, 'hooks');
      var descriptor = hooks && Object.getOwnPropertyDescriptor(hooks,
        'onSelect');
      if (!descriptor || !descriptor.configurable ||
          !descriptor.writable || typeof descriptor.value !== 'function')
        return;
      var prior = descriptor.value;
      var wrapped = function (link) {
        var categoryId = object(link) && link.type === 'EMS_CATEGORY' ?
          link.id : typeof link === 'string' &&
          link.slice(0, 13) === 'EMS_CATEGORY:' ? link.slice(13) : null;
        if (active === held && this === hooks &&
            typeof categoryId === 'string' &&
            Object.prototype.hasOwnProperty.call(built.categories,
              categoryId) && !held.wrapper && held.selectAttempts < 3) {
          if (!scanCached() && active === held && !held.callWrapper) {
            ++held.selectAttempts;
            if (!startCallWindow(5000)) schedulePoll();
          }
        }
        return root.Reflect.apply(prior, this, arguments);
      };
      try {
        Object.defineProperty(hooks, 'onSelect', {
          value: wrapped, writable: true, configurable: true,
          enumerable: descriptor.enumerable
        });
        if (hooks.onSelect !== wrapped) throw new TypeError('select observer');
        held.selectTarget = hooks;
        held.selectDescriptor = descriptor;
        held.selectWrapper = wrapped;
      } catch (_) {
        try { if (hooks.onSelect === wrapped)
          Object.defineProperty(hooks, 'onSelect', descriptor); } catch (_) {}
      }
    }
    // On a cold profile the first category View may not mount until well
    // after startup. This exact native delivery call precedes the Grid's
    // catalog request and can renew a bounded observation window without
    // guessing a module number or calling a module that Store has not used.
    function armCategoryLanding() {
      var owner = req.c[bindings.ownerModule] &&
        req.c[bindings.ownerModule].exports;
      var client = owner && own(owner, 'client');
      var delivery = client && own(client, 'delivery');
      var descriptor = delivery &&
        Object.getOwnPropertyDescriptor(delivery, 'getCategory');
      if (!descriptor || !descriptor.configurable || !descriptor.writable ||
          typeof descriptor.value !== 'function') return;
      var prior = descriptor.value;
      var wrapped = function (experienceId, categoryId) {
        if (active === held && this === delivery &&
            (arguments.length === 5 ||
              (arguments.length === 6 && arguments[5] === experienceId)) &&
            experienceId === built.experience.id &&
            typeof categoryId === 'string' &&
            Object.prototype.hasOwnProperty.call(built.categories,
              categoryId) && !held.wrapper &&
            held.categoryAttempts < 3 && !scanCached() &&
            active === held) {
          ++held.categoryAttempts;
          restoreDynamicCall(held);
          if (!startCallWindow(15000)) schedulePoll();
        }
        return root.Reflect.apply(prior, this, arguments);
      };
      try {
        Object.defineProperty(delivery, 'getCategory', {
          value: wrapped, writable: true, configurable: true,
          enumerable: descriptor.enumerable
        });
        if (delivery.getCategory !== wrapped)
          throw new TypeError('landing observer');
        held.categoryTarget = delivery;
        held.categoryDescriptor = descriptor;
        held.categoryWrapper = wrapped;
      } catch (_) {
        try { if (delivery.getCategory === wrapped)
          Object.defineProperty(delivery, 'getCategory', descriptor); } catch (_) {}
      }
    }
    var found = cachedRequestClasses(req);
    if (!found || found.length > 1) {
      reportDynamic(1, 3, found ? found.length : 0, 99999);
      stop(); return null;
    }
    if (found.length === 1) {
      if (!select(found[0], 1)) return null;
    } else {
      if (typeof root.setTimeout !== 'function' ||
          typeof root.clearTimeout !== 'function') {
        reportDynamic(1, 5, 0, 99999); stop(); return null;
      }
      armCategorySelect();
      armCategoryLanding();
      if (!startCallWindow(10000)) {
        reportDynamic(1, 5, 0, 99999); stop(); return null;
      }
    }
    return {stop: stop, status: function () {
      return {attached: counts.attached, hits: counts.hits,
        delegated: counts.delegated, rejected: counts.rejected,
        errors: counts.errors};
    }};
  }

  function attach(req, built, promiseCtor, bindings) {
    if (root.__kfcNativeDynamicCandidateV1 === true)
      return attachDynamic(req, built, promiseCtor, bindings);
    lastResolution = {state: 1, reason: 0, mode: 0};
    var resolved = resolveCatalog(req, bindings);
    if (!resolved) {
      lastResolution.reason = 1;
      return null;
    }
    var catalogModule = resolved.catalogModule;
    var requestModule = resolved.requestModule;
    if (active || typeof req.m[catalogModule] !== 'function' ||
        typeof req.m[requestModule] !== 'function' ||
        !object(req.c) || !object(built) ||
        !object(built.categories) || !object(built.experience) ||
        !ID.test(built.experience.id) ||
        !promiseCtor || typeof promiseCtor.resolve !== 'function' ||
        typeof promiseCtor.reject !== 'function' ||
        !root.KfcTen20NativeStockExperience ||
        typeof root.KfcTen20NativeStockExperience.page !== 'function' ||
        !root.Reflect || typeof root.Reflect.apply !== 'function')
      { lastResolution.reason = 2; return null; }
    var ids = Object.keys(built.categories);
    if (!ids.length || ids.length > 100 ||
        ids.some(function (id) { return !ID.test(id); })) {
      lastResolution.reason = 3;
      return null;
    }

    var held = {req: req, exports: null, original: null,
      wrapper: null, factory: null, originalFactory: null,
      catalogModule: catalogModule};
    function decorate(exports) {
      if (!object(exports)) { bump('errors'); return false; }
      var descriptor;
      try { descriptor = Object.getOwnPropertyDescriptor(exports, 'default'); }
      catch (_) { bump('errors'); return false; }
      if (!descriptor || !descriptor.writable || !descriptor.configurable ||
          typeof descriptor.value !== 'function') {
        bump('errors'); return false;
      }
      var original = descriptor.value;
      var wrapper = function (categoryId) {
        if (!active || active !== held ||
            typeof categoryId !== 'string' ||
            !Object.prototype.hasOwnProperty.call(built.categories,
              categoryId)) {
          bump('delegated');
          return root.Reflect.apply(original, this, arguments);
        }
        var options = arguments.length > 1 ? arguments[1] : null;
        var offset = object(options) && options.offset !== undefined ?
          options.offset : 0;
        var limit = object(options) && options.limit !== undefined ?
          options.limit : 20;
        if (arguments.length > 2 ||
            (options !== null && options !== undefined && !object(options)) ||
            !integer(offset, 0, 1000) || !integer(limit, 1, 1000)) {
          bump('rejected');
          return promiseCtor.reject(new TypeError('invalid KFC category range'));
        }
        var page = null;
        var started = Date.now();
        try {
          page = root.KfcTen20NativeStockExperience.page(
            built.categories, categoryId, offset, limit);
        } catch (_) {
          pageObserved(2, offset, limit, page, started, true);
          bump('errors');
          return promiseCtor.reject(new TypeError('KFC category unavailable'));
        }
        if (!object(page) || page.categoryId !== categoryId ||
            page.offset !== offset || page.limit !== limit ||
            !Array.isArray(page.products)) {
          pageObserved(2, offset, limit, page, started, true);
          bump('rejected');
          return promiseCtor.reject(new TypeError('KFC category unavailable'));
        }
        pageObserved(2, offset, limit, page, started, false);
        bump('hits');
        return promiseCtor.resolve(page);
      };
      try {
        exports.default = wrapper;
        if (exports.default !== wrapper) throw new TypeError('readonly');
      } catch (_) { bump('errors'); return false; }
      held.exports = exports;
      held.original = original;
      held.wrapper = wrapper;
      counts.attached = 1;
      lastResolution = {state: 2, reason: 0, mode: resolved.mode};
      emit();
      return true;
    }

    active = held;
    var cached = req.c[catalogModule];
    if (cached !== undefined) {
      if (!object(cached) || cached.i !== catalogModule ||
          !decorate(cached.exports)) {
        lastResolution.reason = 4; stop(); return null;
      }
    } else {
      var originalFactory = req.m[catalogModule];
      var factory = function (module, exports, innerRequire) {
        if (req.m[catalogModule] === factory)
          req.m[catalogModule] = originalFactory;
        var result = root.Reflect.apply(originalFactory, this, arguments);
        if (active === held && module && module.i === catalogModule &&
            innerRequire === req && module.exports === exports) {
          if (!decorate(module.exports)) {
            lastResolution = {state: 1, reason: 6, mode: resolved.mode};
            stop();
          }
        } else {
          lastResolution = {state: 1, reason: 7, mode: resolved.mode};
          bump('errors');
          stop();
        }
        return result;
      };
      held.originalFactory = originalFactory;
      held.factory = factory;
      try {
        req.m[catalogModule] = factory;
        if (req.m[catalogModule] !== factory)
          throw new TypeError('readonly');
      } catch (_) { lastResolution.reason = 5; stop(); return null; }
      lastResolution = {state: 3, reason: 0, mode: resolved.mode};
    }
    return {stop: stop, status: function () {
      return {attached: counts.attached, hits: counts.hits,
        delegated: counts.delegated, rejected: counts.rejected,
        errors: counts.errors};
    }};
  }
  root.KfcTen20NativeStockCatalog = {attach: attach,
    status: function () { return lastResolution; },
    dynamicStatus: function () { return dynamicStatus; }};
})(typeof globalThis !== 'undefined' ? globalThis : this);
