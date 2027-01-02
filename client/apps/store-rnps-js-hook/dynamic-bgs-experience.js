/* Opt-in BGS experience seam for a Store loader inspected at runtime.
 * A native parser must supply a unique BGS factory candidate from the active
 * RunScript bundle. This file never guesses a module number, requires an
 * unloaded module, edits BGS storage, navigates, or authorizes Install.
 * Integration must serialize the brief global Function.prototype.call capture
 * with other global-call observers; concurrent wrappers cannot be composed.
 */
(function (root) {
  'use strict';
  if (!root || root.KfcDynamicBgsExperience) return;

  var MAX_MODULES = 4096;
  var UNKNOWN = 99999;
  var state = 0; // idle, entry observer, factory observer, ready, missed,
                 // expired, unsupported, stopped, factory threw
  var reason = 0;
  var timer = null;
  var originalCall = null, callObserver = null;
  var req = null, table = null, candidateId = UNKNOWN;
  var entryId = UNKNOWN, moduleCount = UNKNOWN;
  var originalFactory = null, factoryObserver = null;
  var prototype = null, originalLoad = null, loadObserver = null;
  var originalView = null, viewObserver = null;
  var originalNav = null, navObserver = null;
  var deferredSource = null, deferredTimer = null;
  var deferredViewCalls = 0, deferredNavRead = false;
  var loaderCaptures = 0, factoryCalls = 0, bgsCalls = 0;
  var cacheSeen = 0, overlays = 0, misses = 0, errors = 0;
  var coldSeeds = 0;
  // Last cold-seed gate: 1 relation, 2 family, 3 candidate/source,
  // 4 provider missing, 5 deferred methods, 6 provider declined,
  // 7 deferred observer, 8 exception, 9 cache restore.
  var seedGateReason = 0;
  var firstViewHandoffs = 0, firstViewDeclines = 0;
  var captureMode = 0; // 1: own entry observer, 2: handed live loader

  function bump(value) { return value < 65535 ? value + 1 : value; }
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
    if (timer !== null)
      try {
        if (typeof root.clearTimeout === 'function') root.clearTimeout(timer);
      } catch (_) { errors = bump(errors); }
    timer = null;
  }
  function restoreCall() {
    try {
      if (callObserver && Function.prototype.call === callObserver)
        Function.prototype.call = originalCall;
    } catch (_) { errors = bump(errors); }
  }
  function restoreFactory() {
    if (!table || !factoryObserver) return true;
    try {
      var current = table[candidateId];
      if (current === factoryObserver) {
        table[candidateId] = originalFactory;
        return table[candidateId] === originalFactory;
      }
      return current === originalFactory;
    } catch (_) { errors = bump(errors); return false; }
  }
  function restoreLoad() {
    if (!prototype || !loadObserver) return;
    try {
      var descriptor = Object.getOwnPropertyDescriptor(
        prototype, 'loadBgsExperience');
      if (descriptor && descriptor.value === loadObserver)
        Object.defineProperty(prototype, 'loadBgsExperience', originalLoad);
    } catch (_) { errors = bump(errors); }
  }
  function restoreDeferred() {
    if (deferredTimer !== null) {
      try { root.clearTimeout(deferredTimer); }
      catch (_) { errors = bump(errors); }
      deferredTimer = null;
    }
    try {
      if (prototype && originalView && viewObserver &&
          own(prototype, 'getView') === viewObserver)
        Object.defineProperty(prototype, 'getView', originalView);
    } catch (_) { errors = bump(errors); }
    try {
      if (prototype && originalNav && navObserver &&
          own(prototype, 'getNavTree') === navObserver)
        Object.defineProperty(prototype, 'getNavTree', originalNav);
    } catch (_) { errors = bump(errors); }
    deferredSource = null;
    deferredViewCalls = 0;
    deferredNavRead = false;
    originalView = viewObserver = originalNav = navObserver = null;
  }
  function abortDeferred() {
    if (!deferredSource) return;
    try {
      var cold = root.KfcColdBgsSeed;
      if (cold && typeof cold.stop === 'function') cold.stop();
    } catch (_) { errors = bump(errors); }
    restoreDeferred();
  }
  function deferredDescriptors(candidate) {
    try {
      var view = Object.getOwnPropertyDescriptor(candidate, 'getView');
      var nav = Object.getOwnPropertyDescriptor(candidate, 'getNavTree');
      return view && nav && view.configurable && view.writable &&
        nav.configurable && nav.writable &&
        typeof view.value === 'function' &&
        typeof nav.value === 'function' ? {view: view, nav: nav} : null;
    } catch (_) { return null; }
  }
  function installDeferred(source, candidate, cold, descriptors) {
    if (deferredSource === source && viewObserver && navObserver)
      return true;
    if (deferredSource || !descriptors ||
        typeof cold.observeFirstView !== 'function' ||
        typeof cold.noteNavRead !== 'function') return false;
    var view = descriptors.view, nav = descriptors.nav;
    originalView = view;
    originalNav = nav;
    deferredSource = source;
    deferredViewCalls = 0;
    deferredNavRead = false;
    viewObserver = function (id) {
      var receiver = this;
      if (receiver === deferredSource) {
        deferredViewCalls = bump(deferredViewCalls);
        var passed = false;
        try {
          passed = deferredViewCalls === 1 && !deferredNavRead &&
            state === 3 && cold.observeFirstView(receiver, id,
              {expectedPrototype: candidate, firstCall: true,
                beforeNav: true}) === true;
        } catch (_) { errors = bump(errors); }
        if (passed) firstViewHandoffs = bump(firstViewHandoffs);
        else {
          firstViewDeclines = bump(firstViewDeclines);
          try { cold.noteNavRead(receiver); }
          catch (_) { errors = bump(errors); }
        }
        restoreDeferred();
      }
      return Reflect.apply(view.value, receiver, arguments);
    };
    navObserver = function () {
      var receiver = this;
      if (receiver === deferredSource) {
        deferredNavRead = true;
        firstViewDeclines = bump(firstViewDeclines);
        try { cold.noteNavRead(receiver); }
        catch (_) { errors = bump(errors); }
        restoreDeferred();
      }
      return Reflect.apply(nav.value, receiver, arguments);
    };
    try {
      Object.defineProperty(candidate, 'getView', {
        value: viewObserver, configurable: view.configurable,
        writable: view.writable, enumerable: view.enumerable
      });
      Object.defineProperty(candidate, 'getNavTree', {
        value: navObserver, configurable: nav.configurable,
        writable: nav.writable, enumerable: nav.enumerable
      });
      if (own(candidate, 'getView') !== viewObserver ||
          own(candidate, 'getNavTree') !== navObserver) throw Error();
      deferredTimer = root.setTimeout(function () {
        deferredTimer = null;
        abortDeferred();
      }, 20000);
      return true;
    } catch (_) {
      errors = bump(errors);
      restoreDeferred();
      return false;
    }
  }
  function fail(code) {
    reason = code;
    state = 6;
    restoreCall();
    restoreFactory();
    var hadDeferred = !!deferredSource;
    abortDeferred();
    if (!hadDeferred) try {
      var cold = root.KfcColdBgsSeed;
      if (cold && typeof cold.stop === 'function') cold.stop();
    } catch (_) { errors = bump(errors); }
    restoreLoad();
    stopTimer();
  }
  function overlay(source, value) {
    var cache, cacheKnown = false, full = null;
    var fullAttempted = false, fullCleaned = false;
    // A second instance of the same Store BGS class can be created while a
    // StandaloneView opens. If the cold provider already owns the first
    // instance, a failed overlay of this one must not uninstall that live
    // graph (or the first-view graph still being committed).
    var coldOwner = root.KfcColdBgsSeed;
    try {
      if (coldOwner && typeof coldOwner.protectsSeedFrom === 'function' &&
          coldOwner.protectsSeedFrom(source)) return value;
    } catch (_) { errors = bump(errors); return value; }
    function cleanupFull() {
      if (!fullAttempted || fullCleaned) return;
      fullCleaned = true;
      try { full.uninstall(); }
      catch (_) { errors = bump(errors); }
    }
    try {
      var classifier = root.KfcLegacyBgsCapabilityClassifier;
      var report = classifier && typeof classifier.inspect === 'function' ?
        classifier.inspect(req, {source: source}) : null;
      if (!report || report.state !== 2 ||
          report.bgsModule !== candidateId || report.sourceState !== 3) {
        misses = bump(misses); return value;
      }
      cache = own(source, '_cache');
      cacheKnown = true;
      cacheSeen = bump(cacheSeen);
      var fetch = root.__kfcStoreFetchAdapterV1;
      full = root.KfcFullOverlay;
      if (!fetch || typeof fetch.status !== 'function' ||
          !fetch.status().installed ||
          typeof fetch.overlayExperience !== 'function') return value;
      var updated = null;
      if (full && typeof full.overlayExperience === 'function') {
        // Overlay may enter a pending state even when it returns no view.
        if (typeof full.uninstall !== 'function') {
          misses = bump(misses); return value;
        }
        fullAttempted = true;
        updated = full.overlayExperience(cache);
        if (!updated) {
          cleanupFull();
          misses = bump(misses); return value;
        }
      }
      else updated = fetch.overlayExperience(cache);
      var navValid = fullAttempted ?
        !!(full && typeof full.confirmNavigationInExperience === 'function' &&
          full.confirmNavigationInExperience(updated)) :
        !!(updated && updated.navTree === cache.navTree);
      if (!updated || updated === cache || updated.id !== cache.id ||
          !navValid || !Array.isArray(updated.views)) {
        cleanupFull();
        misses = bump(misses); return value;
      }
      if (fullAttempted &&
          (!full || typeof full.confirmViewsInExperience !== 'function' ||
           !full.confirmViewsInExperience(updated) ||
           typeof fetch.confirmDetailViewsInExperience !== 'function' ||
           !fetch.confirmDetailViewsInExperience(updated))) {
        cleanupFull();
        misses = bump(misses); return value;
      }
      if (source._cache !== cache) {
        cleanupFull();
        misses = bump(misses); return value;
      }
      source._cache = updated;
      if (source._cache !== updated) {
        try { source._cache = cache; } catch (_) { errors = bump(errors); }
        cleanupFull();
        misses = bump(misses); return value;
      }
      overlays = bump(overlays);
    } catch (_) {
      errors = bump(errors);
      try {
        if (cacheKnown && source._cache !== cache) source._cache = cache;
      } catch (_) { errors = bump(errors); }
      cleanupFull();
      misses = bump(misses);
    }
    return value;
  }
  function decorate(exports) {
    try {
      var classifier = root.KfcLegacyBgsCapabilityClassifier;
      var report = classifier && typeof classifier.inspect === 'function' ?
        classifier.inspect(req) : null;
      if (!report || report.state !== 2 ||
          report.bgsCount !== 1 || report.bgsModule !== candidateId) {
        fail(5); return;
      }
      var constructor = own(exports, 'default');
      var candidate = own(constructor, 'prototype');
      var descriptor = candidate && Object.getOwnPropertyDescriptor(
        candidate, 'loadBgsExperience');
      if (!descriptor || !descriptor.configurable || !descriptor.writable ||
          typeof descriptor.value !== 'function') {
        fail(6); return;
      }
      var prior = descriptor.value;
      var next = function () {
        var source = this;
        if (state === 3 && arguments[0] === 'storeExperience') {
          // The optional cold provider owns the stricter first-request
          // contract. Recheck uniqueness at call time: another BGS export may
          // have loaded after the entry observer handed us the first one.
          var cold = root.KfcColdBgsSeed;
          var liveRelation = null, familyReport = null;
          try {
            var classifier = root.KfcLegacyBgsCapabilityClassifier;
            liveRelation = classifier && classifier.inspect(req,
              {source: source});
            var family = root.KfcStoreRuntimeFamilySelector;
            familyReport = family && typeof family.inspect === 'function' ?
              family.inspect(req, {source: source}) : null;
          } catch (_) { errors = bump(errors); }
          seedGateReason = !liveRelation || liveRelation.state !== 2 ? 1 :
            !familyReport || familyReport.state !== 3 ? 2 :
            liveRelation.bgsCount !== 1 ||
              liveRelation.bgsModule !== candidateId ||
              liveRelation.sourceState < 2 ? 3 :
            !cold || typeof cold.tryLoad !== 'function' ? 4 : 0;
          if (liveRelation && liveRelation.state === 3) fail(16);
          if (state === 3 && liveRelation && liveRelation.state === 2 &&
              familyReport && familyReport.state === 3 &&
              liveRelation.bgsCount === 1 &&
              liveRelation.bgsModule === candidateId &&
              liveRelation.sourceState >= 2 &&
              cold && typeof cold.tryLoad === 'function') {
            var originalCache = own(source, '_cache');
            var seeded = null;
            try {
              var coldState = typeof cold.status === 'function' ?
                cold.status() : null;
              // The first source needs a first-view observer. Once it has
              // committed, another validated source receives that finished
              // cache directly and must not rearm the startup observer.
              var wantsDeferred = !!(coldState && coldState.deferred &&
                (coldState.stage === 1 ||
                  coldState.pendingFirstView === true));
              var descriptors = wantsDeferred ?
                deferredDescriptors(candidate) : null;
              if (wantsDeferred && !descriptors) seedGateReason = 5;
              if (!wantsDeferred || descriptors)
                seeded = cold.tryLoad(source, arguments[0],
                  {expectedPrototype: candidate});
              if ((!wantsDeferred || descriptors) && !seeded)
                seedGateReason = 6;
              if (seeded && typeof seeded.then === 'function' &&
                  (!wantsDeferred ||
                    cold.status().pendingFirstView !== true ||
                    installDeferred(source, candidate, cold,
                      descriptors))) {
                bgsCalls = bump(bgsCalls);
                coldSeeds = bump(coldSeeds);
                seedGateReason = 0;
                return seeded;
              }
              if (seeded && wantsDeferred) seedGateReason = 7;
              if (wantsDeferred && seeded &&
                  typeof cold.stop === 'function') cold.stop();
            } catch (_) { errors = bump(errors); seedGateReason = 8; }
            if (own(source, '_cache') !== originalCache) {
              try { source._cache = originalCache; }
              catch (_) { errors = bump(errors); seedGateReason = 9; fail(15); }
            }
          }
        }
        // Preserve exceptions from the native method exactly as thrown.
        var output = Reflect.apply(prior, source, arguments);
        try {
          if (arguments[0] !== 'storeExperience' || !output ||
              typeof output.then !== 'function') return output;
          bgsCalls = bump(bgsCalls);
          return output.then(function (value) {
            return state === 3 ? overlay(source, value) : value;
          });
        } catch (_) {
          errors = bump(errors);
          fail(13);
          return output;
        }
      };
      prototype = candidate;
      originalLoad = descriptor;
      loadObserver = next;
      Object.defineProperty(candidate, 'loadBgsExperience', {
        value: next, configurable: descriptor.configurable,
        writable: descriptor.writable, enumerable: descriptor.enumerable
      });
      if (own(candidate, 'loadBgsExperience') !== next) throw Error();
      state = 3;
      stopTimer();
    } catch (_) {
      errors = bump(errors);
      restoreLoad();
      fail(7);
    }
  }
  function observeFactory(activeRequire) {
    try {
      req = activeRequire;
      table = req.m;
      loaderCaptures = bump(loaderCaptures);
      var cachedDescriptor = Object.getOwnPropertyDescriptor(
        req.c, String(candidateId));
      if (cachedDescriptor) {
        var cached = own(req.c, String(candidateId));
        if (!cached || own(cached, 'i') !== candidateId ||
            !own(cached, 'exports')) {
          fail(8); return;
        }
        decorate(cached.exports);
        return;
      }
      originalFactory = table[candidateId];
      factoryObserver = function (module, exports, innerRequire) {
      var restored = restoreFactory();
      factoryCalls = bump(factoryCalls);
      var result;
      try {
        result = Reflect.apply(originalFactory, this, arguments);
      } catch (error) {
        state = 8;
        stopTimer();
        throw error;
      }
      try {
        if (!restored) { fail(14); return result; }
        if (state !== 2) return result;
        if (!module || own(module, 'i') !== candidateId ||
            own(module, 'exports') !== exports ||
            innerRequire !== req || own(req.c, String(candidateId)) !== module) {
          fail(8); return result;
        }
        decorate(module.exports);
      } catch (_) {
        errors = bump(errors);
        fail(8);
      }
      return result;
      };
      table[candidateId] = factoryObserver;
      if (table[candidateId] !== factoryObserver) throw Error();
      state = 2;
    } catch (_) { errors = bump(errors); fail(9); }
  }
  function matchingEntry(factory, thisArg, module, exports, activeRequire) {
    return !!(module && own(module, 'i') === entryId &&
      own(module, 'exports') === exports && thisArg === exports &&
      typeof activeRequire === 'function' &&
      activeRequire.s === entryId &&
      Array.isArray(activeRequire.m) &&
      activeRequire.m.length === moduleCount &&
      activeRequire.m[entryId] === factory &&
      typeof activeRequire.m[candidateId] === 'function' &&
      activeRequire.c &&
      own(activeRequire.c, String(entryId)) === module);
  }
  function arm(options) {
    if (state !== 0 || !options || options.activeBundle !== true ||
        !Number.isInteger(options.entryId) ||
        !Number.isInteger(options.moduleCount) ||
        options.entryId < 0 || options.entryId >= options.moduleCount ||
        options.moduleCount < 1 || options.moduleCount > MAX_MODULES ||
        !Array.isArray(options.bgsCandidates) ||
        options.bgsCandidates.length !== 1 ||
        !Number.isInteger(options.bgsCandidates[0]) ||
        options.bgsCandidates[0] < 0 ||
        options.bgsCandidates[0] >= options.moduleCount ||
        options.bgsCandidates[0] === options.entryId ||
        !root.KfcLegacyBgsCapabilityClassifier ||
        typeof root.KfcLegacyBgsCapabilityClassifier.inspect !== 'function' ||
        !root.Reflect || typeof root.Reflect.apply !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    entryId = options.entryId;
    moduleCount = options.moduleCount;
    candidateId = options.bgsCandidates[0];
    captureMode = 1;
    originalCall = Function.prototype.call;
    callObserver = function (thisArg, module, exports, activeRequire) {
      if (state === 1 && arguments.length === 4) {
        var match = false;
        try {
          match = matchingEntry(this, thisArg, module, exports,
            activeRequire);
        } catch (_) { errors = bump(errors); fail(10); }
        if (match) {
          restoreCall();
          try { observeFactory(activeRequire); }
          catch (_) { errors = bump(errors); fail(9); }
        }
      }
      return Reflect.apply(originalCall, this, arguments);
    };
    state = 1;
    try {
      Function.prototype.call = callObserver;
      if (Function.prototype.call !== callObserver) throw Error();
      timer = root.setTimeout(function () {
        if (state === 1 || state === 2) {
          state = 5;
          reason = 11;
          restoreCall();
          restoreFactory();
        }
        timer = null;
      }, 2000);
      return true;
    } catch (_) {
      errors = bump(errors); fail(12); return false;
    }
  }
  // A caller that already owns the one global-call observer can hand us the
  // live require synchronously, before its matched entry factory continues.
  // This avoids nesting two Function.prototype.call observers. The caller
  // must establish that req came from the current Store executor; the active
  // flag alone is never proof of a Store or an Install action.
  function armCaptured(activeRequire, options) {
    var count, entry, candidate, cachedEntry;
    try {
      if (state !== 0 || !options || options.activeBundle !== true ||
          !Array.isArray(options.bgsCandidates) ||
          options.bgsCandidates.length !== 1 ||
          typeof activeRequire !== 'function' ||
          !Array.isArray(activeRequire.m) ||
          !activeRequire.c || typeof activeRequire.c !== 'object' ||
          !root.KfcLegacyBgsCapabilityClassifier ||
          typeof root.KfcLegacyBgsCapabilityClassifier.inspect !== 'function' ||
          typeof root.setTimeout !== 'function' ||
          typeof root.clearTimeout !== 'function') return false;
      count = activeRequire.m.length;
      entry = activeRequire.s;
      candidate = options.bgsCandidates[0];
      if (!Number.isInteger(count) || count < 1 || count > MAX_MODULES ||
          !Number.isInteger(entry) || entry < 0 || entry >= count ||
          !Number.isInteger(candidate) || candidate < 0 ||
          candidate >= count || candidate === entry ||
          typeof own(activeRequire.m, String(entry)) !== 'function' ||
          typeof own(activeRequire.m, String(candidate)) !== 'function')
        return false;
      cachedEntry = own(activeRequire.c, String(entry));
      if (!cachedEntry || own(cachedEntry, 'i') !== entry ||
          own(cachedEntry, 'exports') === undefined ||
          (options.entryId !== undefined && options.entryId !== entry) ||
          (options.moduleCount !== undefined &&
           options.moduleCount !== count)) return false;
      if (options.roles !== undefined) {
        var resolved = options.roles;
        if (!resolved || resolved.state !== 2 ||
            resolved.entryId !== entry || resolved.moduleCount !== count ||
            !resolved.roles || !resolved.roles.bgs ||
            resolved.roles.bgs.moduleId !== candidate) return false;
      }
      entryId = entry;
      moduleCount = count;
      candidateId = candidate;
      captureMode = 2;
      timer = root.setTimeout(function () {
        if (state === 2) {
          state = 5;
          reason = 11;
          restoreFactory();
        }
        timer = null;
      }, 2000);
      observeFactory(activeRequire);
      return state === 2 || state === 3;
    } catch (_) {
      errors = bump(errors);
      fail(12);
      return false;
    }
  }
  function finishBundle() {
    // Some RunScript implementations schedule entry after returning. Keep
    // only the bounded entry observer until its timeout in that case.
    if (state !== 1) restoreCall();
  }
  function uninstall() {
    state = 7;
    restoreCall();
    restoreFactory();
    var hadDeferred = !!deferredSource;
    abortDeferred();
    if (!hadDeferred) try {
      var cold = root.KfcColdBgsSeed;
      if (cold && typeof cold.stop === 'function') cold.stop();
    } catch (_) { errors = bump(errors); }
    restoreLoad();
    stopTimer();
    req = table = null;
  }
  function roles(observed) {
    if ((state !== 2 && state !== 3) || !req) return null;
    try {
      var resolver = root.KfcLegacyBgsRoleResolver;
      var report = resolver && typeof resolver.inspect === 'function' ?
        resolver.inspect(req, observed) : null;
      return report && report.state === 2 && report.roles &&
        report.roles.bgs && report.roles.bgs.moduleId === candidateId &&
        report.entryId === entryId &&
        report.moduleCount === moduleCount ? report : null;
    } catch (_) { errors = bump(errors); return null; }
  }
  function status() {
    return {state: state, reason: reason, entryId: entryId,
      moduleCount: moduleCount, candidateId: candidateId,
      captureMode: captureMode,
      loaderCaptures: loaderCaptures, factoryCalls: factoryCalls,
      bgsCalls: bgsCalls, cacheSeen: cacheSeen, overlays: overlays,
      coldSeeds: coldSeeds, seedGateReason: seedGateReason,
      firstViewHandoffs: firstViewHandoffs,
      firstViewDeclines: firstViewDeclines,
      misses: misses, errors: errors};
  }
  Object.defineProperty(root, 'KfcDynamicBgsExperience', {
    value: Object.freeze({arm: arm, armCaptured: armCaptured,
      finishBundle: finishBundle, roles: roles,
      uninstall: uninstall, status: status}),
    configurable: false, writable: false
  });
})(typeof globalThis === 'object' ? globalThis : this);
