/* Store-side reader for the native, read-only live visual projection.
 * This module makes no request until arm() receives the worker's nonce.
 * The Store integration owns the onProjection callback and any visible UI. */
(function (root) {
  'use strict';
  var slot = '__kfcStoreLiveVisualClientV1';
  if (!root || root[slot]) return;

  var prefix = 'http://127.0.0.1:19181/kfc-store-visual/v1/';
  var noncePattern = /^[0-9a-f]{32}$/;
  var uuidPattern = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
  var etagPattern = /^W\/"[1-9][0-9]{0,15}"$/;
  var maxBody = 256 * 1024;
  var interval = 3000;
  var timeout = 2000;
  var maxRetry = 15000;

  var active = false, nonce = '', onProjection = null, onUnavailable = null;
  var timer = null, watchdog = null, controller = null;
  var generation = 0, request = 0, inFlight = false, stranded = 0;
  var etag = '', lastBody = '', available = false, retry = 0;
  var polls = 0, changed = 0, unchanged = 0, unavailable = 0;
  var rejected = 0, errors = 0, timeouts = 0;

  function clearTimer(name) {
    if (name === 'poll' && timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
    if (name === 'watchdog' && watchdog !== null) {
      root.clearTimeout(watchdog);
      watchdog = null;
    }
  }
  function resetProjection() {
    etag = '';
    lastBody = '';
    available = false;
  }
  function markUnavailable() {
    var notify = available;
    resetProjection();
    if (notify && onUnavailable) {
      try { onUnavailable(); } catch (_) { ++errors; }
    }
  }
  function schedule(delay) {
    if (!active || timer !== null) return;
    timer = root.setTimeout(function () {
      timer = null;
      poll();
    }, delay);
  }
  function backoff() {
    retry = retry < 3 ? retry + 1 : 3;
    schedule(Math.min(interval * Math.pow(2, retry - 1), maxRetry));
  }
  function isObject(value) {
    return value !== null && typeof value === 'object' &&
      !Array.isArray(value);
  }
  function integer(value, lo, hi) {
    return typeof value === 'number' && value >= lo && value <= hi &&
      Math.floor(value) === value;
  }
  function boundedText(value, max) {
    return typeof value === 'string' && value.length > 0 &&
      value.length <= max;
  }
  function forbiddenFields(value) {
    var pending = [{value: value, depth: 0}], visited = 0;
    while (pending.length) {
      var item = pending.pop();
      if (++visited > 16000 || item.depth > 32) return true;
      if (!item.value || typeof item.value !== 'object') continue;
      var keys = Object.keys(item.value);
      for (var i = 0; i < keys.length; ++i) {
        var key = keys[i].toLowerCase();
        if (key === 'packageselections' || key === 'packageid' ||
            key === 'downloadurl' || key === 'ticket' ||
            key === 'bearer' || key === 'token' ||
            key === 'authorization' || key === 'password' ||
            key === 'secret' || key === 'accesstoken' ||
            key === 'refreshtoken' || key === 'cookie') return true;
        pending.push({value: item.value[keys[i]], depth: item.depth + 1});
      }
    }
    return false;
  }
  function validV2Layout(layout) {
    if (!isObject(layout) || layout.version !== 2 ||
        Object.keys(layout).length !== 2 || !Array.isArray(layout.tabs) ||
        layout.tabs.length < 1 || layout.tabs.length > 12) return false;
    var id = /^[a-z][a-z0-9-]{0,39}$/;
    var productId = /^KF0000-KFCB00000_00-[0-9A-F]{16}$/;
    var tabIds = Object.create(null), visibleTabs = 0, sectionCount = 0;
    for (var t = 0; t < layout.tabs.length; ++t) {
      var tab = layout.tabs[t];
      if (!isObject(tab) || Object.keys(tab).length !== 4 ||
          !id.test(tab.id) || tabIds[tab.id] ||
          !boundedText(tab.label, 40) || typeof tab.visible !== 'boolean' ||
          !Array.isArray(tab.sections) || tab.sections.length < 1 ||
          tab.sections.length > 20) return false;
      tabIds[tab.id] = true;
      if (tab.visible) ++visibleTabs;
      sectionCount += tab.sections.length;
      if (sectionCount > 96) return false;
      var sectionIds = Object.create(null), visibleSections = 0;
      for (var s = 0; s < tab.sections.length; ++s) {
        var section = tab.sections[s];
        if (!isObject(section) || Object.keys(section).length !== 14 ||
            !id.test(section.id) || sectionIds[section.id] ||
            ['hero', 'banner', 'shelf', 'grid'].indexOf(section.type) < 0 ||
            !boundedText(section.title, 80) ||
            typeof section.headline !== 'string' || section.headline.length > 80 ||
            typeof section.summary !== 'string' || section.summary.length > 280 ||
            typeof section.visible !== 'boolean' || !isObject(section.layout) ||
            Object.keys(section.layout).length !== 3 ||
            ['full', 'half', 'third'].indexOf(section.layout.width) < 0 ||
            ['compact', 'standard', 'tall'].indexOf(section.layout.height) < 0 ||
            !integer(section.layout.columns, 2, 6) ||
            typeof section.featuredProductId !== 'string' ||
            (section.featuredProductId && !productId.test(section.featuredProductId)) ||
            ['auto', 'campaign', 'hero', 'cover'].indexOf(section.artworkMode) < 0 ||
            ['auto', 'all', 'base', 'ps5', 'ps4', 'update', 'dlc', 'extras']
              .indexOf(section.pool) < 0 ||
            !Array.isArray(section.pinnedProductIds) ||
            section.pinnedProductIds.length > 12 ||
            !section.pinnedProductIds.every(function (value) { return productId.test(value); }) ||
            !Array.isArray(section.excludedProductIds) ||
            section.excludedProductIds.length > 50 ||
            !section.excludedProductIds.every(function (value) { return productId.test(value); }) ||
            typeof section.includeNew !== 'boolean' ||
            !(section.limit === null || integer(section.limit, 1, 100))) return false;
        sectionIds[section.id] = true;
        if (section.visible) ++visibleSections;
      }
      if (tab.visible && !visibleSections) return false;
    }
    return visibleTabs > 0;
  }
  function validProjection(value) {
    if (!isObject(value)) return false;
    var keys = Object.keys(value);
    var hasLayout = Object.prototype.hasOwnProperty.call(value, 'nativeStoreLayout');
    var hasV2 = Object.prototype.hasOwnProperty.call(value, 'nativeStoreLayoutV2');
    if (hasLayout && hasV2 || keys.length !== (hasLayout || hasV2 ? 4 : 3) ||
        !Object.prototype.hasOwnProperty.call(value, 'view') ||
        !Object.prototype.hasOwnProperty.call(value, 'categoryResponse') ||
        !Object.prototype.hasOwnProperty.call(value, 'categoryPages')) return false;
    if (hasV2 && !validV2Layout(value.nativeStoreLayoutV2)) return false;
    if (hasLayout) {
      var layout = value.nativeStoreLayout;
      if (!isObject(layout) || layout.version !== 1 ||
          !Array.isArray(layout.tabs) || layout.tabs.length !== 5 ||
          !Array.isArray(layout.sections) || layout.sections.length !== 35 ||
          layout.tabs.some(function (tab) { return !isObject(tab) ||
            !boundedText(tab.id, 40) || !boundedText(tab.label, 40) ||
            typeof tab.visible !== 'boolean'; }) ||
          layout.sections.some(function (section) { return !isObject(section) ||
            !boundedText(section.key, 100) || !boundedText(section.title, 80) ||
            typeof section.visible !== 'boolean'; })) return false;
    }
    var view = value.view, first = value.categoryResponse;
    var pages = value.categoryPages;
    if (!isObject(view) || !Array.isArray(view.children) ||
        view.children.length < 1 || view.children.length > 64 ||
        !isObject(first) || !uuidPattern.test(first.categoryId) ||
        !integer(first.totalNumProducts, 1, 1000) ||
        !Array.isArray(pages) || pages.length < 1 || pages.length > 50)
      return false;
    var shelf = false;
    for (var i = 0; i < view.children.length; ++i) {
      var child = view.children[i];
      if (isObject(child) && child.componentType === 'STRAND' &&
          isObject(child.attributes) &&
          child.attributes.categoryId === first.categoryId &&
          boundedText(child.attributes.title, 200)) shelf = true;
    }
    if (!shelf) return false;
    var covered = [], count = 0;
    for (i = 0; i < pages.length; ++i) {
      var page = pages[i];
      if (!isObject(page) || page.categoryId !== first.categoryId ||
          page.totalNumProducts !== first.totalNumProducts ||
          !integer(page.offset, 0, first.totalNumProducts - 1) ||
          !integer(page.limit, 1, 1000) ||
          !Array.isArray(page.products) || page.products.length < 1 ||
          page.products.length > page.limit ||
          page.numProducts !== page.products.length ||
          page.offset + page.products.length > first.totalNumProducts)
        return false;
      for (var j = 0; j < page.products.length; ++j) {
        var product = page.products[j], pos = page.offset + j;
        if (covered[pos] || !isObject(product) ||
            !boundedText(product.id, 100) ||
            !boundedText(product.name, 300)) return false;
        covered[pos] = true;
        ++count;
      }
    }
    if (count !== first.totalNumProducts || forbiddenFields(value)) return false;
    return true;
  }
  function header(response, name) {
    try {
      if (response.headers && typeof response.headers.get === 'function')
        return response.headers.get(name) || '';
    } catch (_) {}
    return '';
  }
  function finish(id, gen, kind) {
    if (id !== request || gen !== generation) return false;
    clearTimer('watchdog');
    inFlight = false;
    controller = null;
    if (kind === 'ok') {
      retry = 0;
      schedule(interval);
    } else backoff();
    return true;
  }
  function failed(id, gen, kind) {
    if (!active || id !== request || gen !== generation) return;
    if (kind === 'reject') ++rejected;
    else ++errors;
    markUnavailable();
    finish(id, gen, 'error');
  }
  function handleResponse(id, gen, response) {
    if (!active || id !== request || gen !== generation) return null;
    if (!response || typeof response.status !== 'number')
      throw new Error('visual-response');
    if (response.status === 503) {
      ++unavailable;
      markUnavailable();
      finish(id, gen, 'error');
      return null;
    }
    if (response.status === 304) {
      if (!available || !etag) throw new Error('visual-unexpected-304');
      ++unchanged;
      finish(id, gen, 'ok');
      return null;
    }
    if (response.status !== 200 || typeof response.text !== 'function')
      throw new Error('visual-status');
    var contentType = header(response, 'Content-Type');
    var contentLength = header(response, 'Content-Length');
    if (contentType && !/^application\/json(?:\s*;|\s*$)/i.test(contentType))
      throw new Error('visual-content-type');
    if (contentLength && (!/^[0-9]{1,6}$/.test(contentLength) ||
        Number(contentLength) < 1 || Number(contentLength) > maxBody))
      throw new Error('visual-content-length');
    return response.text().then(function (body) {
      if (!active || id !== request || gen !== generation) return;
      if (typeof body !== 'string' || body.length < 2 ||
          body.length > maxBody || body.charAt(0) !== '{' ||
          body.charAt(body.length - 1) !== '}')
        throw new Error('visual-body-size');
      var projection = JSON.parse(body);
      if (!validProjection(projection)) throw new Error('visual-shape');
      var nextEtag = header(response, 'ETag');
      if (!etagPattern.test(nextEtag)) nextEtag = '';
      if (!available || body !== lastBody) {
        onProjection(projection);
        ++changed;
      } else ++unchanged;
      lastBody = body;
      etag = nextEtag;
      available = true;
      finish(id, gen, 'ok');
    });
  }
  function poll() {
    if (!active || inFlight || stranded >= 2) return;
    inFlight = true;
    ++polls;
    var gen = generation, id = ++request, timedOut = false;
    var options = {method: 'GET', credentials: 'omit', cache: 'no-store'};
    if (etag) options.headers = {'If-None-Match': etag};
    try {
      controller = typeof root.AbortController === 'function' ?
        new root.AbortController() : null;
      if (controller) options.signal = controller.signal;
      var pending = root.fetch(prefix + nonce, options);
      if (!pending || typeof pending.then !== 'function')
        throw new Error('visual-fetch');
      watchdog = root.setTimeout(function () {
        if (!active || id !== request || gen !== generation) return;
        ++timeouts;
        ++stranded;
        timedOut = true;
        markUnavailable();
        if (controller) {
          try { controller.abort(); } catch (_) {}
        }
        // Ignore a late response. At most two unresolved transports may be
        // stranded when AbortController is absent or ineffective.
        finish(id, gen, 'error');
        ++request;
      }, timeout);
      pending.then(function (response) {
        return handleResponse(id, gen, response);
      }).then(null, function () {
        failed(id, gen, 'error');
      }).then(function () {
        if (timedOut && gen === generation && stranded > 0) {
          --stranded;
          if (active && !inFlight) schedule(interval);
        }
      }, function () {
        if (timedOut && gen === generation && stranded > 0) {
          --stranded;
          if (active && !inFlight) schedule(interval);
        }
      });
    } catch (_) {
      failed(id, gen, 'error');
    }
  }
  function stop() {
    clearTimer('poll');
    clearTimer('watchdog');
    ++generation;
    ++request;
    if (controller) {
      try { controller.abort(); } catch (_) {}
    }
    controller = null;
    inFlight = false;
    stranded = 0;
    active = false;
    nonce = '';
    onProjection = null;
    onUnavailable = null;
    resetProjection();
    retry = 0;
  }
  function arm(options) {
    if (!options || !noncePattern.test(options.nonce) ||
        typeof options.onProjection !== 'function' ||
        (options.onUnavailable !== undefined &&
         typeof options.onUnavailable !== 'function') ||
        typeof root.fetch !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    stop();
    nonce = options.nonce;
    onProjection = options.onProjection;
    onUnavailable = options.onUnavailable || null;
    polls = changed = unchanged = unavailable = rejected = errors = timeouts = 0;
    active = true;
    schedule(0);
    return true;
  }
  function status() {
    return {active: active, available: available, inFlight: inFlight,
      polls: polls, changed: changed, unchanged: unchanged,
      unavailable: unavailable, rejected: rejected, errors: errors,
      timeouts: timeouts, retry: retry};
  }
  root[slot] = {arm: arm, stop: stop, status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
