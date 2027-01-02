/* Cold BGS experience provider for a runtime-validated Store source.
 * Evaluation and arm() do not change Store behavior. The caller must obtain
 * the initial view ID from the live Store configuration and prove the unique
 * BGS source relationship before calling tryLoad(). The deferred first-view
 * path is an explicit trial after the live cold-source prerequisites and
 * offline startup trace are checked. Live post-success ordering is unproven:
 * it has already bypassed native BGS load before observing the view id, so a
 * later decline cannot undo Store startup. No firmware or module ID is
 * accepted as authority here. Install is not handled by this module.
 */
(function (root) {
  'use strict';
  if (!root || root.KfcColdBgsSeed) return;

  var uuid = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
  var armed = false, initialViewId = null, deferred = false;
  var seededSource = null, seededCache = null, seededPrior = null;
  var secondarySources = [];
  var MAX_SECONDARY_SOURCES = 64;
  var searchViewIds = [];
  var pendingFirstView = false;
  // 0 idle, 1 armed, 2 graph checked, 3 provisional cache, 4 full graph,
  // 5 explicit commit, 6 first-view commit, 8 aborted, 9 exception.
  var stage = 0;
  var attempts = 0, seeds = 0, declines = 0, errors = 0;
  // Last declined boundary: 1 request, 2 prototype, 3 methods,
  // 4 competing source, 5 cache, 6 dependencies, 7 seed graph,
  // 8 promise, 9 cache assignment, 10 overlay graph/navigation,
  // 11 final view/detail checks, 12 exception, 13 nav before view,
  // 14 first-view context/id, 15 first-view graph/overlay,
  // 16 secondary not committed, 17 secondary cache changed,
  // 18 secondary limit, 19 secondary cache is foreign or read-only,
  // 20 secondary assignment, 21 secondary promise.
  var reason = 0;
  function decline(code) {
    reason = code;
    declines = bump(declines);
    return null;
  }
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
  function validExperience(value, firstViewId) {
    if (!value || typeof value !== 'object' || Array.isArray(value) ||
        !uuid.test(value.id || '') || !value.navTree ||
        !Array.isArray(value.navTree.items) ||
        value.navTree.items.length < 1 || value.navTree.items.length > 12 ||
        !Array.isArray(value.views) || value.views.length < 2 ||
        value.views.length > 1500) return false;
    var views = Object.create(null), linkedIds = Object.create(null), linked = 0;
    var childCount = 0;
    for (var v = 0; v < value.views.length; ++v) {
      var view = value.views[v];
      if (!view || typeof view !== 'object' ||
          !uuid.test(view.id || '') || views[view.id] ||
          !Array.isArray(view.children) || view.children.length > 512)
        return false;
      views[view.id] = true;
    }
    if (!views[firstViewId]) return false;
    var sections = 0, links = 0;
    for (var t = 0; t < value.navTree.items.length; ++t) {
      var tab = value.navTree.items[t];
      if (!tab || !Array.isArray(tab.items) ||
          tab.items.length < 1 || tab.items.length > 128) return false;
      for (var s = 0; s < tab.items.length; ++s) {
        var section = tab.items[s];
        if (++sections > 512 || !section ||
            !Array.isArray(section.links) ||
            section.links.length < 1 || section.links.length > 16)
          return false;
        for (var l = 0; l < section.links.length; ++l) {
          var link = section.links[l] && section.links[l].link;
          if (++links > 2500 || typeof link !== 'string' ||
              link.length > 160) return false;
          if (link.slice(0, 9) === 'EMS_VIEW:') {
            var id = link.slice(9);
            if (!uuid.test(id) || !views[id] || linkedIds[id]) return false;
            linkedIds[id] = true;
            ++linked;
          }
        }
      }
    }
    for (v = 0; v < value.views.length; ++v) {
      var children = value.views[v].children;
      if ((childCount += children.length) > 50000) return false;
      for (var c = 0; c < children.length; ++c) {
        var attributes = children[c] && children[c].attributes;
        var childLink = attributes && attributes.link;
        if (typeof childLink === 'string' &&
            childLink.slice(0, 9) === 'EMS_VIEW:' &&
            !views[childLink.slice(9)]) return false;
      }
    }
    try {
      if (JSON.stringify(value).length > 4 * 1024 * 1024) return false;
    } catch (_) { return false; }
    return linked > 0;
  }
  function rollback(source, prior, candidate, full) {
    try {
      if (source._cache === candidate) source._cache = prior;
    } catch (_) { errors = bump(errors); }
    try {
      if (full && typeof full.uninstall === 'function') full.uninstall();
    } catch (_) { errors = bump(errors); }
  }
  function clearSeed() {
    for (var i = 0; i < secondarySources.length; ++i) {
      var secondary = secondarySources[i];
      try {
        if (secondary.source._cache === seededCache)
          secondary.source._cache = secondary.prior;
      } catch (_) { errors = bump(errors); }
    }
    secondarySources = [];
    seededSource = null;
    seededCache = null;
    seededPrior = null;
    searchViewIds = [];
    pendingFirstView = false;
  }
  function protectsSeedFrom(source) {
    return !!(stage >= 3 && stage <= 6 && seededSource &&
      seededCache &&
      !(source === seededSource && source._cache === seededCache));
  }
  function committedOnAnotherSource(source) {
    if ((stage !== 5 && stage !== 6) || source === seededSource ||
        !protectsSeedFrom(source) ||
        seededSource._cache !== seededCache)
      return false;
    var full = root.KfcFullOverlay;
    try {
      return !!(full && typeof full.status === 'function' &&
        full.status().active === true);
    } catch (_) { return false; }
  }
  function resolvedSecondary() {
    try {
      var promise = root.Promise.resolve(undefined);
      return promise && typeof promise.then === 'function' ? promise : null;
    } catch (_) { errors = bump(errors); return null; }
  }
  function commitCache(prior, next) {
    if (!seededSource || seededSource._cache !== prior) return false;
    var primary = Object.getOwnPropertyDescriptor(seededSource, '_cache');
    if (!primary || !primary.writable || primary.value !== prior) return false;
    // Retain only sources still holding this exact committed graph. A source
    // changed by the Store no longer belongs to this transaction.
    var live = [];
    for (var i = 0; i < secondarySources.length; ++i) {
      var item = secondarySources[i];
      if (item.source._cache !== prior) continue;
      var descriptor = Object.getOwnPropertyDescriptor(item.source, '_cache');
      if (!descriptor || !descriptor.writable || descriptor.value !== prior)
        return false;
      live.push(item);
    }
    var changed = [];
    try {
      changed.push(seededSource);
      seededSource._cache = next;
      if (seededSource._cache !== next) {
        try { if (seededSource._cache !== prior) seededSource._cache = prior; }
        catch (_) { errors = bump(errors); }
        return false;
      }
      for (i = 0; i < live.length; ++i) {
        changed.push(live[i].source);
        live[i].source._cache = next;
        if (live[i].source._cache !== next) throw new Error('cache handoff');
      }
    } catch (_) {
      errors = bump(errors);
      for (i = 0; i < changed.length; ++i)
        try { if (changed[i]._cache === next) changed[i]._cache = prior; }
        catch (_) { errors = bump(errors); }
      return false;
    }
    secondarySources = live;
    seededCache = next;
    return true;
  }
  function arm(options) {
    var defer = !!(options && options.deferInitialView === true &&
      options.allowDeferredFirstViewTrial === true &&
      options.initialViewId === undefined);
    if (armed || !options || options.activeBundle !== true ||
        (!defer && !uuid.test(options.initialViewId || '')) ||
        !root.Promise || typeof root.Promise.resolve !== 'function')
      return false;
    initialViewId = defer ? null : options.initialViewId;
    deferred = defer;
    armed = true;
    stage = 1;
    reason = 0;
    return true;
  }
  function tryLoad(source, key, options) {
    attempts = bump(attempts);
    if (!armed || key !== 'storeExperience' || !source ||
        typeof source !== 'object' || !options ||
        !options.expectedPrototype ||
        typeof options.expectedPrototype !== 'object') {
      return decline(1);
    }
    var full = null, candidate = null, prior = null, fullTouched = false;
    try {
      if (Object.getPrototypeOf(source) !== options.expectedPrototype) {
        return decline(2);
      }
      if (typeof own(options.expectedPrototype, 'getExperienceId') !==
          'function' || typeof own(options.expectedPrototype, 'getView') !==
          'function' || typeof own(options.expectedPrototype, 'getNavTree') !==
          'function') {
        return decline(3);
      }
      if (protectsSeedFrom(source)) {
        if (!committedOnAnotherSource(source)) return decline(16);
        for (var s = 0; s < secondarySources.length; ++s)
          if (secondarySources[s].source === source) {
            if (source._cache !== seededCache) return decline(17);
            return resolvedSecondary() || decline(21);
          }
        if (secondarySources.length >= MAX_SECONDARY_SOURCES)
          return decline(18);
        var secondaryCache = Object.getOwnPropertyDescriptor(source, '_cache');
        var secondaryPrior = secondaryCache && secondaryCache.value;
        if (!secondaryCache || !secondaryCache.writable ||
            !secondaryPrior || typeof secondaryPrior !== 'object' ||
            own(secondaryPrior, 'id') !== '' ||
            !Array.isArray(own(secondaryPrior, 'views')) ||
            own(secondaryPrior, 'views').length !== 0)
          return decline(19);
        var secondaryPromise = resolvedSecondary();
        if (!secondaryPromise) return decline(21);
        source._cache = seededCache;
        if (source._cache !== seededCache) {
          try { source._cache = secondaryPrior; } catch (_) {}
          return decline(20);
        }
        secondarySources.push({source: source, prior: secondaryPrior});
        seeds = bump(seeds);
        reason = 0;
        return secondaryPromise;
      }
      if (seededSource === source && source._cache === seededCache)
        return root.Promise.resolve(undefined);
      var descriptor = Object.getOwnPropertyDescriptor(source, '_cache');
      prior = descriptor && descriptor.value;
      if (!descriptor || !descriptor.writable ||
          !prior || typeof prior !== 'object' ||
          own(prior, 'id') !== '' ||
          !Array.isArray(own(prior, 'views')) ||
          own(prior, 'views').length !== 0) {
        return decline(5);
      }
      var adapter = root.__kfcStoreFetchAdapterV1;
      full = root.KfcFullOverlay;
      var adapterState = adapter && typeof adapter.status === 'function' &&
          adapter.status();
      var fullState = full && typeof full.status === 'function' &&
          full.status();
      if (!adapterState || !adapterState.installed ||
          !adapterState.ownsFetch || !fullState || !fullState.installed ||
          typeof adapter.syntheticExperience !== 'function' ||
          typeof adapter.confirmDetailViewsInExperience !== 'function' ||
          typeof full.overlayExperience !== 'function' ||
          typeof full.confirmNavigationInExperience !== 'function' ||
          typeof full.confirmViewsInExperience !== 'function' ||
          typeof full.uninstall !== 'function') {
        return decline(6);
      }
      var seed = adapter.syntheticExperience(deferred ?
        {deferInitialView: true} : {initialViewId: initialViewId});
      var firstViewId = deferred && seed && seed.views && seed.views[0] ?
        seed.views[0].id : initialViewId;
      if (!uuid.test(firstViewId || '') ||
          !validExperience(seed, firstViewId)) {
        return decline(7);
      }
      stage = 2;
      if (deferred) {
        // The Store obtains its configured section id only at its first
        // getView() call. The initial local graph is complete, but the full
        // overlay is committed by observeFirstView() after that id is known.
        candidate = seed;
        var provisional = root.Promise.resolve(undefined);
        if (!provisional || typeof provisional.then !== 'function') {
          return decline(8);
        }
        source._cache = candidate;
        if (source._cache !== candidate) {
          try { source._cache = prior; } catch (_) { errors = bump(errors); }
          return decline(9);
        }
        seededSource = source;
        seededCache = candidate;
        seededPrior = prior;
        pendingFirstView = true;
        stage = 3;
        reason = 0;
        seeds = bump(seeds);
        return provisional.then(function (value) { return value; },
          function (error) {
            if (seededSource === source) {
              rollback(source, prior, seededCache, full);
              clearSeed();
            }
            throw error;
          });
      }
      fullTouched = true;
      candidate = full.overlayExperience(seed);
      if (root.__kfcStoreEnableV2VisualTrialV1 === true &&
          (!candidate || full.status().mode !== 'draft_v2' ||
           !root.KfcColdInlineFirstView ||
           !root.KfcColdInlineFirstView.bind(candidate, initialViewId))) {
        full.uninstall();
        return decline(10);
      }
      if (!validExperience(candidate, initialViewId) ||
          !full.confirmNavigationInExperience(candidate)) {
        full.uninstall();
        return decline(10);
      }
      stage = 4;
      // Construct the resolved native-shaped result before changing cache.
      var promise = root.Promise.resolve(undefined);
      if (!promise || typeof promise.then !== 'function') {
        full.uninstall();
        return decline(8);
      }
      source._cache = candidate;
      if (source._cache !== candidate ||
          !full.confirmViewsInExperience(candidate) ||
          !adapter.confirmDetailViewsInExperience(candidate)) {
        rollback(source, prior, candidate, full);
        return decline(11);
      }
      seededSource = source;
      seededCache = candidate;
      seededPrior = prior;
      seeds = bump(seeds);
      stage = 5;
      reason = 0;
      // A nonstandard Promise implementation that rejects must not leave a
      // committed cache behind. Normal Promise.resolve(undefined) cannot
      // reject, but preserving this transaction is cheap.
      return promise.then(function (value) { return value; },
        function (error) {
          rollback(source, prior, candidate, full);
          if (seededSource === source) clearSeed();
          throw error;
        });
    } catch (_) {
      errors = bump(errors);
      stage = 9;
      reason = 12;
      if (fullTouched && candidate) rollback(source, prior, candidate, full);
      else if (fullTouched && full && typeof full.uninstall === 'function') {
        try { full.uninstall(); } catch (_) { errors = bump(errors); }
      }
      else if (candidate) {
        try { if (source._cache === candidate) source._cache = prior; }
        catch (_) { errors = bump(errors); }
      }
      if (seededSource === source) clearSeed();
      declines = bump(declines);
      return null;
    }
  }
  function abandonFirstView(source, code) {
    if (source !== seededSource || !pendingFirstView) return false;
    var prior = seededPrior, candidate = seededCache;
    rollback(source, prior, candidate, root.KfcFullOverlay);
    clearSeed();
    stage = 8;
    reason = code || 13;
    declines = bump(declines);
    return true;
  }
  function noteNavRead(source) {
    // A Store that consumes navigation before its first view does not have
    // the observed startup ordering required for a deferred section id.
    return abandonFirstView(source);
  }
  function observeFirstView(source, id, options) {
    if (!pendingFirstView || source !== seededSource) return false;
    var prior = seededPrior, provisional = seededCache;
    var full = root.KfcFullOverlay, adapter = root.__kfcStoreFetchAdapterV1;
    var candidate = null;
    try {
      if (!options || options.firstCall !== true ||
          options.beforeNav !== true || !options.expectedPrototype ||
          Object.getPrototypeOf(source) !== options.expectedPrototype ||
          source._cache !== provisional || !uuid.test(id || '') ||
          !full || !adapter ||
          typeof adapter.syntheticExperience !== 'function' ||
          typeof adapter.confirmDetailViewsInExperience !== 'function' ||
          typeof full.overlayExperience !== 'function' ||
          typeof full.confirmNavigationInExperience !== 'function' ||
          typeof full.confirmViewsInExperience !== 'function') {
        abandonFirstView(source, 14);
        return false;
      }
      var seed = adapter.syntheticExperience({initialViewId: id});
      if (!validExperience(seed, id)) {
        abandonFirstView(source, 15);
        return false;
      }
      candidate = full.overlayExperience(seed);
      if (root.__kfcStoreEnableV2VisualTrialV1 === true &&
          (!candidate || full.status().mode !== 'draft_v2' ||
           !root.KfcColdInlineFirstView ||
           !root.KfcColdInlineFirstView.bind(candidate, id))) {
        abandonFirstView(source, 15);
        return false;
      }
      if (!validExperience(candidate, id) ||
          !full.confirmNavigationInExperience(candidate) ||
          !full.confirmViewsInExperience(candidate) ||
          !adapter.confirmDetailViewsInExperience(candidate)) {
        abandonFirstView(source, 15);
        return false;
      }
      stage = 4;
      source._cache = candidate;
      if (source._cache !== candidate) {
        if (source._cache === provisional)
          rollback(source, prior, provisional, full);
        else if (full && typeof full.uninstall === 'function')
          full.uninstall();
        clearSeed();
        decline(9);
        return false;
      }
      seededCache = candidate;
      pendingFirstView = false;
      stage = 6;
      reason = 0;
      return true;
    } catch (_) {
      errors = bump(errors);
      stage = 9;
      reason = 12;
      if (source._cache === candidate || source._cache === provisional)
        rollback(source, prior, source._cache, full);
      else if (full && typeof full.uninstall === 'function')
        try { full.uninstall(); } catch (_) { errors = bump(errors); }
      clearSeed();
      declines = bump(declines);
      return false;
    }
  }
  function stop() {
    // A bootstrap exception or explicit uninstall can happen after the
    // first view has committed. Release the same cache transaction in both
    // pending and committed states; rollback checks cache identity.
    if (seededSource)
      rollback(seededSource, seededPrior, seededCache,
        root.KfcFullOverlay);
    armed = false;
    initialViewId = null;
    deferred = false;
    clearSeed();
    stage = 0;
  }
  function refreshPublicViews(productId) {
    // The public account/queue reader may update only views already owned by
    // this committed cold Store experience. A different BGS cache, changed
    // navigation tree, or changed set of view IDs is never replaced here.
    if ((stage !== 5 && stage !== 6) || !seededSource || !seededCache ||
        seededSource._cache !== seededCache ||
        productId !== undefined && productId !== null &&
          (typeof productId !== 'string' || productId.length !== 36))
      return false;
    var full = root.KfcFullOverlay;
    if (!full || typeof full.status !== 'function' ||
        full.status().active !== true) return false;
    var method = productId === null ?
      full.refreshQueueViewInExperience : productId === undefined ?
      full.refreshAccountViewsInExperience :
      full.refreshInstallViewsInExperience;
    if (typeof method !== 'function') return false;
    try {
      var prior = seededCache;
      var next = productId === undefined || productId === null ? method(prior) :
        method(prior, productId);
      if (!next || next === prior || next.id !== prior.id ||
          next.navTree !== prior.navTree ||
          !Array.isArray(next.views) ||
          next.views.length !== prior.views.length) return false;
      for (var i = 0; i < prior.views.length; ++i)
        if (!prior.views[i] || !next.views[i] ||
            prior.views[i].id !== next.views[i].id) return false;
      return commitCache(prior, next);
    } catch (_) { errors = bump(errors); return false; }
  }
  function refreshQueueViews() {
    return refreshPublicViews(null);
  }
  function cartViewSignature() {
    // A cache replacement does not necessarily repaint a mounted
    // StandaloneView. Expose only the visible Cart children so the public
    // feed can request a repaint when the displayed queue actually changes.
    if ((stage !== 5 && stage !== 6) || !seededSource || !seededCache ||
        seededSource._cache !== seededCache) return '';
    var full = root.KfcFullOverlay;
    try {
      if (!full || typeof full.status !== 'function' ||
          full.status().active !== true ||
          typeof full.utilityViewIds !== 'function') return '';
      var cartId = full.utilityViewIds().cart;
      if (!uuid.test(cartId || '')) return '';
      var cart = null;
      for (var i = 0; i < seededCache.views.length; ++i) {
        var view = seededCache.views[i];
        if (view.id !== cartId) continue;
        if (cart || !Array.isArray(view.children)) return '';
        cart = view;
      }
      if (!cart) return '';
      var signature = JSON.stringify(cart.children);
      return typeof signature === 'string' && signature.length <= 262144 ?
        signature : '';
    } catch (_) { return ''; }
  }
  function registerSearchResult(viewId) {
    // A typed result exists only in this Store executor. Put its exact raw
    // view in the committed BGS source before opening StandaloneView so the
    // Content SDK does not wait on a remote EMS request for an unknown id.
    if ((stage !== 5 && stage !== 6) || !seededSource || !seededCache ||
        seededSource._cache !== seededCache ||
        typeof viewId !== 'string' ||
        !/^4b464353-5253-8000-8006-[0-9a-f]{12}$/i.test(viewId) ||
        !Array.isArray(seededCache.views) ||
        seededCache.views.length >= 1500) return false;
    var full = root.KfcFullOverlay;
    if (!full || typeof full.status !== 'function' ||
        full.status().active !== true ||
        typeof full.syntheticView !== 'function') return false;
    try {
      var view = full.syntheticView(seededCache.id, viewId);
      if (!view || view.id !== viewId ||
          view.entityType !== 'VIEW' ||
          (view.type !== 'STORE_STANDARD_VIEW' &&
           view.type !== 'STORE_REGULAR_GRID_VIEW') ||
          !Array.isArray(view.children) || !view.children.length ||
          view.children.length > 512) return false;
      var views = seededCache.views.slice(), found = -1;
      for (var i = 0; i < views.length; ++i) {
        if (!views[i] || views[i].id !== viewId) continue;
        if (found !== -1) return false;
        found = i;
      }
      if (found === -1) {
        if (searchViewIds.length >= 8) return false;
        views.push(view);
      } else {
        if (searchViewIds.indexOf(viewId) === -1) return false;
        views[found] = view;
      }
      var next = {}, keys = Object.keys(seededCache);
      for (i = 0; i < keys.length; ++i)
        next[keys[i]] = seededCache[keys[i]];
      next.views = views;
      if (!commitCache(seededCache, next)) return false;
      if (found === -1) searchViewIds.push(viewId);
      return true;
    } catch (_) { errors = bump(errors); return false; }
  }
  root.KfcColdBgsSeed = {
    arm: arm, tryLoad: tryLoad,
    observeFirstView: observeFirstView, noteNavRead: noteNavRead,
    stop: stop, refreshPublicViews: refreshPublicViews,
    refreshQueueViews: refreshQueueViews,
    cartViewSignature: cartViewSignature,
    registerSearchResult: registerSearchResult,
    protectsSeedFrom: protectsSeedFrom,
    committedOnAnotherSource: committedOnAnotherSource,
    status: function () {
      return {armed: armed, deferred: deferred,
        pendingFirstView: pendingFirstView, stage: stage,
        attempts: attempts, seeds: seeds,
        declines: declines, errors: errors, reason: reason,
        secondarySources: secondarySources.length};
    }
  };
})(typeof globalThis !== 'undefined' ? globalThis : this);
