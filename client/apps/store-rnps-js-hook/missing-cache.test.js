"use strict";
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const {storeProjection, guestStoreProjection} = require("../../../backend/src/store-projection");
const {defaultLayout} = require("../../../backend/src/native-store-layout");
const missingMessage = "EmsDeliveryDataSource.loadBgsExperience -- Failed to load experience with bgsKey: storeExperience -- @rnps-ppr/bgs-for-rnps: cannot find the value of container: experience.v1, key: storeExperience, field: en-US-US-38";

function snapshot(guest = false) {
  const games = Array.from({length: 175}, (_, i) => ({
    id: "game-" + i, title: "Local game " + i, platform: i % 2 ? "PS4" : "PS5",
    coverUrl: "http://127.0.0.1:4178/api/art/" + i + ".png",
    packages: [{id: i.toString(16).padStart(24, "0"), kind: i < 150 ? "base" : "dlc"}]
  }));
  const value = (guest ? guestStoreProjection : storeProjection)(games, "http://127.0.0.1:4178").storeSafe;
  value.nativeStoreLayout = defaultLayout();
  return value;
}

function harness({data = snapshot(), behavior, options, fullSource} = {}) {
  const context = vm.createContext({Promise, setTimeout() { return 1; }, clearTimeout() {},
    fetch() { throw new Error("unexpected network"); }, __behavior: behavior || (() => Promise.reject(new Error(missingMessage)))});
  for (const file of ["adapter.js", "bgs-adapter.js"])
    vm.runInContext(fs.readFileSync(path.join(__dirname, file), "utf8"), context);
  vm.runInContext(fullSource || fs.readFileSync(path.join(__dirname, "../kfc-store-ems/full-overlay.js"), "utf8"), context);
  const adapter = context.__kfcStoreFetchAdapterV1;
  assert.equal(adapter.install(data, options), true);
  assert.equal(context.KfcFullOverlay.installDraftFromAdapter(data.categoryResponse.categoryId), true);
  // Exercise the actual exact-shape capture and prototype wrapper, with an
  // isolated synthetic module loader. No adapter gates are replaced in tests.
  vm.runInContext(`
    function Source() {}
    Source.prototype.loadBgsExperience = function(key) { return __behavior(key, this); };
    function req(id) {
      if (req.c[id]) return req.c[id].exports;
      var m = req.c[id] = {i: id, exports: {}};
      req.m[id].call(m.exports, m, m.exports, req);
      return m.exports;
    }
    req.s = 606; req.m = new Array(1774); req.c = {};
    req.m[1107] = function(m) { m.exports = {default: Source}; };
    req.m[1105] = function() {};
    req.m[606] = function(m,e,r) { r(1107); };
    if (!__kfcStoreBgsAdapterV1.armVisualOnly()) throw new Error('arm failed');
    req(606);
    __kfcStoreBgsAdapterV1.finishBundle();
    var instance = new Source();
  `, context);
  assert.equal(context.__kfcStoreBgsAdapterV1.status().state, 3);
  return {context, adapter, full: context.KfcFullOverlay, bgs: context.__kfcStoreBgsAdapterV1,
    instance: context.instance};
}

test("missing BGS cache commits local grids and all 175 detail views", async () => {
  const {instance, adapter, full, bgs} = harness();
  const result = await instance.loadBgsExperience("storeExperience");
  assert.equal(result, instance._cache);
  assert.equal(full.status().active, true);
  assert.equal(adapter.status().detailViewCount, 175);
  assert.equal(bgs.status().missingCacheApplied, 1);
  assert.ok(result.navTree.items.length > 0);
  const ids = new Set(result.views.map(v => v.id));
  assert.equal(ids.size, result.views.length);
  for (const tab of result.navTree.items) for (const section of tab.items) {
    const view = result.views.find(v => v.id === section.links[0].link.slice(9));
    assert.equal(view.type, "STORE_REGULAR_GRID_VIEW");
    const grid = view.children.find(c => c.componentType === "GRID");
    assert.ok(grid);
    assert.equal(view.attributes.height, 824);
    assert.equal(full.syntheticView(result.id, view.id), view);
    assert.equal(full.syntheticView("00000000-0000-0000-0000-000000000000", view.id), null);
    assert.ok(full.categoryPage(grid.attributes.categoryId, 0, 1000).products.length > 0);
  }
  const browse = result.navTree.items.find(t => t.slug === "BROWSE").items.find(s => s.slug === "BROWSE");
  const view = result.views.find(v => v.id === browse.links[0].link.slice(9));
  const category = full.categoryPage(view.children[0].attributes.categoryId, 0, 1000);
  assert.equal(category.totalNumProducts, 175);
});

test("unrelated errors and other experiences preserve the original rejection", async () => {
  for (const message of ["permission denied", "network unavailable", "invalid JSON",
    missingMessage.replace("experience.v1", "other.v1"), missingMessage + " extra"]) {
    const error = new Error(message);
    const {instance, full, bgs} = harness({behavior: () => Promise.reject(error)});
    await assert.rejects(instance.loadBgsExperience("storeExperience"), e => e === error);
    assert.equal(Object.hasOwn(instance, "_cache"), false);
    assert.equal(full.status().active, false);
    assert.equal(bgs.status().missingCacheApplied, 0);
  }
  const error = new Error(missingMessage);
  const {instance} = harness({behavior: () => Promise.reject(error)});
  await assert.rejects(instance.loadBgsExperience("otherExperience"), e => e === error);
  assert.equal(Object.hasOwn(instance, "_cache"), false);
});

test("existing cache and explicitly disabled fallback are preserved", async () => {
  for (const options of [undefined, {fallback: false}]) {
    const error = new Error(missingMessage);
    const {instance} = harness({options, behavior: () => Promise.reject(error)});
    const prior = {id: "existing-cache"};
    if (!options) instance._cache = prior;
    await assert.rejects(instance.loadBgsExperience("storeExperience"), e => e === error);
    assert.equal(instance._cache, options ? undefined : prior);
  }
});

test("null and empty cache placeholders can be replaced", async () => {
  for (const initial of ["null", "{}", "Object.create(null)"]) {
    const {context, instance, full} = harness();
    vm.runInContext("instance._cache = " + initial, context);
    await instance.loadBgsExperience("storeExperience");
    assert.equal(full.status().active, true);
  }
});

test("13.60 id-and-empty-views placeholder activates the local layout", async () => {
  const h = harness();
  vm.runInContext("instance._cache = {id: 'storeExperience', views: []}", h.context);
  await h.instance.loadBgsExperience('storeExperience');
  assert.equal(h.bgs.status().cachePlaceholder, true);
  assert.equal(h.bgs.status().missingCacheApplied, 1);
  assert.equal(h.full.status().active, true);
  assert.equal(h.adapter.status().detailViewCount, 175);
  assert.ok(h.instance._cache.navTree.items.length > 0);
});

test("local browse pagination returns all 175 products in seven nonoverlapping pages", async () => {
  const h = harness();
  const result = await h.instance.loadBgsExperience('storeExperience');
  const browse = result.navTree.items.find(t => t.slug === 'BROWSE').items.find(s => s.slug === 'BROWSE');
  const view = result.views.find(v => v.id === browse.links[0].link.slice(9));
  const categoryId = view.children[0].attributes.categoryId;
  const ids = [];
  for (let offset = 0; offset < 175; offset += 25) {
    const page = h.full.categoryPage(categoryId, offset, 25);
    assert.equal(page.offset, offset);
    assert.equal(page.limit, 25);
    assert.equal(page.numProducts, 25);
    assert.equal(page.totalNumProducts, 175);
    assert.equal(page.maxResults, undefined);
    assert.ok(page.products.every(p => p.media.images.length > 0));
    ids.push(...page.products.map(p => p.id));
  }
  assert.equal(new Set(ids).size, 175);
  const end = h.full.categoryPage(categoryId, 175, 25);
  assert.equal(end.numProducts, 0);
  assert.equal(end.products.length, 0);
  assert.equal(end.totalNumProducts, 175);
});

test("placeholder fallback preserves populated, extended, inherited, and accessor caches", async () => {
  for (const expression of [
    "({id: 'native', views: [{id: 'existing'}]})",
    "({id: 'native', views: [], navTree: {}})",
    "({id: 1, views: []})",
    "Object.assign(Object.create({navTree: {}}), {id: 'native', views: []})",
    "({get id() { throw new Error('getter invoked'); }, views: []})",
    "({id: 'native', get views() { throw new Error('getter invoked'); }})",
    "Object.defineProperty({id: 'native', views: []}, 'hidden', {value: true})",
    "Object.assign({id: 'native', views: []}, {[Symbol('extra')]: true})"
  ]) {
    const error = new Error(missingMessage);
    const h = harness({behavior: () => Promise.reject(error)});
    vm.runInContext('instance._cache = ' + expression, h.context);
    const before = h.instance._cache;
    await assert.rejects(h.instance.loadBgsExperience('storeExperience'), e => e === error);
    assert.equal(h.instance._cache, before);
    assert.equal(h.bgs.status().missingCacheApplied, 0);
    assert.equal(h.full.status().active, false);
  }
});

test("failed local layout confirmation restores the original 13.60 placeholder", async () => {
  const error = new Error(missingMessage);
  const h = harness({behavior: () => Promise.reject(error)});
  vm.runInContext("instance._cache = {id: 'storeExperience', views: []}", h.context);
  const before = h.instance._cache;
  h.full.confirmNavigationInExperience = () => false;
  await assert.rejects(h.instance.loadBgsExperience('storeExperience'), e => e === error);
  assert.equal(h.instance._cache, before);
  assert.equal(h.full.status().active, false);
  assert.equal(h.adapter.status().detailViewsEnabled, false);
});

test("fallback diagnostics identify rejected properties and missing APIs without exposing values", async () => {
  const cases = [
    [h => Object.defineProperty(h.instance, '_cache', {get() { throw new Error('getter must not run'); }}), 'accessor property', 'cacheGetter'],
    [h => Object.defineProperty(h.instance, '_cache', {value: null}), 'readonly property', 'cacheOwn'],
    [h => { h.instance._cache = {secret: 'PRIVATE-CACHE-VALUE'}; }, 'nonvacant value', 'cacheObject'],
    [h => Object.defineProperty(Object.getPrototypeOf(h.instance), '_cache', {value: null}), 'inherited property', 'cacheInherited'],
    [h => Object.preventExtensions(h.instance), 'nonextensible source', 'cacheNullish'],
    [h => { h.full.prepareLocalExperience = undefined; }, 'prepare API unavailable', 'fallbackFetch']
  ];
  for (const [setup, reason, flag] of cases) {
    const error = new Error(missingMessage);
    const h = harness({behavior: () => Promise.reject(error)});
    const logs = [];
    h.context.console = {log(value) { logs.push(value); }};
    vm.runInContext(fs.readFileSync(path.join(__dirname, 'diagnostics.js'), 'utf8'), h.context);
    setup(h);
    await assert.rejects(h.instance.loadBgsExperience('storeExperience'), e => e === error);
    const events = logs.map(value => JSON.parse(value.slice('kfcdiag1|'.length)));
    const failed = events.find(value => value.stage === 'bgs-local-cache-failed');
    assert.equal(failed.error.message, 'local-cache: ' + reason);
    assert.equal(failed.bgs[flag], true);
    assert.equal(failed.bgs.missingCacheAttempts, 0);
    assert.ok(events.some(value => value.stage === 'bgs-local-cache-check'));
    assert.ok(logs.every(value => value.length < 3010));
    assert.ok(!logs.join('').includes('PRIVATE-CACHE-VALUE'));
    assert.equal(h.full.status().active, false);
  }
});

test("failed confirmation rolls back cache and overlay, preserving the error", async () => {
  const error = new Error(missingMessage);
  const {instance, full, adapter} = harness({behavior: () => Promise.reject(error)});
  const before = JSON.stringify(full.status());
  const confirm = full.confirmNavigationInExperience;
  full.confirmNavigationInExperience = () => false;
  await assert.rejects(instance.loadBgsExperience("storeExperience"), e => e === error);
  assert.equal(Object.hasOwn(instance, "_cache"), false);
  assert.equal(JSON.stringify(full.status()), before);
  assert.equal(adapter.status().detailViewsEnabled, false);
  full.confirmNavigationInExperience = confirm;
  await instance.loadBgsExperience("storeExperience");
  assert.equal(full.status().active, true);
});

test("cache shape diagnostics report names and sizes without values or getter calls", async () => {
  const error = new Error(missingMessage);
  const h = harness({behavior: () => Promise.reject(error)});
  const logs = [];
  h.context.console = {log(value) { logs.push(value); }};
  vm.runInContext(fs.readFileSync(path.join(__dirname, 'diagnostics.js'), 'utf8'), h.context);
  let getterCalls = 0;
  const cache = {views: [], navTree: {privateValue: 'DO-NOT-LOG'}};
  Object.defineProperty(cache, 'lazy', {get() { getterCalls++; throw new Error('getter invoked'); }});
  Object.defineProperty(cache, 'unsafe property name', {value: 'DO-NOT-LOG'});
  h.instance._cache = cache;
  await assert.rejects(h.instance.loadBgsExperience('storeExperience'), e => e === error);
  const events = logs.map(value => JSON.parse(value.slice('kfcdiag1|'.length)));
  const shapes = events.filter(value => value.stage.startsWith('bgs-local-cache-property-'));
  assert.deepEqual(shapes.map(value => value.error.message), [
    'views:array,length=0,writable=true', 'navTree:object,keys=1,writable=true',
    'lazy:accessor,writable=false', '<nonidentifier>:string,writable=false'
  ]);
  assert.equal(getterCalls, 0);
  assert.equal(h.instance._cache, cache);
  assert.ok(!logs.join('').includes('DO-NOT-LOG'));
  assert.ok(!logs.join('').includes('privateValue'));
  assert.ok(logs.every(value => value.length < 3010));
});

test("successful native loads keep their return value and use the normal overlay", async () => {
  const sentinel = {native: true};
  const {instance, full, bgs} = harness({behavior: (_, self) => {
    const prepared = full.prepareLocalExperience();
    self._cache = prepared.template;
    return Promise.resolve(sentinel);
  }});
  assert.equal(await instance.loadBgsExperience("storeExperience"), sentinel);
  assert.equal(full.status().active, true);
  assert.equal(bgs.status().missingCacheAttempts, 0);
});

test("ES5 runtime fallback works with guest catalog and preserves its permissions", async () => {
  const {compileRuntime} = require("../kfc-store-ems/build-runtime");
  const data = snapshot(true);
  const original = JSON.stringify(data);
  const {instance, full} = harness({data, fullSource: await compileRuntime()});
  await instance.loadBgsExperience("storeExperience");
  assert.equal(full.status().active, true);
  assert.equal(JSON.stringify(data), original);
});

test("local grids remain available after a catalog refresh", async () => {
  const {instance, full, bgs} = harness();
  await instance.loadBgsExperience("storeExperience");
  const before = instance._cache;
  const next = snapshot();
  next.categoryPages[0].products[0].name = "Refreshed title";
  assert.equal(bgs.replaceLiveProjection(next), true);
  assert.notEqual(instance._cache, before);
  assert.equal(full.status().active, true);
  const gridView = instance._cache.views.find(v => v.type === "STORE_REGULAR_GRID_VIEW");
  assert.equal(full.syntheticView(instance._cache.id, gridView.id), gridView);
});

test("published local catalog can populate without its BGS cache", {
  skip: !process.env.KFC_LAYOUT_REPLAY_FILE
}, async () => {
  const saved = JSON.parse(fs.readFileSync(process.env.KFC_LAYOUT_REPLAY_FILE, "utf8"));
  const data = saved.storeSafe || saved;
  const {instance, full} = harness({data});
  await instance.loadBgsExperience("storeExperience");
  assert.equal(full.status().active, true);
  assert.equal(full.status().detailViews, data.categoryResponse.totalNumProducts);
});

test("every default section matches preview selection, with distinct discovery and complete libraries", async () => {
  const {previewLayout, productsForEditor, PREVIEW_SHELVES} = require("../../../backend/src/native-store-layout");
  for (const customize of [false, true]) {
    const data = snapshot();
    if (customize) {
      const section = data.nativeStoreLayout.sections.find(s => s.key === 'LATEST/LATESTNAVWHATSHOT');
      const products = productsForEditor(data);
      section.pool = 'ps4'; section.limit = 7;
      section.pinnedProductIds = [products.find(p => p.platforms.includes('PS4')).id];
      section.excludedProductIds = [products.filter(p => p.platforms.includes('PS4'))[1].id];
    }
    const preview = previewLayout(data.nativeStoreLayout, productsForEditor(data));
    const {instance, full} = harness({data});
    const result = await instance.loadBgsExperience('storeExperience');
    const byKey = new Map();
    for (const tab of preview) for (const section of tab.sections) {
      assert.ok(PREVIEW_SHELVES[section.key], section.key);
      if (!section.items.length) continue;
      const [tabId, slug] = section.key.split('/');
      const nav = result.navTree.items.find(t => t.slug === tabId).items.find(s => s.slug === slug);
      assert.ok(nav, section.key);
      const view = result.views.find(v => v.id === nav.links[0].link.slice(9));
      const grid = view.children.find(c => c.componentType === 'GRID');
      const actual = full.categoryPage(grid.attributes.categoryId, 0, 1000).products.map(p => p.id);
      assert.deepEqual(Array.from(actual), section.items.map(p => p.id), section.key);
      byKey.set(section.key, actual);
    }
    assert.equal(byKey.get('BROWSE/BROWSE').length, 175);
    assert.equal(byKey.get('LATEST/LATESTNAVLINKS').length, 175);
    assert.equal(byKey.get('LATEST/LATESTNAVNEW').length, 150);
    assert.equal(byKey.get('LATEST/LATESTNAVEXPAND').length, 25);
    assert.notDeepEqual(byKey.get('LATEST/LATESTNAVMUSTSEE'), byKey.get('LATEST/LATESTNAVFEATURED'));
    if (customize) assert.equal(byKey.get('LATEST/LATESTNAVWHATSHOT').length, 7);
  }
});

test("game detail confirms PS5 acceptance while preserving upstream progress views", async () => {
  const {context,instance,full} = harness();
  const experience=await instance.loadBgsExperience('storeExperience');
  const product=snapshot().categoryResponse.products[0].id;
  context.__kfcStoreAccountStateV1={state:'signed_in'};
  context.__kfcStoreInstallPressObserverV1={status:()=>({state:'ready',reinstallableProductIds:[]})};
  for (const state of ['accepted','transferring','finalizing','completed']) {
    context.__kfcStoreInstallStateV1={state,productId:product,progress:75,bytes:75,total:100};
    const view=full.syntheticView(experience.id,full.detailViewId(product));
    const cta=view.children.find(c=>c.name==='KFC install-cta');
    assert.equal(cta.attributes.text,'Added to Downloads');
    assert.equal(cta.attributes.isButton,false);
    assert.equal(cta.attributes.link,undefined);
    const progress=view.children.find(c=>c.name==='KFC install-progress');
    assert.equal(!!progress,state==='transferring');
    if(progress) assert.match(progress.attributes.text,/75%/);
    const fallback=full.syntheticView(experience.id,full.confirmationViewId(product));
    assert.ok(fallback.children.some(c=>c.name==='KFC confirmation-status'));
    const back=fallback.children.find(c=>c.name==='KFC confirmation-back');
    assert.equal(back.attributes.link,'EMS_VIEW:'+full.detailViewId(product));
  }
  for (const state of ['submitting','checking','failed']) {
    context.__kfcStoreInstallStateV1={state,productId:product};
    const view=full.syntheticView(experience.id,full.detailViewId(product));
    assert.notEqual(view.children.find(c=>c.name==='KFC install-cta').attributes.text,'Added to Downloads');
  }
});

test("confirmed storage rejection explains recovery and enables Retry only with the native gate", async () => {
  const {context,instance,full}=harness();
  const experience=await instance.loadBgsExperience('storeExperience');
  const product=snapshot().categoryResponse.products[0].id;
  context.__kfcStoreAccountStateV1={state:'signed_in'};
  context.__kfcStoreInstallPressObserverV1={status:()=>({state:'ready',reinstallableProductIds:[]})};
  const status={state:'failed',productId:product,queueOpen:true,nativeResult:-2135813884};
  const viewFor = value => {
    context.__kfcStoreInstallStateV1=value;
    return full.syntheticView(experience.id,full.detailViewId(product));
  };
  const view=viewFor(status);
  const cta=view.children.find(c=>c.name==='KFC install-cta');
  assert.equal(cta.attributes.text,'Retry install');
  assert.equal(cta.attributes.isButton,true);
  assert.match(JSON.stringify(view),/Not enough space on the installation drive/);
  assert.match(JSON.stringify(view),/PS5 Settings > Storage/);
  assert.match(JSON.stringify(full.syntheticView(experience.id,full.confirmationViewId(product))),
    /Not enough space on the installation drive/);
  assert.match(JSON.stringify(viewFor({...status,nativeResult:-1})),/0xFFFFFFFF/);
  const uncertain=viewFor({...status,state:'uncertain',queueOpen:false});
  assert.equal(uncertain.children.find(c=>c.name==='KFC install-cta').attributes.isButton,false);
  assert.doesNotMatch(JSON.stringify(uncertain),/Not enough space/);
  const other=viewFor({...status,productId:snapshot().categoryResponse.products[1].id});
  assert.doesNotMatch(JSON.stringify(other),/Not enough space/);
});
