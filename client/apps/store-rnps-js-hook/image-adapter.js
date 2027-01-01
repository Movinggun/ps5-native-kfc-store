/* Opt-in image URL shim for NPXS40047 OTA module #529. The stock helper
 * sends unknown image hosts through Sony's remote image proxy, which cannot
 * reach a private LAN address. Only artwork already present in the installed
 * KFC projection and served by the pinned LAN art routes bypasses that proxy.
 * Evaluation alone changes nothing. No download or install path is touched.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreImageAdapterV1';
  if (!root || root[slot]) return;

  var otaSha256 = '88dedcf23c9ad601a65ba4e7aabcee8b10ad5c1abef0751dba48261e534f31fb';
  var maxArmMs = 2000;
  var configuredOrigin = null;
  var packageArt = /^\/api\/art\/[A-Za-z0-9_-]{3,80}\.(?:cover|hero)\.(?:png|jpe?g|webp)$/;
  var metadataArt = /^\/api\/metadata-art\/[A-Za-z0-9_-]{3,80}\.(?:cover|hero)\.(?:png|jpe?g|webp)$/;
  var enrichedArt = /^\/api\/enriched-art\/[a-f0-9]{64}-(?:512x512|1920x1080)\.png$/;
  var campaignArt = /^\/api\/campaign-art\/[a-z0-9][a-z0-9-]{0,60}-[a-f0-9]{16}-(?:hero|feature|thumbnail|panel|browse)\.png$/;
  var campaignArtV2 = /^\/api\/campaign-art\/[a-z0-9][a-z0-9-]{0,41}-[a-f0-9]{16}-[0-9]{3,4}x[0-9]{3,4}-v2-[a-f0-9]{16}\.png$/;
  var campaignSizes = [
    '1920x1080', '1920x658', '1920x418', '1576x600', '1576x360',
    '1576x300', '877x658', '772x579', '772x294', '520x280',
    '520x200', '504x504', '424x127', '418x418', '370x555',
    '370x370', '370x209', '236x236', '236x133'
  ];
  // 0 idle, 1 armed, 2 factory captured, 3 ready, 4 missed,
  // 5 expired, 6 unsupported shape, 7 stopped, 8 factory failed.
  var state = 0;
  // 0 none, 1 verified active HBC digest, 2 OTA loader shape only.
  var gateMode = 0;
  var allowed = null;
  var allowedCount = 0;
  var moduleTable = null;
  var originalFactory = null;
  var factoryShim = null;
  var exportObject = null;
  var originalNetwork = null;
  var originalBoxArt = null;
  var wrappedNetwork = null;
  var wrappedBoxArt = null;
  var timer = null;
  var captures = 0;
  var networkBypass = 0;
  var boxArtBypass = 0;
  var delegatedCalls = 0;
  var errors = 0;


  var renderRequire = null;
  var renderHooks = [];
  var recoveredTiles = 0, suppliedMedia = 0, mediaLoaded = 0, mediaFailed = 0;
  function valueOf(object, name) {
    if (!object || (typeof object !== 'object' && typeof object !== 'function')) return null;
    var descriptor = Object.getOwnPropertyDescriptor(object, name);
    return descriptor && own(descriptor, 'value') ? descriptor.value : null;
  }
  function isLoadingTile(type) {
    // Observed tile wrapper in the already-validated 606/1774 Store bundle.
    // Do not apply this workaround to arbitrary image components.
    if (!type || typeof type !== 'object') return false;
    var inner = valueOf(type, 'render') || valueOf(type, 'type');
    if (!inner || typeof inner !== 'object') return false;
    var leaf = valueOf(inner, 'render') || valueOf(inner, 'type');
    return typeof leaf === 'function' &&
      (valueOf(leaf, 'displayName') || valueOf(leaf, 'name')) === 'm';
  }
  function recoverLoadedTile(type, props) {
    if (!isLoadingTile(type) || valueOf(props, 'isLoadingTileData') !== true) return props;
    try {
      var full = root.KfcFullOverlay, adapter = root.__kfcStoreFetchAdapterV1;
      if (!full || typeof full.status !== 'function' || !adapter || !adapter.status().installed) return props;
      var fullState = full.status();
      if (!fullState.active || !fullState.localFallback) return props;
      var product = valueOf(props, 'product') || valueOf(valueOf(props, 'sku'), 'product');
      var id = valueOf(product, 'id');
      if (typeof id !== 'string' || !adapter.isSyntheticProductId(id)) {
        // The tile name is the exact synthetic catalog ID, not its title or
        // grid position. Re-resolve each render so recycled tiles get new art.
        id = valueOf(props, 'name');
        if (typeof id !== 'string' || !adapter.isSyntheticProductId(id) ||
            typeof adapter.syntheticProductDetail !== 'function') return props;
        product = adapter.syntheticProductDetail(id);
        if (valueOf(product, 'id') !== id) return props;
      }
      var images = valueOf(valueOf(product, 'media'), 'images');
      var selected = null, priority = -1;
      if (Array.isArray(images)) images.forEach(function (image) {
        if (!allowedArt(valueOf(image, 'url'))) return;
        var kind = valueOf(image, 'type');
        var rank = kind === 'GAMEHUB_COVER_ART' ? 2 : kind === 'MASTER' ? 1 : 0;
        if (rank > priority) { selected = image; priority = rank; }
      });
      if (!selected) return props;
      var copy = {}, supplyMedia = valueOf(props, 'media') == null;
      // Never overwrite accessors or mutate props/handlers owned by React.
      var mediaDescriptor = Object.getOwnPropertyDescriptor(props, 'media');
      if (mediaDescriptor && !own(mediaDescriptor, 'value')) return props;
      var keys = Object.getOwnPropertyNames(props);
      if (typeof Object.getOwnPropertySymbols === 'function') keys = keys.concat(Object.getOwnPropertySymbols(props));
      keys.forEach(function (key) {
        if (key !== 'isLoadingTileData' && key !== 'showLoading' && !(key === 'media' && supplyMedia))
          Object.defineProperty(copy, key, Object.getOwnPropertyDescriptor(props, key));
      });
      copy.isLoadingTileData = false;
      copy.showLoading = false;
      if (supplyMedia) {
        // Native tiles consume media.uri, not the catalog's media.images or
        // image.url. Fresh callbacks must not retain another tile's lifecycle.
        copy.media = {uri: valueOf(selected, 'url'), pixelDensity: 2,
          onLoad: function () { mediaLoaded = bump(mediaLoaded); },
          onError: function () { mediaFailed = bump(mediaFailed); }};
        suppliedMedia = bump(suppliedMedia);
      }
      recoveredTiles = bump(recoveredTiles);
      return copy;
    } catch (_) { return props; }
  }
  function observeReact(exports) {
    var original = valueOf(exports, 'createElement');
    if (typeof original !== 'function' || typeof valueOf(exports, 'cloneElement') !== 'function' ||
        typeof valueOf(exports, 'isValidElement') !== 'function' ||
        !Object.getOwnPropertyDescriptor(exports, 'createElement').writable ||
        renderHooks.some(function (hook) { return hook.exports === exports; })) return;
    var wrapper = function (type, props) {
      var recovered = recoverLoadedTile(type, props), args = arguments;
      if (recovered !== props) { args = Array.prototype.slice.call(arguments); args[1] = recovered; }
      return Reflect.apply(original, this, args);
    };
    exports.createElement = wrapper;
    if (exports.createElement === wrapper) renderHooks.push({exports: exports, original: original, wrapper: wrapper});
  }
  function scanRendering() {
    if (!renderRequire || state === 7) return;
    try {
      Object.keys(renderRequire.c).slice(0, 1774).forEach(function (id) {
        try {
          var exports = valueOf(renderRequire.c[id], 'exports');
          observeReact(exports);
          observeReact(valueOf(exports, 'default'));
        } catch (_) {}
      });
    } catch (_) {}
  }

  function bump(number) { return number < 65535 ? number + 1 : 65535; }
  function own(object, key) {
    return Reflect.apply(Object.prototype.hasOwnProperty, object, [key]);
  }
  function matchesRoute(value, route) {
    if (typeof value !== 'string' || !configuredOrigin ||
        value.slice(0, configuredOrigin.length) !== configuredOrigin ||
        value.charAt(configuredOrigin.length) !== '/') return false;
    return route.test(value.slice(configuredOrigin.length));
  }
  function stopTimer() {
    if (timer !== null) {
      root.clearTimeout(timer);
      timer = null;
    }
  }
  function restoreFactory() {
    if (moduleTable && factoryShim && moduleTable[529] === factoryShim) {
      try { moduleTable[529] = originalFactory; }
      catch (_) { errors = bump(errors); }
    }
  }
  function restoreExports() {
    if (!exportObject) return;
    if (wrappedNetwork && exportObject.getNetworkImageURL === wrappedNetwork) {
      try { exportObject.getNetworkImageURL = originalNetwork; }
      catch (_) { errors = bump(errors); }
    }
    if (wrappedBoxArt && exportObject.getBoxArtUrl === wrappedBoxArt) {
      try { exportObject.getBoxArtUrl = originalBoxArt; }
      catch (_) { errors = bump(errors); }
    }
  }
  function allowedArt(value) {
    if (state !== 3 || typeof value !== 'string' || !allowed ||
        !(matchesRoute(value, packageArt) || matchesRoute(value, metadataArt) ||
          matchesRoute(value, enrichedArt) || matchesRoute(value, campaignArt) ||
          matchesRoute(value, campaignArtV2)) ||
        !own(allowed, value)) return false;
    var adapter = root.__kfcStoreFetchAdapterV1;
    try { return !!(adapter && adapter.status().installed); }
    catch (_) { errors = bump(errors); return false; }
  }
  function projectedArt(product) {
    var adapter = root.__kfcStoreFetchAdapterV1;
    if (!product || typeof product.id !== 'string' ||
        !adapter || !adapter.status().installed ||
        !adapter.isSyntheticProductId(product.id)) return null;
    var images = product.media && product.media.images;
    if (!Array.isArray(images) || images.length > 8) return null;
    for (var i = 0; i < images.length; ++i) {
      var url = images[i] && images[i].url;
      if (allowedArt(url)) return url;
    }
    return null;
  }
  function decorate(exports) {
    var networkDescriptor = exports &&
      Object.getOwnPropertyDescriptor(exports, 'getNetworkImageURL');
    var boxDescriptor = exports &&
      Object.getOwnPropertyDescriptor(exports, 'getBoxArtUrl');
    if (!networkDescriptor || !networkDescriptor.writable ||
        typeof networkDescriptor.value !== 'function' ||
        !boxDescriptor || !boxDescriptor.writable ||
        typeof boxDescriptor.value !== 'function') {
      state = 6;
      return false;
    }
    var priorNetwork = networkDescriptor.value;
    var priorBoxArt = boxDescriptor.value;
    var nextNetwork = function (url) {
      if (allowedArt(url)) {
        networkBypass = bump(networkBypass);
        return url;
      }
      delegatedCalls = bump(delegatedCalls);
      return Reflect.apply(priorNetwork, this, arguments);
    };
    var nextBoxArt = function (sku) {
      var url = null;
      try { url = projectedArt(sku && sku.product); }
      catch (_) { errors = bump(errors); }
      if (url) {
        boxArtBypass = bump(boxArtBypass);
        return url;
      }
      delegatedCalls = bump(delegatedCalls);
      return Reflect.apply(priorBoxArt, this, arguments);
    };
    try {
      exports.getNetworkImageURL = nextNetwork;
      if (exports.getNetworkImageURL !== nextNetwork) throw new Error('readonly');
      exports.getBoxArtUrl = nextBoxArt;
      if (exports.getBoxArtUrl !== nextBoxArt) throw new Error('readonly');
      exportObject = exports;
      originalNetwork = priorNetwork;
      originalBoxArt = priorBoxArt;
      wrappedNetwork = nextNetwork;
      wrappedBoxArt = nextBoxArt;
      state = 3;
      return true;
    } catch (_) {
      errors = bump(errors);
      try {
        if (exports.getNetworkImageURL === nextNetwork)
          exports.getNetworkImageURL = priorNetwork;
        if (exports.getBoxArtUrl === nextBoxArt)
          exports.getBoxArtUrl = priorBoxArt;
      } catch (_) { errors = bump(errors); }
      state = 6;
      return false;
    }
  }

  function collectArtwork(adapter, categoryId) {
    var page;
    try { page = adapter.syntheticCategoryPage(categoryId, 0, 1000); }
    catch (_) { return null; }
    if (!page || !Array.isArray(page.products) ||
        page.products.length < 1 || page.products.length > 1000) return null;
    var urls = Object.create(null);
    var count = 0;
    for (var i = 0; i < page.products.length; ++i) {
      var product = page.products[i];
      if (!product || !adapter.isSyntheticProductId(product.id)) return null;
      var images = product.media && product.media.images;
      if (!Array.isArray(images) || images.length > 8) return null;
      for (var j = 0; j < images.length; ++j) {
        var url = images[j] && images[j].url;
        if ((matchesRoute(url, packageArt) || matchesRoute(url, metadataArt) ||
             matchesRoute(url, enrichedArt) || matchesRoute(url, campaignArt)) &&
            !own(urls, url)) {
          urls[url] = true;
          count++;
        }
      }
      var campaign = product.campaignArtwork;
      if (campaign) {
        var bySize = campaign.bySize;
        if (campaign.version !== 2 || !bySize ||
            typeof bySize !== 'object' || Array.isArray(bySize) ||
            Object.keys(bySize).length !== campaignSizes.length) return null;
        for (j = 0; j < campaignSizes.length; ++j) {
          var size = campaignSizes[j];
          url = bySize[size];
          if (!matchesRoute(url, campaignArtV2) ||
              url.indexOf('-' + size + '-v2-') === -1) return null;
          if (!own(urls, url)) {
            urls[url] = true;
            count++;
          }
        }
      }
    }
    return count ? {urls: urls, count: count} : null;
  }

  function armWithMode(options, mode) {
    var adapter = root.__kfcStoreFetchAdapterV1;
    var bgs = root.__kfcStoreBgsAdapterV1;
    if (state !== 0 || !options ||
        (mode === 1 && options.verifiedHbcSha256 !== otaSha256) ||
        (mode !== 1 && mode !== 2) ||
        typeof options.categoryId !== 'string' ||
        typeof options.origin !== 'string' ||
        options.origin.length < 8 || options.origin.length > 255 ||
        !adapter || typeof adapter.isSyntheticProductId !== 'function' ||
        typeof adapter.syntheticCategoryPage !== 'function' ||
        !adapter.status().installed ||
        !bgs || typeof bgs.armVisualOnly !== 'function' ||
        !root.Reflect || typeof root.Reflect.apply !== 'function' ||
        typeof root.setTimeout !== 'function' ||
        typeof root.clearTimeout !== 'function') return false;
    configuredOrigin = options.origin;
    var artwork = collectArtwork(adapter, options.categoryId);
    if (!artwork) {
      configuredOrigin = null;
      return false;
    }
    allowed = artwork.urls;
    allowedCount = artwork.count;
    gateMode = mode;
    state = 1;
    try {
      timer = root.setTimeout(function () {
        if (state === 1 || state === 2) state = 5;
        restoreFactory();
        timer = null;
      }, maxArmMs);
      return true;
    } catch (_) {
      errors = bump(errors);
      allowed = null;
      allowedCount = 0;
      configuredOrigin = null;
      state = 6;
      return false;
    }
  }
  function arm(options) { return armWithMode(options, 1); }
  function armVisualOnly(options) { return armWithMode(options, 2); }

  // Called only by bgs-adapter.js after its strict #606 entry capture.
  function captureLoader(req, mode) {
    if (state !== 1 || gateMode !== mode || !req ||
        typeof req !== 'function' || req.s !== 606 ||
        !Array.isArray(req.m) || req.m.length !== 1774 ||
        typeof req.m[606] !== 'function' ||
        typeof req.m[529] !== 'function' ||
        typeof req.m[1105] !== 'function' ||
        typeof req.m[1107] !== 'function' || !req.c ||
        !req.c[606] || req.c[606].i !== 606) return false;
    captures = bump(captures);
    renderRequire = req;
    scanRendering();
    [0, 1000, 5000].forEach(function (ms) { root.setTimeout(scanRendering, ms); });
    if (own(req.c, 529)) {
      var cached = req.c[529];
      if (!cached || cached.i !== 529 || !cached.exports) {
        state = 6;
        return false;
      }
      stopTimer();
      return decorate(cached.exports);
    }
    moduleTable = req.m;
    originalFactory = moduleTable[529];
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
      moduleTable[529] = factoryShim;
      state = moduleTable[529] === factoryShim ? 2 : 6;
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
    scanRendering();
    if (state === 1) state = 4;
    if (state === 4) {
      restoreFactory();
      stopTimer();
    }
  }
  function uninstall() {
    renderHooks.forEach(function (hook) {
      try { if (hook.exports.createElement === hook.wrapper) hook.exports.createElement = hook.original; } catch (_) {}
    });
    renderHooks = [];
    renderRequire = null;
    restoreFactory();
    restoreExports();
    stopTimer();
    allowed = null;
    allowedCount = 0;
    configuredOrigin = null;
    state = 7;
  }
  function status() {
    return {state: state, gateMode: gateMode, captures: captures,
      allowedUrls: allowedCount, networkBypass: networkBypass,
      boxArtBypass: boxArtBypass, delegatedCalls: delegatedCalls,
      recoveredTiles: recoveredTiles, suppliedMedia: suppliedMedia,
      mediaLoaded: mediaLoaded, mediaFailed: mediaFailed, errors: errors};
  }
  root[slot] = {arm: arm, armVisualOnly: armVisualOnly,
                captureVerifiedLoader: captureVerifiedLoader,
                captureVisualLoader: captureVisualLoader,
                finishBundle: finishBundle, uninstall: uninstall,
                status: status};
})(typeof globalThis !== 'undefined' ? globalThis : this);
