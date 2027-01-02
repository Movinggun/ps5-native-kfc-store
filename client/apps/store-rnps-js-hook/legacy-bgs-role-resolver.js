/* Read-only handles for naturally cached roles in the active Store loader.
 * The caller supplies the loader captured from the Store executor. No module
 * is required or evaluated here. A role is usable only when its cached export
 * has a unique shape and still belongs to that loader after classification.
 * These handles do not authorize a Store overlay or an Install action.
 */
(function (root) {
  'use strict';
  if (!root || root.KfcLegacyBgsRoleResolver) return;

  var UNKNOWN = 99999;
  var names = ['bgs', 'catalog', 'product', 'actions', 'search', 'cart',
    'image', 'navigation', 'routes'];

  function own(value, key) {
    if (!value || (typeof value !== 'object' &&
        typeof value !== 'function')) return undefined;
    try {
      var descriptor = Object.getOwnPropertyDescriptor(value, key);
      return descriptor && Object.prototype.hasOwnProperty.call(
        descriptor, 'value') ? descriptor.value : undefined;
    } catch (_) { return undefined; }
  }
  function method(value, name) {
    return typeof own(value, name) === 'function';
  }
  function shape(name, exports) {
    var klass = own(exports, 'default');
    var prototype = own(klass, 'prototype');
    if (name === 'bgs') return method(prototype, 'loadBgsExperience');
    if (name === 'catalog') {
      var catalog = own(exports, 'CatalogServerDataSource');
      return method(own(catalog, 'prototype'), 'getCategory');
    }
    if (name === 'product') return method(exports, 'getProduct');
    if (name === 'actions') return method(exports, 'executeActions');
    if (name === 'search') {
      var types = own(exports, 'TYPE');
      return typeof klass === 'function' && types &&
        own(types, 'SEARCH') === 'SEARCH' &&
        own(types, 'WISHLIST') === 'WISHLIST';
    }
    if (name === 'cart') return method(klass, 'cart');
    if (name === 'image') return method(exports, 'getNetworkImageURL') &&
      method(exports, 'getBoxArtUrl');
    if (name === 'navigation') {
      var service = own(exports, 'NavigationService') || klass;
      return method(service, 'navigate') &&
        !!own(service, 'navigatorRef') && method(service, 'setParams');
    }
    if (name === 'routes') return own(own(exports, 'ROUTE'),
      'STANDALONE_VIEW') === 'StandaloneView';
    return false;
  }
  function empty(state, report) {
    return Object.freeze({schema: 1, state: state,
      entryId: report ? report.entryId : UNKNOWN,
      moduleCount: report ? report.moduleCount : UNKNOWN,
      cacheCount: report ? report.cacheCount : UNKNOWN,
      sourceState: report ? report.sourceState : 0,
      imageCachedBoth: report ? report.imageCount : 0,
      imageNetworkOnly: report ? report.imageNetworkOnlyCount : 0,
      imageBoxOnly: report ? report.imageBoxOnlyCount : 0,
      roles: null});
  }
  function inspect(req, observed) {
    var classifier = root.KfcLegacyBgsCapabilityClassifier;
    if (!classifier || typeof classifier.inspect !== 'function')
      return empty(0, null);
    var report;
    try { report = classifier.inspect(req, observed); }
    catch (_) { return empty(4, null); }
    if (!report || report.state !== 2 || report.bgsCount !== 1)
      return empty(report && report.state || 0, report);
    // A supplied source must actually inherit from the selected BGS class.
    // Empty _cache is allowed for diagnosis, but no overlay can use it yet.
    if (observed !== undefined && report.sourceState < 2)
      return empty(4, report);
    var roles = {}, ambiguousMask = 0;
    try {
      for (var i = 0; i < names.length; ++i) {
        var name = names[i];
        var id = report[name + 'Module'];
        if (report[name + 'Count'] === 0) {
          roles[name] = null;
          continue;
        }
        if (name !== 'bgs' && report[name + 'Count'] > 1) {
          // This role is unsafe to decorate, but it does not change the
          // already-unique BGS source relationship.
          ambiguousMask |= (1 << i);
          roles[name] = null;
          continue;
        }
        if (report[name + 'Count'] !== 1 || !Number.isInteger(id) ||
            id < 0 || id >= report.moduleCount ||
            typeof own(req.m, String(id)) !== 'function')
          return empty(4, report);
        var module = own(req.c, String(id));
        var exports = own(module, 'exports');
        if (!module || own(module, 'i') !== id ||
            !exports || typeof exports !== 'object' ||
            !shape(name, exports)) return empty(4, report);
        roles[name] = Object.freeze({moduleId: id, exports: exports});
      }
      return Object.freeze({schema: 1, state: 2,
        entryId: report.entryId, moduleCount: report.moduleCount,
        cacheCount: report.cacheCount, sourceState: report.sourceState,
        imageCachedBoth: report.imageCount,
        imageNetworkOnly: report.imageNetworkOnlyCount,
        imageBoxOnly: report.imageBoxOnlyCount,
        ambiguousMask: ambiguousMask,
        roles: Object.freeze(roles)});
    } catch (_) { return empty(4, report); }
  }
  Object.defineProperty(root, 'KfcLegacyBgsRoleResolver', {
    value: Object.freeze({inspect: inspect}),
    configurable: false, writable: false
  });
})(typeof globalThis === 'object' ? globalThis : this);
