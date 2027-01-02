/* Project the published KFC catalog into the captured, redacted native Store
 * geometry. The 10.20 client owns rendering and turns these raw views into
 * native components. Category data is served locally for the stock STRAND and
 * GRID slots; unknown requests retain the original delivery method. */
(function (root) {
  'use strict';
  if (!root || root.KfcTen20NativeStockExperience) return;
  var ID = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
  var PRODUCT = /^KF0000-KFCB00000_00-[A-F0-9]{16}$/;
  var NEUTRAL = 'never_none_false_false_false';
  function object(value) {
    return value !== null && typeof value === 'object' &&
      !Array.isArray(value);
  }
  function integer(value, low, high) {
    return typeof value === 'number' && isFinite(value) &&
      value === Math.floor(value) && value >= low && value <= high;
  }
  function clone(value) { return JSON.parse(JSON.stringify(value)); }
  function source() {
    var template = root && root.KfcTen20StockGeometry;
    if (!object(template) || !object(template.navTree) ||
        !Array.isArray(template.navTree.items) ||
        template.navTree.items.length !== 5 ||
        !Array.isArray(template.views) || template.views.length !== 35 ||
        template.views[0].type !== 'STORE_EMBEDDED_CAROUSEL_VIEW')
      throw new TypeError('checked native Store geometry required');
    return clone(template);
  }
  function overlay() {
    var api = root && root.KfcFullOverlay;
    if (!api || typeof api.buildDraftPlan !== 'function' ||
        typeof api.buildDetailViews !== 'function' ||
        typeof api.buildCategoryLandingViews !== 'function' ||
        typeof api.overlayFullExperience !== 'function')
      throw new TypeError('checked full overlay required');
    return api;
  }
  function boundedCategories(plan, experience, productCount) {
    if (!plan || !Array.isArray(plan.categoryResponses) ||
        plan.categoryResponses.length < 1 ||
        plan.categoryResponses.length > 100 ||
        !object(experience) || !Array.isArray(experience.views) ||
        experience.views.length > 500 ||
        JSON.stringify(experience).length > 2097152)
      throw new TypeError('bounded native Store experience required');
    var categories = Object.create(null);
    for (var c = 0; c < plan.categoryResponses.length; ++c) {
      var category = plan.categoryResponses[c], products = [];
      if (!object(category) || !ID.test(category.categoryId) ||
          categories[category.categoryId] ||
          !Array.isArray(category.pages) || !category.pages.length ||
          category.pages.length > 50) throw new TypeError('bad native category');
      for (var p = 0; p < category.pages.length; ++p) {
        var page = category.pages[p];
        if (!object(page) || page.categoryId !== category.categoryId ||
            !Array.isArray(page.products) || page.products.length > 200 ||
            !integer(page.offset, 0, 1000) ||
            !integer(page.totalNumProducts, 0, productCount))
          throw new TypeError('bad native category page');
        for (var i = 0; i < page.products.length; ++i) {
          var item = page.products[i];
          if (!object(item) || !PRODUCT.test(item.id) ||
              products[page.offset + i])
            throw new TypeError('bad native category product');
          products[page.offset + i] = item;
        }
      }
      var first = category.pages[0];
      if (products.length !== first.totalNumProducts)
        throw new TypeError('incomplete native category');
      for (p = 0; p < products.length; ++p)
        if (!products[p]) throw new TypeError('sparse native category');
      categories[category.categoryId] = {
        template: first, products: products
      };
    }
    return categories;
  }
  function browseCategoryId(plan) {
    if (!plan || !Array.isArray(plan.categoryResponses) ||
        !plan.categoryResponses.length)
      throw new TypeError('KFC browse category required');
    var preferred = plan.browsePools && plan.browsePools[0] &&
      plan.browsePools[0].categoryId ||
      plan.sections && plan.sections['BROWSE/BROWSE'] &&
      plan.sections['BROWSE/BROWSE'].categories &&
      plan.sections['BROWSE/BROWSE'].categories[0] &&
      plan.sections['BROWSE/BROWSE'].categories[0].categoryId;
    for (var i = 0; i < plan.categoryResponses.length; ++i)
      if (plan.categoryResponses[i].categoryId === preferred)
        return preferred;
    return plan.categoryResponses[0].categoryId;
  }
  function seedInitialInstallChecking(detail) {
    // The account can be primed before the Store bundle creates its first
    // experience. That initial signed-in detail must not show a false
    // unavailable result while the native Install status is still unknown.
    if (root.__kfcTen20NativeInstallCandidateV1 !== true ||
        !root.__kfcStoreAccountStateV1 ||
        root.__kfcStoreAccountStateV1.state !== 'signed_in' ||
        root.__kfcStoreInstallStateV1 &&
        root.__kfcStoreInstallStateV1.state !== 'checking_availability')
      return false;
    if (!Array.isArray(detail.views)) return false;
    if (!root.__kfcTen20InitialInstallAvailabilityMsV1)
      root.__kfcTen20InitialInstallAvailabilityMsV1 = Date.now();
    if (!root.__kfcStoreInstallStateV1)
      root.__kfcStoreInstallStateV1 = {state: 'checking_availability'};
    for (var i = 0; i < detail.views.length; ++i) {
      var view = detail.views[i], cta = null, message = null;
      if (!object(view) || !Array.isArray(view.children)) continue;
      for (var j = 0; j < view.children.length; ++j) {
        var child = view.children[j];
        if (child.name === 'KFC install-cta') cta = child;
        if (child.name === 'KFC account-status-1') message = child;
      }
      if (!cta || !message || !object(cta.attributes) ||
          !object(message.attributes) ||
          cta.attributes.text !== 'Install unavailable' ||
          cta.attributes.isButton !== false ||
          cta.attributes.isFocusable !== false ||
          cta.attributes.link ||
          message.attributes.text !==
            'Installing from this Store is unavailable right now.') continue;
      cta.attributes.text = 'Checking availability';
      message.attributes.text = 'Checking this console for install access...';
    }
    return true;
  }
  function build(storeSafe) {
    if (!object(storeSafe) || !object(storeSafe.nativeStoreLayout) ||
        storeSafe.nativeStoreLayout.version !== 1)
      throw new TypeError('published stock-slot layout required');
    var api = overlay(), template = source();
    var plan = api.buildDraftPlan(template, storeSafe);
    var detail = api.buildDetailViews(storeSafe, {}, browseCategoryId(plan));
    var initialInstallChecking = seedInitialInstallChecking(detail);
    var experience = api.overlayFullExperience(template, plan, detail, storeSafe);
    var products = storeSafe && storeSafe.categoryResponse &&
      storeSafe.categoryResponse.totalNumProducts;
    if (!integer(products, 1, 1000) || !object(experience) ||
        !Array.isArray(experience.navTree && experience.navTree.items) ||
        !Array.isArray(experience.views) ||
        !detail || !Array.isArray(detail.detailViewMap) ||
        detail.detailViewMap.length !== products)
      throw new TypeError('native Store projection incomplete');
    var categories = boundedCategories(plan, experience, products);
    var landingPairs = api.buildCategoryLandingViews(plan.categoryResponses);
    if (!Array.isArray(landingPairs) ||
        landingPairs.length !== Object.keys(categories).length)
      throw new TypeError('native category landing views required');
    var landingViews = Object.create(null);
    for (var l = 0; l < landingPairs.length; ++l) {
      var landing = landingPairs[l];
      if (!object(landing) || !ID.test(landing.categoryId) ||
          !categories[landing.categoryId] || landingViews[landing.categoryId] ||
          !object(landing.view) || !ID.test(landing.view.id) ||
          landing.view.type !== 'STORE_REGULAR_GRID_VIEW' ||
          landing.view.entityType !== 'VIEW' ||
          !Array.isArray(landing.view.children) ||
          JSON.stringify(landing.view).length > 131072)
        throw new TypeError('invalid native category landing view');
      landingViews[landing.categoryId] = landing.view;
    }
    var detailIds = [], productDetails = Object.create(null);
    for (var d = 0; d < detail.detailViewMap.length; ++d) {
      var pair = detail.detailViewMap[d];
      if (!PRODUCT.test(pair.productId) || !ID.test(pair.viewId) ||
          productDetails[pair.productId])
        throw new TypeError('invalid native detail binding');
      productDetails[pair.productId] = pair.viewId;
      detailIds.push(pair.viewId);
    }
    // The 10.20 product-tile factory treats each page product's `type` as a
    // navigation link type. Retain backend product metadata in the source
    // catalog, but remember only IDs with an exact native detail binding so
    // page() can give those tiles the Store's PRODUCT link type.
    var categoryIds = Object.keys(categories);
    for (var ci = 0; ci < categoryIds.length; ++ci) {
      var mapped = Object.create(null);
      var categoryProducts = categories[categoryIds[ci]].products;
      for (var pi = 0; pi < categoryProducts.length; ++pi)
        if (productDetails[categoryProducts[pi].id])
          mapped[categoryProducts[pi].id] = true;
      Object.defineProperty(categories[categoryIds[ci]],
        'routeProductIds', {value: mapped});
    }
    if (experience.navTree.items.length < 1 ||
        experience.navTree.items.length > 5)
      throw new TypeError('native Store tabs unavailable');
    var catalog = storeSafe.categoryResponse;
    if (!object(catalog) ||
        typeof catalog.country !== 'string' ||
        !/^[A-Z]{2}$/.test(catalog.country) ||
        typeof catalog.language !== 'string' ||
        !/^[a-z]{2,3}-[A-Z]{2}$/.test(catalog.language) ||
        catalog.language.slice(-2) !== catalog.country)
      throw new TypeError('native Store catalog locale required');
    var profile = { age: 18, locale: catalog.language,
      language: catalog.language,
      country: catalog.country, psPlus: NEUTRAL, psNow: NEUTRAL,
      recsSettings: 'enabled' };
    var result = { profile: profile, experience: experience,
      initialInstallChecking: !!initialInstallChecking,
      categories: categories, landingViews: landingViews,
      detailIds: detailIds,
      productDetails: productDetails,
      refreshInputs: {
        browseCategoryId: browseCategoryId(plan),
        utilityCategoryId: plan.utilityCategoryId || browseCategoryId(plan),
        categoryResponses: plan.categoryResponses,
        browsePools: plan.browsePools || null
      },
      coverage: { products: products, tabs: experience.navTree.items.length,
        views: experience.views.length,
        categories: Object.keys(categories).length,
        detailViews: detailIds.length } };
    if (!validSeed({profile: profile, experience: experience}, result))
      throw new TypeError('invalid stock Store seed');
    return result;
  }
  function validSeed(seed, built) {
    try {
      if (!object(seed) || !object(seed.profile) ||
          !integer(seed.profile.age, 1, 120) ||
          !object(seed.experience) || !ID.test(seed.experience.id) ||
          !object(seed.experience.navTree) ||
          !Array.isArray(seed.experience.navTree.items) ||
          seed.experience.navTree.items.length < 1 ||
          seed.experience.navTree.items.length > 5 ||
          !Array.isArray(seed.experience.views) ||
          seed.experience.views.length < 35 ||
          seed.experience.views.length > 500 ||
          !object(built) || !object(built.categories) ||
          !Array.isArray(built.detailIds) ||
          JSON.stringify(seed).length > 2097152) return false;
      var views = Object.create(null);
      for (var v = 0; v < seed.experience.views.length; ++v) {
        var view = seed.experience.views[v];
        if (!object(view) || !ID.test(view.id) || views[view.id] ||
            !Array.isArray(view.children)) return false;
        views[view.id] = true;
      }
      for (var t = 0; t < seed.experience.navTree.items.length; ++t) {
        var tab = seed.experience.navTree.items[t];
        if (!object(tab) || !Array.isArray(tab.items) || !tab.items.length)
          return false;
        for (var s = 0; s < tab.items.length; ++s) {
          var section = tab.items[s];
          if (!object(section) || !Array.isArray(section.links) ||
              section.links.length !== 1 ||
              typeof section.links[0].link !== 'string' ||
              section.links[0].link.slice(0, 9) !== 'EMS_VIEW:' ||
              !views[section.links[0].link.slice(9)]) return false;
        }
      }
      for (var d = 0; d < built.detailIds.length; ++d)
        if (!views[built.detailIds[d]]) return false;
      return true;
    } catch (_) { return false; }
  }
  function page(categories, categoryId, offset, limit) {
    if (!object(categories) || !ID.test(categoryId) ||
        !integer(offset, 0, 1000) || !integer(limit, 1, 1000))
      return null;
    var category = categories[categoryId];
    if (!category || !Array.isArray(category.products)) return null;
    var products = category.products;
    if (offset > products.length) return null;
    var result = clone(category.template);
    result.offset = offset;
    result.limit = limit;
    result.numProducts = Math.min(limit, products.length - offset);
    result.totalNumProducts = products.length;
    result.products = clone(products.slice(offset, offset + limit));
    var mapped = category.routeProductIds;
    for (var i = 0; i < result.products.length; ++i) {
      var item = result.products[i];
      if (object(item) && PRODUCT.test(item.id) &&
          mapped && mapped[item.id]) item.type = 'PRODUCT';
    }
    return result;
  }
  function armCategories(client, built, promiseCtor) {
    if (!object(client) || !object(built) ||
        !object(built.categories) || !object(built.landingViews) ||
        !object(built.experience) ||
        !promiseCtor || typeof promiseCtor.resolve !== 'function') return null;
    var delivery = client.delivery;
    if (!object(delivery) || !Object.isExtensible(delivery) ||
        Object.prototype.hasOwnProperty.call(delivery, 'getCategory'))
      return null;
    var proto = Object.getPrototypeOf(delivery);
    var descriptor = proto &&
      Object.getOwnPropertyDescriptor(proto, 'getCategory');
    if (!descriptor || typeof descriptor.value !== 'function' ||
        delivery.getCategory !== descriptor.value) return null;
    var original = descriptor.value, active = true;
    var counters = { hits: 0, delegated: 0, rejected: 0 };
    function emit() {
      var line = 'kfct20d|1|' + counters.hits + '|' +
        counters.delegated + '|' + counters.rejected;
      try {
        if (typeof root.__kfcTen20NativeDiagnosticLogV1 === 'function')
          root.__kfcTen20NativeDiagnosticLogV1(line);
        else if (root.console && typeof root.console.log === 'function')
          root.console.log(line);
      } catch (_) {}
    }
    function count(key) {
      if (counters[key] < 99) {
        counters[key]++;
        emit();
      }
    }
    function wrapped(experienceId, categoryId, localizedKey, params, onError) {
      // The 10.20 client passes five required values and may also supply a
      // sixth copy of the active experience ID. Preserve every other shape.
      var expectedArgs = arguments.length === 5 ||
        (arguments.length === 6 && arguments[5] === experienceId);
      if (!active || this !== delivery || !expectedArgs ||
          experienceId !== built.experience.id ||
          !ID.test(categoryId) || !built.categories[categoryId]) {
        count('delegated');
        return Reflect.apply(original, this, arguments);
      }
      // This native delivery method supplies the category landing VIEW.
      // STRAND/GRID product pages come from the separate catalog service.
      var result = built.landingViews[categoryId];
      try {
        var reporter = root.__kfcStoreRuntimeFamilyStatusV1;
        if (reporter && typeof reporter.categoryPage === 'function')
          reporter.categoryPage(16, 0, 0, 0, 0, 0,
            !result || result.type !== 'STORE_REGULAR_GRID_VIEW');
      } catch (_) {}
      if (!result || result.type !== 'STORE_REGULAR_GRID_VIEW') {
        count('rejected');
        return promiseCtor.reject(new TypeError('invalid native landing view'));
      }
      count('hits');
      return promiseCtor.resolve(clone(result));
    }
    try {
      Object.defineProperty(delivery, 'getCategory', {
        value: wrapped, writable: true, configurable: true
      });
    } catch (_) { return null; }
    if (delivery.getCategory !== wrapped) return null;
    emit();
    return { status: function () { return clone(counters); },
      stop: function () {
        active = false;
        try { if (delivery.getCategory === wrapped)
          delete delivery.getCategory; } catch (_) {}
      } };
  }
  root.KfcTen20NativeStockExperience = {
    build: build, validSeed: validSeed,
    page: page, armCategories: armCategories
  };
})(typeof globalThis !== 'undefined' ? globalThis : this);
