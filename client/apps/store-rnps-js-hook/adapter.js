/* Offline-tested candidate for injection into the NPXS40047 Elysion global.
 * It overlays a parsed EMS experience and serves only KFC synthetic catalog
 * IDs. The caller must pass Store-safe projection fields, never KFC package
 * selections, credentials, or a full Sony response.
 */
(function (root) {
  'use strict';

  var slot = '__kfcStoreFetchAdapterV1';
  if (!root || root[slot]) return;

  var uuid = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
  var syntheticProduct = /^KF0000-KFCB00000_00-[A-F0-9]{16}$/;
  var syntheticPrefix = 'KF0000-KFCB00000_00-';
  var campaignSizes = [
    '1920x1080', '1920x658', '1920x418', '1576x600', '1576x360',
    '1576x300', '877x658', '772x579', '772x294', '520x280',
    '520x200', '504x504', '424x127', '418x418', '370x555',
    '370x370', '370x209', '236x236', '236x133'
  ];
  var campaignV2Url = /^(https?:\/\/[^/?#@]+)\/api\/campaign-art\/[a-z0-9][a-z0-9-]{0,41}-([a-f0-9]{16})-([0-9]{3,4}x[0-9]{3,4})-v2-[a-f0-9]{16}\.png$/;
  function detailViewId(productId) {
    if (typeof productId !== 'string' || !syntheticProduct.test(productId)) {
      return null;
    }
    var suffix = productId.slice(-16).toLowerCase();
    return suffix.slice(0, 8) + '-' + suffix.slice(8, 12) +
      '-8' + suffix.slice(12, 15) + '-8' + suffix.slice(15) +
      '00-4b4643444554';
  }
  // NP's fixed Store mosaic view is requested during #11852 startup.
  var mosaicViewId = '30dcfcc3-9ad7-11ef-b958-d6b5e1293644';
  var active = null;
  var originalFetch = null;
  var wrappedFetch = null;
  var overlays = 0;
  var syntheticReplies = 0;
  var fallbacks = 0;
  var fetchCalls = 0;
  var emsRequests = 0;
  var syntheticEmsReplies = 0;
  var viewRequests = 0;
  var syntheticViewReplies = 0;
  var overlayAttempts = 0;
  var overlayHooks = 0;

  function own(object, key) {
    return Object.prototype.hasOwnProperty.call(object, key);
  }

  function copy(object) {
    var result = {};
    var keys = Object.keys(object);
    for (var i = 0; i < keys.length; ++i) result[keys[i]] = object[keys[i]];
    return result;
  }

  function integer(value, low, high) {
    return typeof value === 'number' && isFinite(value) &&
      value === Math.floor(value) && value >= low && value <= high;
  }

  function boundedText(value, maximum) {
    return typeof value === 'string' && value.length > 0 &&
      value.length <= maximum && !/[\u0000-\u001f\u007f-\u009f]/.test(value);
  }

  function safeImage(image) {
    var plainUrl = image && typeof image.url === 'string' &&
      /^https?:\/\/[^/?#@]+\/[^?#]*$/i.test(image.url);
    var versionedHero = image && image.type === 'HERO_BANNER' &&
      typeof image.url === 'string' &&
      /^https?:\/\/[^/?#@]+\/api\/art\/[a-f0-9]{24}-hero\.png\?v=2$/i.test(image.url);
    if (!image || typeof image !== 'object' ||
        !boundedText(image.url, 2000) ||
        !(plainUrl || versionedHero) ||
        (image.type !== 'GAMEHUB_COVER_ART' &&
         image.type !== 'MASTER' &&
         image.type !== 'HERO_BANNER' &&
         image.type !== 'PROMO_HERO' &&
         image.type !== 'PROMO_FEATURE' &&
         image.type !== 'PROMO_THUMBNAIL' &&
         image.type !== 'PROMO_PANEL' &&
         image.type !== 'PROMO_BROWSE')) {
      throw new TypeError('projection contains an invalid public artwork URL');
    }
    return {url: image.url, type: image.type, metadata: {}};
  }

  function safeCampaignArtwork(artwork, product, images) {
    var cover = images.filter(function (image) {
      return image.type === 'GAMEHUB_COVER_ART';
    })[0];
    var coverOrigin = cover && /^(https?:\/\/[^/?#@]+)/.exec(cover.url);
    var bySize = artwork && artwork.bySize;
    if (product.packageKind !== 'base' || !artwork ||
        typeof artwork !== 'object' || Array.isArray(artwork) ||
        Object.keys(artwork).length !== 2 || artwork.version !== 2 ||
        !bySize || typeof bySize !== 'object' || Array.isArray(bySize) ||
        Object.keys(bySize).length !== campaignSizes.length || !coverOrigin) {
      throw new TypeError('projection has invalid campaign artwork');
    }
    var safe = {};
    for (var i = 0; i < campaignSizes.length; ++i) {
      var size = campaignSizes[i];
      if (!own(bySize, size)) {
        throw new TypeError('projection has incomplete campaign artwork');
      }
      var url = bySize[size];
      var match = typeof url === 'string' && campaignV2Url.exec(url);
      if (!match || match[1] !== coverOrigin[1] ||
          match[2] !== product.id.slice(-16).toLowerCase() ||
          match[3] !== size) {
        throw new TypeError('projection has invalid campaign artwork URL');
      }
      safe[size] = url;
    }
    return {version: 2, bySize: safe};
  }

  function safeProduct(product) {
    if (!product || typeof product !== 'object' ||
        !syntheticProduct.test(product.id) ||
        !boundedText(product.name, 200) ||
        (product.type !== 'GAME.FULL_GAME' &&
         product.type !== 'GAME.ADD_ON_UNIFIED_ENTITLEMENT')) {
      throw new TypeError('projection contains an invalid synthetic product');
    }
    var images = product.media && product.media.images;
    if (!Array.isArray(images) || images.length > 8) {
      throw new TypeError('projection product images must be a bounded array');
    }
    var result = {
      id: product.id,
      country: product.country,
      language: product.language,
      name: product.name,
      nameEn: boundedText(product.nameEn, 200) ? product.nameEn : product.name,
      type: product.type,
      media: {videos: [], images: images.map(safeImage)}
    };
    if (Array.isArray(product.targetPlatforms)) {
      var platforms = product.targetPlatforms;
      if (platforms.length > 2 || platforms.some(function (value) {
        return value !== 'PS4' && value !== 'PS5';
      })) throw new TypeError('projection has an invalid target platform');
      result.targetPlatforms = platforms.slice();
    }
    if (product.description !== undefined) {
      if (!boundedText(product.description, 700)) {
        throw new TypeError('projection has an invalid description');
      }
      result.description = product.description;
    }
    if (product.genres !== undefined) {
      if (!Array.isArray(product.genres) || product.genres.length > 6 ||
          product.genres.some(function (value) {
            return !boundedText(value, 60);
          })) throw new TypeError('projection has invalid genres');
      result.genres = product.genres.slice();
    }
    if (product.packageKind !== undefined) {
      if (product.packageKind !== 'base' &&
          product.packageKind !== 'update' &&
          product.packageKind !== 'dlc') {
        throw new TypeError('projection has an invalid package kind');
      }
      result.packageKind = product.packageKind;
    }
    if (product.campaignArtwork !== undefined) {
      result.campaignArtwork = safeCampaignArtwork(product.campaignArtwork,
        product, result.media.images);
    }
    return result;
  }

  function safeCategory(page, expectedId, expectedTotal, details) {
    if (!page || typeof page !== 'object' ||
        page.categoryId !== expectedId ||
        page.categoryType !== 'SCP_PRODUCTS' ||
        !integer(page.offset, 0, 100000) ||
        !integer(page.limit, 1, 200) ||
        !integer(page.totalNumProducts, 1, 1000) ||
        page.totalNumProducts !== expectedTotal ||
        !Array.isArray(page.products) ||
        page.products.length > page.limit ||
        page.numProducts !== page.products.length) {
      throw new TypeError('projection contains an invalid category page');
    }
    var products = page.products.map(safeProduct);
    for (var i = 0; i < products.length; ++i) {
      if (own(details, products[i].id)) {
        throw new TypeError('projection contains a duplicate synthetic product');
      }
      var detail = copy(products[i]);
      detail.skus = [];
      detail.offers = {osls: [], skuRelevancy: []};
      details[products[i].id] = detail;
    }
    var category = {
      categoryId: expectedId,
      reportingName: page.reportingName,
      localizedName: page.localizedName,
      country: page.country,
      language: page.language,
      age: page.age,
      sortField: page.sortField,
      sortDirection: page.sortDirection,
      appliedFacets: page.appliedFacets,
      categoryType: 'SCP_PRODUCTS',
      limit: page.limit,
      offset: page.offset,
      numProducts: products.length,
      totalNumProducts: expectedTotal,
      allSortFields: [],
      facets: [],
      products: products
    };
    if (integer(page.maxResults, 1, 1000)) category.maxResults = page.maxResults;
    return category;
  }

  function fallbackUuid(number) {
    return 'fced0000-0000-4000-8000-' +
      ('000000000000' + number.toString(16)).slice(-12);
  }

  // Built entirely from synthetic KFC projection fields. These are only the
  // top-level and navigation fields observed in the captured EMS schema.
  function fallbackExperience(sourceView, sourceShelf, config) {
    if (!uuid.test(sourceView.id) || !uuid.test(sourceView.blueprintId) ||
        !uuid.test(sourceShelf.zoneId) ||
        !boundedText(sourceShelf.id, 100)) {
      throw new TypeError('projection has invalid synthetic view identifiers');
    }
    var experienceId = sourceView.telemetryData &&
      sourceView.telemetryData.emsExperienceId;
    if (!uuid.test(experienceId)) experienceId = fallbackUuid(1);
    var zoneId = sourceShelf.zoneId;
    var componentId = sourceShelf.id;
    var shelf = {
      id: componentId,
      name: 'kfc-shelf',
      zoneId: zoneId,
      offsetX: 160,
      offsetY: 120,
      offsetZ: 0,
      width: 1600,
      height: 330,
      componentType: 'STRAND',
      attributes: {
        strandType: 'SINGLE_ROW',
        aspectRatio: '1:1',
        previewType: 'NONE',
        strandTileType: 'PRODUCT_TILE',
        categoryId: config.categoryId,
        maxResults: config.total,
        title: config.title,
        reportingName: config.title,
        sendAnalyticsImpression: false
      },
      telemetryData: {
        emsComponentId: componentId,
        emsZoneId: zoneId,
        emsCategoryId: config.categoryId
      },
      criteriaGroups: {text: ''}
    };
    var view = {
      id: sourceView.id,
      type: 'STORE_STANDARD_VIEW',
      entityType: 'VIEW',
      blueprintId: sourceView.blueprintId,
      attributes: {
        width: 1920, height: 1080,
        offsetX: 0, offsetY: 0, offsetZ: 0,
        reportingName: config.title,
        fixedExperience: false, fixedVC: false
      },
      extendedAttributes: {pixelDensity: 2, requiredZones: [zoneId]},
      children: [shelf],
      hasExperiment: false,
      telemetryData: {
        emsExperienceId: experienceId,
        emsViewId: sourceView.id,
        emsBlueprintId: sourceView.blueprintId
      },
      criteriaGroups: {text: ''}
    };
    var mosaicBlueprintId = fallbackUuid(3);
    var mosaicView = {
      id: mosaicViewId,
      type: 'STORE_STANDARD_VIEW',
      entityType: 'VIEW',
      blueprintId: mosaicBlueprintId,
      attributes: {
        width: 1920, height: 562,
        offsetX: 0, offsetY: 0, offsetZ: 0,
        reportingName: 'KFC Store mosaic',
        fixedExperience: false, fixedVC: false
      },
      extendedAttributes: {pixelDensity: 2},
      children: [],
      hasExperiment: false,
      telemetryData: {
        emsExperienceId: experienceId,
        emsViewId: mosaicViewId,
        emsBlueprintId: mosaicBlueprintId
      },
      criteriaGroups: {text: ''}
    };
    var names = ['Latest', 'Collections', 'Deals', 'Subscriptions', 'Browse'];
    var tabs = [];
    for (var i = 0; i < names.length; ++i) {
      var slug = names[i].toLowerCase();
      tabs.push({
        id: fallbackUuid(10 + i),
        name: names[i],
        type: 'REGULAR',
        slug: slug,
        alias: 'kfc-store-' + slug,
        items: [{
          id: fallbackUuid(20 + i),
          name: 'KFC Packages',
          type: 'REGULAR',
          slug: 'kfc-packages',
          links: [{link: 'EMS_VIEW:' + view.id, criteriaGroups: {text: ''}}]
        }]
      });
    }
    return {
      id: experienceId,
      navTree: {
        id: fallbackUuid(2),
        name: 'KFC Store',
        type: 'ROOT',
        slug: 'kfc-store-root',
        items: tabs
      },
      views: [mosaicView, view],
      psPlus: {subscription: '', propensity: '', status: ''},
      psNow: {subscription: '', status: ''},
      hasExperiment: false,
      telemetryData: {emsExperienceId: experienceId}
    };
  }

  function exactKeys(value, names) {
    if (!value || typeof value !== 'object' || Array.isArray(value)) return false;
    var keys = Object.keys(value);
    if (keys.length !== names.length) return false;
    for (var i = 0; i < names.length; ++i) if (!own(value, names[i])) return false;
    return true;
  }

  // Keep only the published visual fields. As with the product list, the
  // snapshot must survive changes to the caller's input after validation.
  function nativeLayoutV1(layout) {
    var tabFields = ['id', 'label', 'visible'];
    var sectionFields = ['key', 'title', 'visible', 'featuredProductId',
      'headline', 'summary', 'artworkMode', 'pool', 'pinnedProductIds',
      'excludedProductIds', 'includeNew', 'limit'];
    if (!exactKeys(layout, ['version', 'tabs', 'sections']) ||
        layout.version !== 1 || !Array.isArray(layout.tabs) ||
        layout.tabs.length !== 5 || !Array.isArray(layout.sections) ||
        layout.sections.length !== 35) throw new TypeError('invalid native Store layout');
    var tabs = layout.tabs.map(function (tab) {
      if (!exactKeys(tab, tabFields) || !boundedText(tab.id, 20) ||
          !boundedText(tab.label, 40) || typeof tab.visible !== 'boolean')
        throw new TypeError('invalid native Store layout tab');
      return copy(tab);
    });
    var sections = layout.sections.map(function (section) {
      var item = copy(section || {});
      if (!own(item, 'excludedProductIds')) item.excludedProductIds = [];
      if (!exactKeys(item, sectionFields) || !boundedText(item.key, 100) ||
          !boundedText(item.title, 80) || typeof item.visible !== 'boolean' ||
          typeof item.includeNew !== 'boolean' ||
          !(item.limit === null || integer(item.limit, 1, 100)) ||
          !(item.headline === '' || boundedText(item.headline, 80)) ||
          !(item.summary === '' || boundedText(item.summary, 280)) ||
          ['auto', 'campaign', 'hero', 'cover'].indexOf(item.artworkMode) < 0 ||
          ['auto', 'all', 'base', 'ps5', 'ps4', 'dlc', 'update', 'extras'].indexOf(item.pool) < 0 ||
          !(item.featuredProductId === '' || validId(item.featuredProductId)) ||
          !Array.isArray(item.pinnedProductIds) || item.pinnedProductIds.length > 12 ||
          !item.pinnedProductIds.every(validId) ||
          !Array.isArray(item.excludedProductIds) || item.excludedProductIds.length > 50 ||
          !item.excludedProductIds.every(validId))
        throw new TypeError('invalid native Store layout section');
      item.pinnedProductIds = item.pinnedProductIds.slice();
      item.excludedProductIds = item.excludedProductIds.slice();
      return item;
    });
    function validId(id) { return typeof id === 'string' && syntheticProduct.test(id); }
    return {version: 1, tabs: tabs, sections: sections};
  }

  function nativeLayoutV2(layout, products) {
    if (!exactKeys(layout, ['version', 'tabs']) || layout.version !== 2 ||
        !Array.isArray(layout.tabs) || layout.tabs.length < 1 ||
        layout.tabs.length > 12) throw new TypeError('invalid native Store v2 layout');
    var productIds = Object.create(null);
    for (var p = 0; p < products.length; ++p) productIds[products[p].id] = true;
    var tabIds = Object.create(null);
    var sections = 0;
    var visibleTabs = 0;
    var idPattern = /^[a-z][a-z0-9-]{0,39}$/;
    var types = ['hero', 'banner', 'shelf', 'grid'];
    var widths = ['full', 'half', 'third'];
    var heights = ['compact', 'standard', 'tall'];
    var artwork = ['auto', 'campaign', 'hero', 'cover'];
    var pools = ['auto', 'all', 'base', 'ps5', 'ps4', 'update', 'dlc', 'extras'];
    function optionalText(value, max) {
      return typeof value === 'string' && value.length <= max &&
        value === value.trim() && !/[\u0000-\u001f\u007f-\u009f]/.test(value);
    }
    function references(value, max) {
      if (!Array.isArray(value) || value.length > max) return null;
      var seen = Object.create(null);
      for (var i = 0; i < value.length; ++i) {
        var id = value[i];
        if (typeof id !== 'string' || !syntheticProduct.test(id) ||
            !own(productIds, id) || own(seen, id)) return null;
        seen[id] = true;
      }
      return seen;
    }
    for (var t = 0; t < layout.tabs.length; ++t) {
      var tab = layout.tabs[t];
      if (!exactKeys(tab, ['id', 'label', 'visible', 'sections']) ||
          typeof tab.id !== 'string' || !idPattern.test(tab.id) ||
          own(tabIds, tab.id) || !boundedText(tab.label, 40) ||
          tab.label !== tab.label.trim() || typeof tab.visible !== 'boolean' ||
          !Array.isArray(tab.sections) || tab.sections.length < 1 ||
          tab.sections.length > 20)
        throw new TypeError('invalid native Store v2 tab');
      tabIds[tab.id] = true;
      if (tab.visible) ++visibleTabs;
      sections += tab.sections.length;
      if (sections > 96) throw new TypeError('too many native Store v2 sections');
      var sectionIds = Object.create(null);
      var visibleSections = 0;
      for (var s = 0; s < tab.sections.length; ++s) {
        var section = tab.sections[s];
        if (!exactKeys(section, ['id', 'type', 'title', 'headline', 'summary',
              'visible', 'layout', 'featuredProductId', 'artworkMode', 'pool',
              'pinnedProductIds', 'excludedProductIds', 'includeNew', 'limit']) ||
            typeof section.id !== 'string' || !idPattern.test(section.id) ||
            own(sectionIds, section.id) || types.indexOf(section.type) < 0 ||
            !boundedText(section.title, 80) ||
            section.title !== section.title.trim() ||
            !optionalText(section.headline, 80) ||
            !optionalText(section.summary, 280) ||
            typeof section.visible !== 'boolean' ||
            !exactKeys(section.layout, ['width', 'height', 'columns']) ||
            widths.indexOf(section.layout.width) < 0 ||
            heights.indexOf(section.layout.height) < 0 ||
            !integer(section.layout.columns, 2, 6) ||
            typeof section.featuredProductId !== 'string' ||
            (section.featuredProductId &&
              (!syntheticProduct.test(section.featuredProductId) ||
               !own(productIds, section.featuredProductId))) ||
            artwork.indexOf(section.artworkMode) < 0 ||
            pools.indexOf(section.pool) < 0 ||
            typeof section.includeNew !== 'boolean' ||
            (section.limit !== null && !integer(section.limit, 1, 100)))
          throw new TypeError('invalid native Store v2 section');
        sectionIds[section.id] = true;
        if (section.visible) ++visibleSections;
        var pins = references(section.pinnedProductIds, 12);
        var excluded = references(section.excludedProductIds, 50);
        if (!pins || !excluded || Object.keys(excluded).length >= products.length ||
            (section.featuredProductId && own(excluded, section.featuredProductId)) ||
            Object.keys(pins).some(function (id) { return own(excluded, id); }) ||
            (tab.visible && section.visible && !section.includeNew &&
             !section.pinnedProductIds.length))
          throw new TypeError('invalid native Store v2 placements');
      }
      if (tab.visible && !visibleSections)
        throw new TypeError('native Store v2 tab has no visible sections');
    }
    if (!visibleTabs || JSON.stringify(layout).length > 64 * 1024)
      throw new TypeError('invalid native Store v2 size');
    return JSON.parse(JSON.stringify(layout));
  }

  function compile(projection, options) {
    if (!projection || typeof projection !== 'object' || Array.isArray(projection)) {
      throw new TypeError('Store-safe projection is required');
    }
    var allowV2 = !!(options && options.allowNativeLayoutV2 === true);
    var keys = Object.keys(projection);
    for (var i = 0; i < keys.length; ++i) {
      if (keys[i] !== 'view' && keys[i] !== 'categoryResponse' &&
          keys[i] !== 'categoryPages' && keys[i] !== 'nativeStoreLayout' &&
          !(allowV2 && keys[i] === 'nativeStoreLayoutV2')) {
        throw new TypeError('projection may contain only Store-safe view and category fields');
      }
    }
    if (own(projection, 'nativeStoreLayout') &&
        own(projection, 'nativeStoreLayoutV2'))
      throw new TypeError('projection has conflicting native layouts');
    var first = projection.categoryResponse;
    var children = projection.view && projection.view.children;
    if (!first || !uuid.test(first.categoryId) || !Array.isArray(children) ||
        !integer(first.totalNumProducts, 1, 1000)) {
      throw new TypeError('projection must contain a bounded synthetic category');
    }
    var shelf = null;
    for (i = 0; i < children.length; ++i) {
      if (children[i] && children[i].componentType === 'STRAND' &&
          children[i].attributes && children[i].attributes.categoryId === first.categoryId) {
        shelf = children[i];
        break;
      }
    }
    if (!shelf || !boundedText(shelf.attributes.title, 200)) {
      throw new TypeError('projection must contain its synthetic shelf');
    }
    var pages = Array.isArray(projection.categoryPages) ?
      projection.categoryPages : [first];
    if (pages.length < 1 || pages.length > 1000) {
      throw new TypeError('projection category pages must be bounded');
    }
    var detailById = Object.create(null);
    var pageByOffset = Object.create(null);
    for (i = 0; i < pages.length; ++i) {
      var page = safeCategory(pages[i], first.categoryId,
        first.totalNumProducts, detailById);
      if (own(pageByOffset, String(page.offset))) {
        throw new TypeError('projection has duplicate category offsets');
      }
      pageByOffset[page.offset] = page;
    }
    if (!own(pageByOffset, '0')) {
      throw new TypeError('projection must include category offset zero');
    }
    var productsByPosition = new Array(first.totalNumProducts);
    var pageOffsets = Object.keys(pageByOffset);
    for (i = 0; i < pageOffsets.length; ++i) {
      var placed = pageByOffset[pageOffsets[i]];
      for (var j = 0; j < placed.products.length; ++j) {
        var position = placed.offset + j;
        if (position >= productsByPosition.length || productsByPosition[position]) {
          throw new TypeError('projection category pages overlap or exceed total');
        }
        productsByPosition[position] = placed.products[j];
      }
    }
    for (i = 0; i < productsByPosition.length; ++i) {
      if (!productsByPosition[i]) {
        throw new TypeError('projection must include every category product');
      }
    }
    var promoted = 0;
    for (i = 0; i < productsByPosition.length; ++i) {
      if (productsByPosition[i].campaignArtwork && ++promoted > 6) {
        throw new TypeError('projection has too many campaign products');
      }
    }
    var config = {
      categoryId: first.categoryId,
      title: shelf.attributes.title,
      total: first.totalNumProducts,
      categoryTemplate: pageByOffset[0],
      defaultLimit: pageByOffset[0].limit,
      products: productsByPosition,
      details: detailById,
      detailViewsEnabled: false,
      fallbackEnabled: true,
      forceSyntheticEms: false,
      allowNativeLayoutV2: allowV2,
      nativeStoreLayout: own(projection, 'nativeStoreLayout') ?
        nativeLayoutV1(projection.nativeStoreLayout) : null,
      nativeStoreLayoutV2: allowV2 && own(projection, 'nativeStoreLayoutV2') ?
        nativeLayoutV2(projection.nativeStoreLayoutV2, productsByPosition) : null,
      tabName: undefined,
      sectionName: undefined
    };
    if (options !== undefined) {
      if (!options || typeof options !== 'object' || Array.isArray(options)) {
        throw new TypeError('options must be an object');
      }
      if (options.tabName !== undefined) {
        if (!boundedText(options.tabName, 100)) throw new TypeError('invalid tabName');
        config.tabName = options.tabName;
      }
      if (options.sectionName !== undefined) {
        if (!boundedText(options.sectionName, 100)) throw new TypeError('invalid sectionName');
        config.sectionName = options.sectionName;
      }
      if (options.fallback !== undefined) {
        if (typeof options.fallback !== 'boolean') throw new TypeError('invalid fallback option');
        config.fallbackEnabled = options.fallback;
      }
      if (options.forceSyntheticEms !== undefined) {
        if (typeof options.forceSyntheticEms !== 'boolean') {
          throw new TypeError('invalid forceSyntheticEms option');
        }
        config.forceSyntheticEms = options.forceSyntheticEms;
      }
      if (options.allowNativeLayoutV2 !== undefined &&
          typeof options.allowNativeLayoutV2 !== 'boolean') {
        throw new TypeError('invalid allowNativeLayoutV2 option');
      }
    }
    config.fallbackExperience = fallbackExperience(projection.view, shelf, config);
    return config;
  }

  // Same conservative replacement as kfc-store-ems/overlay.js, in ES5 style
  // so the injected file has no require(), build step, or Node dependency.
  function overlayExperience(experience, config) {
    if (!experience || typeof experience !== 'object' ||
        !experience.navTree || !Array.isArray(experience.navTree.items) ||
        !Array.isArray(experience.views)) return null;
    var tabs = config.tabName === undefined ?
      experience.navTree.items.slice(0, 1) : experience.navTree.items;
    for (var t = 0; t < tabs.length; ++t) {
      var tab = tabs[t];
      if (!tab || (config.tabName !== undefined && tab.name !== config.tabName) ||
          !Array.isArray(tab.items)) continue;
      for (var s = 0; s < tab.items.length; ++s) {
        var item = tab.items[s];
        if (!item || (config.sectionName !== undefined &&
            item.name !== config.sectionName) || !Array.isArray(item.links)) continue;
        for (var l = 0; l < item.links.length; ++l) {
          var match = /^EMS_VIEW:([0-9a-f-]{36})$/i.exec(item.links[l] && item.links[l].link);
          if (!match || !uuid.test(match[1])) continue;
          for (var v = 0; v < experience.views.length; ++v) {
            var view = experience.views[v];
            if (!view || view.id !== match[1] ||
                view.type !== 'STORE_STANDARD_VIEW' ||
                !Array.isArray(view.children)) continue;
            for (var c = 0; c < view.children.length; ++c) {
              var child = view.children[c];
              if (!child || child.componentType !== 'STRAND' ||
                  !child.attributes || !uuid.test(child.attributes.categoryId) ||
                  !(Number(child.width) > 0 && Number(child.height) > 0)) continue;
              var replacement = copy(child);
              replacement.attributes = copy(child.attributes);
              replacement.attributes.categoryId = config.categoryId;
              replacement.attributes.title = config.title;
              replacement.attributes.maxResults = config.total;
              replacement.attributes.sendAnalyticsImpression = false;
              replacement.telemetryData = copy(child.telemetryData || {});
              replacement.telemetryData.emsCategoryId = config.categoryId;
              var updatedChildren = view.children.slice();
              updatedChildren[c] = replacement;
              var updatedView = copy(view);
              updatedView.children = updatedChildren;
              var updatedViews = experience.views.slice();
              updatedViews[v] = updatedView;
              var updated = copy(experience);
              updated.views = updatedViews;
              return updated;
            }
          }
        }
      }
    }
    return null;
  }

  function requestInfo(input, init) {
    try {
      var raw = typeof input === 'string' ? input : input && input.url;
      var method = init && init.method || input && input.method || 'GET';
      if (typeof raw !== 'string' || raw.length > 4096) return null;
      var match = /^https:\/\/([a-z0-9.-]+)(\/[^?#]*)(?:\?([^#]*))?(?:#.*)?$/i.exec(raw);
      if (!match) return null;
      var host = match[1].toLowerCase();
      if (host.length <= 16 || host.length > 80 ||
          host.slice(-16) !== '.playstation.net') return null;
      return {path: match[2], query: match[3] || '',
        method: String(method).toUpperCase()};
    } catch (_) {
      return null;
    }
  }

  function queryNumber(query, name) {
    var parts = query.split('&');
    var found = null;
    for (var i = 0; i < parts.length; ++i) {
      var pair = parts[i].split('=');
      if (pair[0] !== name) continue;
      if (found !== null || pair.length !== 2 || !/^(0|[1-9][0-9]*)$/.test(pair[1])) {
        return -1;
      }
      found = Number(pair[1]);
      if (!integer(found, 0, 100000)) return -1;
    }
    return found;
  }

  function queryUuid(query, name) {
    var parts = query.split('&');
    var found = null;
    for (var i = 0; i < parts.length; ++i) {
      var pair = parts[i].split('=');
      if (pair[0] !== name) continue;
      if (found !== null || pair.length !== 2 || !uuid.test(pair[1])) {
        return null;
      }
      found = pair[1].toLowerCase();
    }
    return found;
  }

  function categoryPage(config, offset, limit) {
    var category = copy(config.categoryTemplate);
    category.offset = offset;
    category.limit = limit;
    category.products = config.products.slice(offset, offset + limit);
    category.numProducts = category.products.length;
    if (config.total > limit) delete category.maxResults;
    return category;
  }

  function makeResponse(body, status) {
    var serialized = JSON.stringify(body);
    if (typeof root.Response === 'function') {
      try {
        var nativeResponse = new root.Response(serialized, {
          status: status,
          headers: {'content-type': 'application/json'}
        });
        if (nativeResponse && typeof nativeResponse.clone === 'function' &&
            typeof nativeResponse.json === 'function' &&
            nativeResponse.headers && typeof nativeResponse.headers.get === 'function' &&
            nativeResponse.ok === (status >= 200 && status < 300)) {
          return nativeResponse;
        }
      } catch (_) {}
    }
    // Fallback matches the interface read by captured psnimbus #433. It is
    // experimental until the console's Response polyfill is inspected.
    var headers = {
      get: function (name) {
        return String(name).toLowerCase() === 'content-type' ? 'application/json' : null;
      },
      has: function (name) { return this.get(name) !== null; }
    };
    return {
      status: status,
      statusText: status === 200 ? 'OK' :
        status === 405 ? 'Method Not Allowed' : 'Not Found',
      ok: status >= 200 && status < 300,
      headers: headers,
      json: function () { return root.Promise.resolve(JSON.parse(serialized)); },
      text: function () { return root.Promise.resolve(serialized); },
      clone: function () { return makeResponse(body, status); }
    };
  }

  function freshFallback(config) {
    ++fallbacks;
    return JSON.parse(JSON.stringify(config.fallbackExperience));
  }

  function overlayJson(response, config) {
    try {
      if (!response || typeof response.json !== 'function') return;
      ++overlayAttempts;
      var originalJson = response.json;
      var wrappedJson = function () {
        var parsed;
        try {
          parsed = originalJson.apply(this, arguments);
        } catch (error) {
          if (active !== config || !config.fallbackEnabled) throw error;
          return root.Promise.resolve(freshFallback(config));
        }
        if (!parsed || typeof parsed.then !== 'function') return parsed;
        return parsed.then(function (body) {
          if (active !== config) return body;
          var updated = overlayExperience(body, config);
          if (updated) {
            ++overlays;
            return updated;
          }
          if (config.fallbackEnabled && (!body || !body.navTree ||
              !Array.isArray(body.views))) return freshFallback(config);
          return body;
        }, function (error) {
          if (active !== config || !config.fallbackEnabled) throw error;
          return freshFallback(config);
        });
      };
      response.json = wrappedJson;
      if (response.json === wrappedJson) ++overlayHooks;
    } catch (_) {
      // Frozen or native responses remain untouched.
    }
  }

  function adaptedFetch(input, init) {
    ++fetchCalls;
    var config = active;
    var info = config && requestInfo(input, init);
    if (info) {
      var defaultView = /^\/api\/ems\/v2\/experiences\/([0-9a-f-]{36})\/defaultView$/i.exec(info.path);
      if (defaultView && uuid.test(defaultView[1]) && info.method === 'GET') {
        var requestedCategory = queryUuid(info.query, 'categoryId');
        var defaultOverlay = root.KfcFullOverlay;
        var knownCategory = false;
        try {
          knownCategory = !!(requestedCategory && defaultOverlay &&
            typeof defaultOverlay.isSyntheticCategory === 'function' &&
            defaultOverlay.isSyntheticCategory(requestedCategory));
        } catch (_) {}
        if (knownCategory) {
          var landing = null;
          var loginDetail = null;
          try {
            if (typeof defaultOverlay.categoryDefaultView === 'function') {
              landing = defaultOverlay.categoryDefaultView(defaultView[1], requestedCategory);
            }
            if (landing &&
                typeof defaultOverlay.accountActionCategoryDetailView === 'function') {
              loginDetail = defaultOverlay.accountActionCategoryDetailView(requestedCategory);
            } else if (landing &&
                typeof defaultOverlay.loginActionCategoryDetailView === 'function') {
              loginDetail = defaultOverlay.loginActionCategoryDetailView(requestedCategory);
            }
          } catch (_) {}
          if (landing && loginDetail) {
            var loginObserver = root.__kfcStoreLoginActionObserverV1;
            if (loginObserver &&
                typeof loginObserver.pressFromCategoryFetch === 'function') {
              try {
                var actionKind = typeof defaultOverlay.accountActionCategoryKind ===
                    'function' ? defaultOverlay.accountActionCategoryKind(requestedCategory) :
                    'sign_in';
                if (loginObserver.pressFromCategoryFetch(requestedCategory,
                    loginDetail, actionKind) === false &&
                    typeof defaultOverlay.categoryDefaultView === 'function') {
                  // The observer may reject when the local account status
                  // channel is unavailable. Rebuild this one synthetic view
                  // so its safe error message is visible immediately.
                  var rejectedView = defaultOverlay.categoryDefaultView(
                    defaultView[1], requestedCategory);
                  if (rejectedView) landing = rejectedView;
                }
              } catch (_) {}
            }
          }
          ++syntheticReplies;
          return root.Promise.resolve(makeResponse(landing || {}, landing ? 200 : 404));
        }
      }
      var viewRequest = /^\/api\/ems\/v2\/experiences\/([0-9a-f-]{36})\/views\/([0-9a-f-]{36})$/i.exec(info.path);
      if (viewRequest && uuid.test(viewRequest[1]) &&
          uuid.test(viewRequest[2]) && info.method === 'GET') {
        ++viewRequests;
        var fullOverlay = root.KfcFullOverlay;
        var syntheticView = null;
        try {
          if (fullOverlay && typeof fullOverlay.syntheticView === 'function') {
            syntheticView = fullOverlay.syntheticView(viewRequest[1], viewRequest[2]);
          }
        } catch (_) {}
        if (syntheticView) {
          ++syntheticReplies;
          ++syntheticViewReplies;
          return root.Promise.resolve(makeResponse(syntheticView, 200));
        }
      }
      var category = /^\/api\/catalog\/v2\/categories\/([^/]+)$/.exec(info.path);
      var fullCategory = false;
      var categoryOverlay = root.KfcFullOverlay;
      if (category && categoryOverlay &&
          typeof categoryOverlay.isSyntheticCategory === 'function') {
        try { fullCategory = categoryOverlay.isSyntheticCategory(category[1]) === true; }
        catch (_) {}
      }
      if (category && (category[1] === config.categoryId || fullCategory)) {
        if (info.method !== 'GET') {
          ++syntheticReplies;
          return root.Promise.resolve(makeResponse({}, 405));
        }
        var offset = queryNumber(info.query, 'offset');
        var limit = queryNumber(info.query, 'limit');
        if (offset === null) offset = 0;
        if (limit === null) limit = config.defaultLimit;
        var validPage = integer(offset, 0, fullCategory ? 1000 : config.total - 1) &&
          integer(limit, 1, 1000);
        var page = null;
        if (validPage) {
          if (fullCategory && typeof categoryOverlay.categoryPage === 'function') {
            try { page = categoryOverlay.categoryPage(category[1], offset, limit); }
            catch (_) {}
          } else {
            page = categoryPage(config, offset, limit);
          }
        }
        ++syntheticReplies;
        return root.Promise.resolve(makeResponse(page || {}, page ? 200 : 404));
      }
      var product = /^\/api\/catalog\/v2\/products\/([^/]+)$/.exec(info.path);
      if (product && (own(config.details, product[1]) ||
          product[1].slice(0, syntheticPrefix.length) === syntheticPrefix)) {
        ++syntheticReplies;
        if (info.method !== 'GET') return root.Promise.resolve(makeResponse({}, 405));
        var detail = config.details[product[1]];
        return root.Promise.resolve(makeResponse(detail || {}, detail ? 200 : 404));
      }
    }
    var isExperience = info && info.method === 'GET' &&
      info.path === '/api/ems/v2/experiences';
    if (isExperience) {
      ++emsRequests;
      if (config.forceSyntheticEms) {
        ++syntheticReplies;
        ++syntheticEmsReplies;
        return root.Promise.resolve(makeResponse(config.fallbackExperience, 200));
      }
    }
    if (isExperience && config.fallbackEnabled) {
      var network;
      try {
        network = originalFetch.apply(this, arguments);
      } catch (_) {
        return root.Promise.resolve(makeResponse(freshFallback(config), 200));
      }
      if (!network || typeof network.then !== 'function') return network;
      return network.then(function (response) {
        if (active !== config) return response;
        if (!response || response.ok === false) {
          return makeResponse(freshFallback(config), 200);
        }
        overlayJson(response, config);
        return response;
      }, function (error) {
        if (active !== config) throw error;
        return makeResponse(freshFallback(config), 200);
      });
    }
    var result = originalFetch.apply(this, arguments);
    if (isExperience &&
        result && typeof result.then === 'function') {
      try {
        result.then(function (response) {
          if (active === config) overlayJson(response, config);
        }, function () {});
      } catch (_) {}
    }
    return result;
  }

  var api = {
    version: 1,
    install: function (projection, options) {
      if (active) return false;
      var config = compile(projection, options);
      if (typeof root.fetch !== 'function' ||
          !root.Promise || typeof root.Promise.resolve !== 'function') return false;
      originalFetch = root.fetch;
      wrappedFetch = adaptedFetch;
      try {
        root.fetch = wrappedFetch;
        if (root.fetch !== wrappedFetch) return false;
        active = config;
        return true;
      } catch (_) {
        try { if (root.fetch === wrappedFetch) root.fetch = originalFetch; } catch (_) {}
        originalFetch = null;
        wrappedFetch = null;
        return false;
      }
    },
    // Prepare the entire bounded catalog before replacing the active visual
    // data. The returned closure lets the BGS coordinator restore the exact
    // previous projection if its matching experience cannot be committed.
    replaceProjection: function (projection) {
      var previous = active;
      if (!previous || root.fetch !== wrappedFetch) return null;
      var options = {
        fallback: previous.fallbackEnabled,
        forceSyntheticEms: previous.forceSyntheticEms,
        allowNativeLayoutV2: previous.allowNativeLayoutV2
      };
      if (previous.tabName !== undefined) options.tabName = previous.tabName;
      if (previous.sectionName !== undefined)
        options.sectionName = previous.sectionName;
      var next = compile(projection, options);
      if (next.categoryId !== previous.categoryId) return null;
      active = next;
      return function () {
        if (active !== next) return false;
        active = previous;
        return true;
      };
    },
    // The Store's BGS delivery path fills an in-memory experience without
    // calling fetch. Keep the same bounded shelf transformation available to
    // the separately gated BGS module shim.
    overlayExperience: function (experience) {
      var config = active;
      if (!config) return null;
      ++overlayAttempts;
      var updated = overlayExperience(experience, config);
      if (updated) ++overlays;
      return updated;
    },
    // A detached, local-only seed for the separately gated BGS missing-cache
    // path. Do not fetch or write the native BGS store.
    localExperience: function () {
      return active && active.fallbackEnabled ?
        JSON.parse(JSON.stringify(active.fallbackExperience)) : null;
    },
    isSyntheticCategory: function (categoryId) {
      return !!active && categoryId === active.categoryId;
    },
    nativeStoreLayout: function () {
      return active && active.nativeStoreLayout ?
        JSON.parse(JSON.stringify(active.nativeStoreLayout)) : null;
    },
    nativeStoreLayoutV2: function () {
      return active && active.nativeStoreLayoutV2 ?
        JSON.parse(JSON.stringify(active.nativeStoreLayoutV2)) : null;
    },
    // A cold BGS source has no usable Store experience. Expose only a fresh
    // copy of the already validated local projection, and bind its initial
    // view to the id observed from this Store's runtime configuration.
    // Calling this does not mutate fetch, navigation, or the BGS source.
    syntheticExperience: function (options) {
      var defer = !!(options && options.deferInitialView === true &&
        options.initialViewId === undefined);
      if (!active || root.fetch !== wrappedFetch || !options ||
          (!defer && !uuid.test(options.initialViewId || ''))) return null;
      // Only the runtime-family visual candidate may reuse the assembled
      // stock shape after its cold BGS source has been validated. The stock
      // module supplies geometry; the published KFC projection supplies all
      // visible content. Unknown layouts keep the bounded synthetic path.
      var stockTemplate = root.KfcColdStockShapeTemplate;
      if (root.__kfcStoreUseCanonicalColdTemplateV1 === true &&
          root.__kfcStoreRuntimeFamilyVisualOnlyV1 === true &&
          active.nativeStoreLayout && stockTemplate &&
          typeof stockTemplate.instantiate === 'function') {
        var stockSeed = null;
        try {
          stockSeed = stockTemplate.instantiate(active.nativeStoreLayout,
            defer ? undefined : options.initialViewId);
        } catch (_) {}
        if (stockSeed) {
          // installDraftFromAdapter ran before the cold BGS role was known.
          // Select its V1 stock composition only for this confirmed source.
          root.__kfcStoreEnableV2VisualTrialV1 = false;
          return stockSeed;
        }
      }
      var seed;
      try {
        seed = JSON.parse(JSON.stringify(active.fallbackExperience));
      } catch (_) { return null; }
      if (!seed || !Array.isArray(seed.views) ||
          seed.views.length < 2 || seed.views.length > 1500 ||
          !seed.views[0] || seed.views[0].id !== mosaicViewId ||
          !seed.views[0].telemetryData ||
          seed.views[0].telemetryData.emsViewId !== mosaicViewId) return null;
      // The ordinary fallback shares one shelf view across tabs. A cold
      // full-scene builder needs each section to own a distinct view. Bind
      // its first visible section view to the Store's observed initial ID.
      var shelf = seed.views[1];
      if (!shelf || !uuid.test(shelf.id) || !shelf.telemetryData ||
          !Array.isArray(seed.navTree && seed.navTree.items)) return null;
      var oldShelfId = shelf.id;
      var firstViewId = defer ? oldShelfId : options.initialViewId;
      var layout = active.nativeStoreLayout;
      var firstSection = null;
      if (layout) {
        // A cold profile has no stock BGS navigation to inherit. The
        // published layout is already validated by compile(); construct a
        // matching source graph so the full overlay can verify its tab and
        // section relationships before committing the first view.
        if (!Array.isArray(layout.tabs) || !Array.isArray(layout.sections) ||
            !layout.tabs.length || layout.tabs.length > 12 ||
            !layout.sections.length || layout.sections.length > 100 ||
            !seed.navTree.items.length ||
            !seed.navTree.items[0].items ||
            !seed.navTree.items[0].items.length) return null;
        var tabTemplate = seed.navTree.items[0];
        var sectionTemplate = tabTemplate.items[0];
        var tabs = [], byId = Object.create(null);
        var visible = Object.create(null), seenKeys = Object.create(null);
        var t, s;
        for (t = 0; t < layout.tabs.length; ++t) {
          var configuredTab = layout.tabs[t];
          if (!configuredTab || typeof configuredTab.id !== 'string' ||
              !/^[A-Za-z0-9][A-Za-z0-9_+.-]{0,39}$/.test(configuredTab.id) ||
              own(byId, configuredTab.id)) return null;
          var tab = JSON.parse(JSON.stringify(tabTemplate));
          tab.id = fallbackUuid(10 + t);
          tab.name = configuredTab.label;
          tab.slug = configuredTab.id;
          tab.alias = 'kfc-store-' + configuredTab.id.toLowerCase();
          tab.items = [];
          tabs.push(tab);
          byId[configuredTab.id] = tab;
          visible[configuredTab.id] = configuredTab.visible;
        }
        for (s = 0; s < layout.sections.length; ++s) {
          var configuredSection = layout.sections[s];
          var key = configuredSection && configuredSection.key;
          var slash = typeof key === 'string' ? key.indexOf('/') : -1;
          if (slash < 1 || key.indexOf('/', slash + 1) !== -1 ||
              own(seenKeys, key) || !own(byId, key.slice(0, slash)) ||
              !/^[A-Za-z0-9][A-Za-z0-9_+.-]{0,39}$/.test(
                key.slice(slash + 1))) return null;
          seenKeys[key] = true;
          var section = JSON.parse(JSON.stringify(sectionTemplate));
          section.id = fallbackUuid(1000 + s);
          section.name = configuredSection.title;
          section.slug = key.slice(slash + 1);
          byId[key.slice(0, slash)].items.push(section);
          if (!firstSection && visible[key.slice(0, slash)] &&
              configuredSection.visible) firstSection = section;
        }
        if (!firstSection || tabs.some(function (tab) {
          return !tab.items.length;
        })) return null;
        seed.navTree.items = tabs;
      }
      var used = Object.create(null);
      used[firstViewId] = true;
      var boundViews = [];
      var sectionIndex = 0;
      for (var t = 0; t < seed.navTree.items.length; ++t) {
        var sections = seed.navTree.items[t] && seed.navTree.items[t].items;
        if (!Array.isArray(sections) || sections.length > 20) return null;
        for (var s = 0; s < sections.length; ++s) {
          var links = sections[s] && sections[s].links;
          if (!Array.isArray(links) || links.length !== 1 ||
              !links[0] || links[0].link !== 'EMS_VIEW:' + oldShelfId)
            return null;
          var isFirst = firstSection ?
            seed.navTree.items[t].items[s] === firstSection :
            sectionIndex === 0;
          var nextId = isFirst ? firstViewId : fallbackUuid(100 + sectionIndex);
          if (!isFirst && used[nextId])
            nextId = fallbackUuid(200 + sectionIndex);
          ++sectionIndex;
          if (!isFirst && used[nextId]) return null;
          used[nextId] = true;
          var bound = JSON.parse(JSON.stringify(shelf));
          bound.id = nextId;
          if (!bound.telemetryData) return null;
          bound.telemetryData.emsViewId = nextId;
          links[0].link = 'EMS_VIEW:' + nextId;
          boundViews.push(bound);
        }
      }
      if (sectionIndex < 1 || sectionIndex > 100 ||
          boundViews.length !== sectionIndex) return null;
      seed.views = boundViews;
      return seed;
    },
    isSyntheticProductId: function (productId) {
      return typeof productId === 'string' &&
        productId.slice(0, syntheticPrefix.length) === syntheticPrefix;
    },
    confirmDetailViewsInExperience: function (experience) {
      var config = active;
      if (!config || config.detailViewsEnabled ||
          !experience || !Array.isArray(experience.views) ||
          experience.views.length < config.total ||
          experience.views.length > 2000) return false;
      var expected = Object.create(null);
      var seen = Object.create(null);
      for (var i = 0; i < config.products.length; ++i) {
        expected[detailViewId(config.products[i].id)] = true;
      }
      var count = 0;
      for (i = 0; i < experience.views.length; ++i) {
        var view = experience.views[i];
        if (!view || typeof view.id !== 'string' ||
            !own(expected, view.id)) continue;
        if (own(seen, view.id) || view.type !== 'STORE_STANDARD_VIEW' ||
            !Array.isArray(view.children)) return false;
        seen[view.id] = true;
        ++count;
      }
      if (count !== config.total) return false;
      config.detailViewsEnabled = true;
      return true;
    },
    syntheticDetailViewId: function (productId) {
      var config = active;
      return config && config.detailViewsEnabled &&
        typeof productId === 'string' && own(config.details, productId) ?
        detailViewId(productId) : null;
    },
    syntheticProductDetail: function (productId) {
      var config = active;
      if (!config || typeof productId !== 'string' ||
          !own(config.details, productId)) return null;
      var detail = config.details[productId];
      var result = copy(detail);
      result.media = {videos: [], images: detail.media.images.map(function (image) {
        return {url: image.url, type: image.type, metadata: {}};
      })};
      result.skus = [];
      result.offers = {osls: [], skuRelevancy: []};
      if (Array.isArray(detail.targetPlatforms)) {
        result.targetPlatforms = detail.targetPlatforms.slice();
      }
      if (Array.isArray(detail.genres)) result.genres = detail.genres.slice();
      return result;
    },
    syntheticCategoryPage: function (categoryId, offset, limit) {
      var config = active;
      if (!config || categoryId !== config.categoryId ||
          !integer(offset, 0, config.total - 1) ||
          !integer(limit, 1, 1000)) return null;
      return categoryPage(config, offset, limit);
    },
    status: function () {
      return {installed: !!active, ownsFetch: !!active && root.fetch === wrappedFetch,
        detailViewsEnabled: !!active && active.detailViewsEnabled,
        detailViewCount: active && active.detailViewsEnabled ? active.total : 0,
        fetchCalls: fetchCalls, emsRequests: emsRequests,
        viewRequests: viewRequests, syntheticViewReplies: syntheticViewReplies,
        overlays: overlays, overlayAttempts: overlayAttempts,
        overlayHooks: overlayHooks, syntheticReplies: syntheticReplies,
        syntheticEmsReplies: syntheticEmsReplies, fallbacks: fallbacks};
    },
    uninstall: function () {
      active = null;
      try {
        if (root.fetch === wrappedFetch) root.fetch = originalFetch;
      } catch (_) {}
      originalFetch = null;
      wrappedFetch = null;
      if (root[slot] === api) delete root[slot];
    }
  };
  root[slot] = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
