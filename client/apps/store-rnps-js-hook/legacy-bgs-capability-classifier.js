/* Read-only classification of an already captured Store Webpack loader.
 * It inspects cached exports only. A structural match is diagnostic evidence,
 * never authority to alter a bundle or dispatch an install action.
 */
(function (root) {
  'use strict';
  if (!root || root.KfcLegacyBgsCapabilityClassifier) return;

  var UNKNOWN = 99999;
  var MAX_MODULES = 4096;
  var MAX_CACHE = 4096;
  var MODULE_KEY = /^(0|[1-9][0-9]{0,3})$/;

  function own(value, name) {
    if (!value || (typeof value !== 'object' &&
        typeof value !== 'function')) return undefined;
    try {
      var descriptor = Object.getOwnPropertyDescriptor(value, name);
      return descriptor && Object.prototype.hasOwnProperty.call(
        descriptor, 'value') ? descriptor.value : undefined;
    } catch (_) { return undefined; }
  }
  function method(value, name) {
    return typeof own(value, name) === 'function';
  }
  function one(matches) {
    return matches.length === 1 ? matches[0].id : UNKNOWN;
  }
  function empty() {
    return {
      schema: 1, state: 0, entryId: UNKNOWN, moduleCount: UNKNOWN,
      cacheCount: UNKNOWN, bgsCount: 0, bgsModule: UNKNOWN,
      catalogCount: 0, catalogModule: UNKNOWN,
      productCount: 0, productModule: UNKNOWN,
      actionsCount: 0, actionsModule: UNKNOWN,
      searchCount: 0, searchModule: UNKNOWN,
      cartCount: 0, cartModule: UNKNOWN,
      imageCount: 0, imageModule: UNKNOWN,
      imageNetworkOnlyCount: 0, imageBoxOnlyCount: 0,
      navigationCount: 0, navigationModule: UNKNOWN,
      routesCount: 0, routesModule: UNKNOWN,
      sourceState: 0, flags: 0, errors: 0
    };
  }
  function validLoader(req) {
    if (typeof req !== 'function' || !Number.isInteger(req.s) ||
        req.s < 0 || req.s >= MAX_MODULES || !Array.isArray(req.m) ||
        req.m.length < 1 || req.m.length > MAX_MODULES ||
        typeof own(req.m, String(req.s)) !== 'function' ||
        !req.c || typeof req.c !== 'object') return false;
    var entry = own(req.c, String(req.s));
    return !!(entry && own(entry, 'i') === req.s &&
      typeof own(entry, 'exports') !== 'undefined');
  }
  function cacheShape(cache) {
    if (!cache || typeof cache !== 'object' ||
        typeof own(cache, 'id') !== 'string' ||
        !Array.isArray(own(cache, 'views'))) return false;
    var tree = own(cache, 'navTree');
    return !!(tree && typeof tree === 'object' &&
      Array.isArray(own(tree, 'items')));
  }
  function inspect(req, observed) {
    var report = empty();
    try {
      if (!validLoader(req)) return report;
      report.entryId = req.s;
      report.moduleCount = req.m.length;
      var keys = Object.keys(req.c);
      if (keys.length > MAX_CACHE) { report.state = 4; return report; }
      report.cacheCount = keys.length;
      var roles = {
        bgs: [], catalog: [], product: [], actions: [], search: [], cart: [],
        image: [], navigation: [], routes: []
      };
      for (var i = 0; i < keys.length; ++i) {
        var key = keys[i];
        if (!MODULE_KEY.test(key)) continue;
        var id = Number(key);
        if (id >= req.m.length) continue;
        var module = own(req.c, key);
        if (!module || own(module, 'i') !== id) continue;
        var exports = own(module, 'exports');
        if (!exports || typeof exports !== 'object') continue;
        var klass = own(exports, 'default');
        var prototype = own(klass, 'prototype');
        if (method(prototype, 'loadBgsExperience'))
          roles.bgs.push({id: id, klass: klass, prototype: prototype});
        var catalog = own(exports, 'CatalogServerDataSource');
        if (method(own(catalog, 'prototype'), 'getCategory'))
          roles.catalog.push({id: id});
        if (method(exports, 'getProduct')) roles.product.push({id: id});
        if (method(exports, 'executeActions')) roles.actions.push({id: id});
        var types = own(exports, 'TYPE');
        if (typeof klass === 'function' && types &&
            own(types, 'SEARCH') === 'SEARCH' &&
            own(types, 'WISHLIST') === 'WISHLIST')
          roles.search.push({id: id});
        if (method(klass, 'cart')) roles.cart.push({id: id});
        var networkImage = method(exports, 'getNetworkImageURL');
        var boxArt = method(exports, 'getBoxArtUrl');
        if (networkImage && boxArt) roles.image.push({id: id});
        else if (networkImage) ++report.imageNetworkOnlyCount;
        else if (boxArt) ++report.imageBoxOnlyCount;
        // Some Store bundles expose the service through a barrel accessor.
        // The underlying cached module also has a data-valued default export;
        // use that shape without evaluating arbitrary export getters.
        var service = own(exports, 'NavigationService') || klass;
        if (method(service, 'navigate') &&
            own(service, 'navigatorRef') &&
            method(service, 'setParams'))
          roles.navigation.push({id: id});
        var route = own(exports, 'ROUTE');
        if (route && own(route, 'STANDALONE_VIEW') === 'StandaloneView')
          roles.routes.push({id: id});
      }
      var names = ['bgs', 'catalog', 'product', 'actions', 'search', 'cart',
        'image', 'navigation', 'routes'];
      for (var n = 0; n < names.length; ++n) {
        var name = names[n];
        report[name + 'Count'] = roles[name].length;
        report[name + 'Module'] = one(roles[name]);
        // Keep the existing diagnostic wire flags unchanged. The new optional
        // roles are available through their own counts and resolved handles.
        if (n < 6 && roles[name].length) report.flags |= (1 << n);
      }
      var source = own(observed, 'source');
      if (source !== undefined) {
        report.sourceState = 1; // supplied, relationship not yet proved
        if (roles.bgs.length === 1 && source &&
            (typeof source === 'object' || typeof source === 'function') &&
            Object.prototype.isPrototypeOf.call(
              roles.bgs[0].prototype, source)) {
          report.sourceState = 2;
          report.flags |= 64;
          if (cacheShape(own(source, '_cache'))) {
            report.sourceState = 3;
            report.flags |= 128;
          }
        }
      }
      // BGS is the family-defining role. A duplicate optional role must not
      // hide a unique BGS source, including before that source is loaded:
      // its module remains UNKNOWN and the companion resolver omits it. The
      // count still reports the ambiguity. A duplicate BGS refuses the family.
      report.state = roles.bgs.length > 1 ? 3 :
        roles.bgs.length === 1 ? 2 : 1;
    } catch (_) { report.errors = 1; report.state = 4; }
    return report;
  }
  function line(report) {
    if (!report || report.schema !== 1) return null;
    var fields = ['state', 'entryId', 'moduleCount', 'cacheCount',
      'bgsCount', 'bgsModule', 'catalogCount', 'catalogModule',
      'productCount', 'productModule', 'actionsCount', 'actionsModule',
      'searchCount', 'searchModule', 'cartCount', 'cartModule',
      'sourceState', 'flags', 'errors'];
    var values = [];
    for (var i = 0; i < fields.length; ++i) {
      var value = report[fields[i]];
      if (!Number.isInteger(value) || value < 0 || value > UNKNOWN)
        return null;
      values.push(value);
    }
    return 'kfclbgs1|' + values.join('|');
  }
  Object.defineProperty(root, 'KfcLegacyBgsCapabilityClassifier', {
    value: Object.freeze({inspect: inspect, line: line}),
    configurable: false, writable: false
  });
})(typeof globalThis === 'object' ? globalThis : this);
