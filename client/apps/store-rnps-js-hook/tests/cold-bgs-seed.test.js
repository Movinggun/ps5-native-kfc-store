'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

const script = fs.readFileSync(path.join(__dirname, '..', 'cold-bgs-seed.js'),
  'utf8');
const FIRST = 'aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa';
const SHELF = 'bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb';
const EXPERIENCE = 'cccccccc-cccc-4ccc-8ccc-cccccccccccc';

function experience(initialId = FIRST) {
  return {id: EXPERIENCE,
    navTree: {items: [{items: [{links: [{link: 'EMS_VIEW:' + SHELF}]}]}]},
    views: [{id: initialId, children: []},
      {id: SHELF, children: [{componentType: 'STRAND'}]}]};
}

function BgsSource() { this._cache = {id: '', views: []}; }
BgsSource.prototype.getExperienceId = function () {
  if (!this._cache.id) throw new Error('cache empty');
  return this._cache.id;
};
BgsSource.prototype.getView = function (id) {
  return this._cache.views.find(view => view.id === id) || null;
};
BgsSource.prototype.getNavTree = function () {
  if (!this._cache.id) throw new Error('cache empty');
  return this._cache.navTree;
};

function harness(options = {}) {
  const calls = {get: 0, overlay: 0, navigation: 0,
    views: 0, details: 0, uninstall: 0};
  const adapter = {
    status: () => ({installed: true, ownsFetch: true}),
    syntheticExperience(seedOptions) {
      ++calls.get;
      return options.seed ? options.seed(seedOptions) :
        experience(seedOptions.initialViewId || FIRST);
    },
    confirmDetailViewsInExperience(value) {
      ++calls.details;
      return options.details === false ? false : !!value;
    }
  };
  const full = {
    status: () => ({installed: true}),
    overlayExperience(value) {
      ++calls.overlay;
      return options.overlay ? options.overlay(value) : value;
    },
    confirmNavigationInExperience(value) {
      ++calls.navigation;
      return options.navigation === false ? false : !!value;
    },
    confirmViewsInExperience(value) {
      ++calls.views;
      return options.views === false ? false : !!value;
    },
    uninstall() { ++calls.uninstall; }
  };
  const context = vm.createContext({Promise: options.Promise || Promise,
    __kfcStoreFetchAdapterV1: adapter, KfcFullOverlay: full});
  vm.runInContext(script, context);
  return {provider: context.KfcColdBgsSeed, calls, context};
}

test('seeds a cold BGS source before native load and resolves undefined', async () => {
  const {provider, calls} = harness();
  const source = new BgsSource();
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  const result = provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  assert(result && typeof result.then === 'function');
  assert.equal(await result, undefined);
  assert.equal(source.getExperienceId(), EXPERIENCE);
  assert.equal(source.getView(FIRST).id, FIRST);
  assert.equal(source.getView(SHELF).id, SHELF);
  assert.equal(await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), undefined);
  assert.deepEqual(calls, {get: 1, overlay: 1, navigation: 1,
    views: 1, details: 1, uninstall: 0});
  assert.equal(provider.status().seeds, 1);
  assert.equal(provider.status().stage, 5);
  assert.equal(provider.status().reason, 0);
});

test('public view refresh preserves the committed cache shape and rejects races', async () => {
  const {provider, context} = harness();
  const source = new BgsSource();
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  context.KfcFullOverlay.status = () => ({installed: true, active: true});
  const prior = source._cache;
  context.KfcFullOverlay.refreshAccountViewsInExperience = value => ({
    ...value, views: value.views.map((view, i) => i === 1 ?
      {...view, children: [{componentType: 'SIMPLE-TEXT', text: 'Queued'}]} :
      view)
  });
  assert.equal(provider.refreshPublicViews(), true);
  assert.notStrictEqual(source._cache, prior);
  assert.strictEqual(source._cache.navTree, prior.navTree);
  assert.equal(source.getView(SHELF).children[0].text, 'Queued');
  const refreshed = source._cache;
  context.KfcFullOverlay.refreshInstallViewsInExperience = value => ({
    ...value, navTree: {items: []}, views: value.views
  });
  assert.equal(provider.refreshPublicViews(
    'KF0000-KFCB00000_00-0123456789ABCDEF'), false);
  assert.strictEqual(source._cache, refreshed);
  context.KfcFullOverlay.refreshInstallViewsInExperience = value => ({
    ...value, views: value.views.map((view, i) => i === 1 ?
      {...view, children: [{componentType: 'SIMPLE-TEXT', text: 'Installing'}]} :
      view)
  });
  assert.equal(provider.refreshPublicViews(
    'KF0000-KFCB00000_00-0123456789ABCDEF'), true);
  assert.equal(source.getView(SHELF).children[0].text, 'Installing');
  const installed = source._cache;
  context.KfcFullOverlay.refreshQueueViewInExperience = value => ({
    ...value, views: value.views.map((view, i) => i === 1 ?
      {...view, children: [{componentType: 'SIMPLE-TEXT', text: 'Queued #1'}]} :
      view)
  });
  assert.equal(provider.refreshQueueViews(), true);
  assert.notStrictEqual(source._cache, installed);
  assert.strictEqual(source._cache.navTree, installed.navTree);
  assert.equal(source.getView(SHELF).children[0].text, 'Queued #1');
  const foreign = {...source._cache};
  source._cache = foreign;
  assert.equal(provider.refreshPublicViews(), false);
  assert.strictEqual(source._cache, foreign);
  provider.stop();
  assert.strictEqual(source._cache, foreign);
});

test('Cart display signature tracks only the committed rendered Cart view', async () => {
  const CART = '4b464355-544c-8000-8003-4b464355544c';
  const {provider, context} = harness({seed(options) {
    const value = experience(options.initialViewId || FIRST);
    value.views.push({id: CART, children: [{attributes: {text: 'Queued #1'}}]});
    return value;
  }});
  const source = new BgsSource();
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  context.KfcFullOverlay.status = () => ({installed: true, active: true});
  context.KfcFullOverlay.utilityViewIds = () => ({cart: CART});
  const before = provider.cartViewSignature();
  assert.match(before, /Queued #1/);
  context.KfcFullOverlay.refreshQueueViewInExperience = value => ({
    ...value, views: value.views.map(view => view.id === CART ?
      {...view, children: [{attributes: {text: 'Downloading - 75%'}}]} :
      view)
  });
  assert.equal(provider.refreshQueueViews(), true);
  assert.match(provider.cartViewSignature(), /Downloading - 75%/);
  assert.notEqual(provider.cartViewSignature(), before);
  source._cache = {id: EXPERIENCE, navTree: source._cache.navTree,
    views: source._cache.views};
  assert.equal(provider.cartViewSignature(), '',
    'a foreign cache cannot authorize a mounted Cart repaint');
  provider.stop();
});

test('typed Search adds only bounded exact result views to the committed cache', async () => {
  const {provider, context} = harness();
  const source = new BgsSource();
  const original = source._cache;
  const first = '4b464353-5253-8000-8006-000000000001';
  assert.equal(provider.registerSearchResult(first), false);
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  context.KfcFullOverlay.status = () => ({installed: true, active: true});
  context.KfcFullOverlay.syntheticView = (experienceId, id) =>
    experienceId === EXPERIENCE ? {id, entityType: 'VIEW',
      type: 'STORE_REGULAR_GRID_VIEW', children: [{componentType: 'GRID'}]} : null;
  const base = source._cache;
  assert.equal(provider.registerSearchResult('sony-view'), false);
  assert.strictEqual(source._cache, base);
  assert.equal(provider.registerSearchResult(first), true);
  assert.notStrictEqual(source._cache, base);
  assert.strictEqual(source._cache.navTree, base.navTree);
  assert.equal(source.getView(first).id, first);
  assert.equal(source._cache.views.length, base.views.length + 1);
  assert.equal(provider.registerSearchResult(first), true);
  assert.equal(source._cache.views.length, base.views.length + 1);
  for (let i = 2; i <= 8; ++i) {
    const id = '4b464353-5253-8000-8006-' +
      i.toString(16).padStart(12, '0');
    assert.equal(provider.registerSearchResult(id), true);
  }
  assert.equal(provider.registerSearchResult(
    '4b464353-5253-8000-8006-000000000009'), false);
  context.KfcFullOverlay.refreshAccountViewsInExperience = value => ({
    ...value, views: value.views.slice()
  });
  assert.equal(provider.refreshPublicViews(), true);
  assert.equal(source.getView(first).id, first);
  provider.stop();
  assert.strictEqual(source._cache, original);
});

test('a second validated Store source resolves committed and repeated Search results', async () => {
  const {provider, context, calls} = harness();
  const first = new BgsSource(), second = new BgsSource();
  const firstPrior = first._cache, secondPrior = second._cache;
  const searchA = '4b464353-5253-8000-8006-000000000001';
  const searchB = '4b464353-5253-8000-8006-000000000002';
  assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
    allowDeferredFirstViewTrial: true}), true);
  await provider.tryLoad(first, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  assert.equal(provider.observeFirstView(first, FIRST,
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: true}), true);
  assert.equal(provider.status().stage, 6);
  context.KfcFullOverlay.status = () => ({installed: true, active: true});
  context.KfcFullOverlay.syntheticView = (experienceId, id) =>
    experienceId === EXPERIENCE ? {id, entityType: 'VIEW',
      type: 'STORE_REGULAR_GRID_VIEW', children: [{componentType: 'GRID'}]} : null;
  assert.equal(provider.registerSearchResult(searchA), true);
  assert.equal(await provider.tryLoad(second, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), undefined);
  assert.strictEqual(second._cache, first._cache);
  assert.equal(second.getView(searchA).id, searchA);
  assert.equal(provider.status().secondarySources, 1);
  assert.equal(provider.registerSearchResult(searchB), true);
  assert.strictEqual(second._cache, first._cache);
  assert.equal(second.getView(searchB).id, searchB);
  context.KfcFullOverlay.refreshAccountViewsInExperience = value => ({
    ...value, views: value.views.slice()
  });
  assert.equal(provider.refreshPublicViews(), true);
  assert.strictEqual(second._cache, first._cache);
  assert.equal(calls.uninstall, 0);
  provider.stop();
  assert.strictEqual(first._cache, firstPrior);
  assert.strictEqual(second._cache, secondPrior);
  assert.equal(calls.uninstall, 1);
});

test('foreign or provisional second Store sources cannot change the first graph', async () => {
  const {provider, context, calls} = harness();
  const first = new BgsSource(), second = new BgsSource();
  assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
    allowDeferredFirstViewTrial: true}), true);
  await provider.tryLoad(first, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  const provisional = first._cache;
  assert.equal(provider.protectsSeedFrom(second), true);
  assert.equal(provider.tryLoad(second, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.status().reason, 16);
  assert.strictEqual(first._cache, provisional);
  assert.equal(provider.status().secondarySources, 0);
  assert.equal(provider.observeFirstView(first, FIRST,
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: true}), true);
  context.KfcFullOverlay.status = () => ({installed: true, active: true});
  const committed = first._cache;
  const foreign = {id: EXPERIENCE, views: []};
  second._cache = foreign;
  assert.equal(provider.tryLoad(second, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.status().reason, 19);
  assert.strictEqual(second._cache, foreign);
  assert.strictEqual(first._cache, committed);
  assert.equal(provider.protectsSeedFrom(second), true);
  assert.equal(provider.status().secondarySources, 0);
  assert.equal(calls.uninstall, 0);
  const readonly = new BgsSource();
  Object.defineProperty(readonly, '_cache', {value: readonly._cache,
    writable: false});
  assert.equal(provider.tryLoad(readonly, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.status().reason, 19);
  assert.strictEqual(first._cache, committed);
  first._cache = foreign;
  assert.equal(provider.protectsSeedFrom(first), true,
    'a drifted primary cannot authorize another overlay transaction');
  assert.equal(provider.tryLoad(second, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.status().reason, 16);
  first._cache = committed;
});

test('declines unarmed, wrong-key, wrong-prototype and warm-cache requests', () => {
  const {provider, calls} = harness();
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.status().reason, 1);
  assert.equal(provider.arm({activeBundle: false, initialViewId: FIRST}), false);
  assert.equal(provider.arm({activeBundle: true, initialViewId: 'bad'}), false);
  assert.equal(provider.arm({activeBundle: true,
    deferInitialView: true}), false);
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  assert.equal(provider.tryLoad(source, 'otherExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: {}}), null);
  assert.equal(provider.status().reason, 2);
  assert.strictEqual(source._cache, prior);
  source._cache = experience();
  assert.equal(provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(provider.status().reason, 5);
  assert.equal(calls.get, 0);
  assert.equal(calls.overlay, 0);
});

test('requires the runtime first view and every nav-linked view locally', () => {
  for (const seed of [
    () => experience(SHELF),
    () => {
      const value = experience();
      value.navTree.items[0].items[0].links[0].link =
        'EMS_VIEW:dddddddd-dddd-4ddd-8ddd-dddddddddddd';
      return value;
    }
  ]) {
    const {provider, calls} = harness({seed});
    const source = new BgsSource();
    const prior = source._cache;
    assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
    assert.equal(provider.tryLoad(source, 'storeExperience',
      {expectedPrototype: BgsSource.prototype}), null);
    assert.equal(provider.status().reason, 7);
    assert.strictEqual(source._cache, prior);
    assert.equal(calls.overlay, 0);
  }
});

test('readonly cold cache and invalid full overlay leave native cache unchanged', () => {
  const readonly = new BgsSource();
  const prior = readonly._cache;
  Object.defineProperty(readonly, '_cache', {value: prior, writable: false});
  const one = harness();
  assert.equal(one.provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  assert.equal(one.provider.tryLoad(readonly, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(one.provider.status().reason, 5);
  assert.equal(one.calls.overlay, 0);
  const two = harness({overlay(value) {
    value.views.pop();
    return value;
  }});
  const source = new BgsSource();
  const initial = source._cache;
  assert.equal(two.provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  assert.equal(two.provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.equal(two.provider.status().reason, 10);
  assert.strictEqual(source._cache, initial);
  assert.equal(two.calls.uninstall, 1);
});

test('failed view confirmation rolls back the assigned cache', () => {
  const {provider, calls} = harness({views: false});
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  assert.equal(provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), null);
  assert.strictEqual(source._cache, prior);
  assert.equal(calls.uninstall, 1);
  assert.equal(calls.details, 0);
});

test('a rejecting Promise rolls back the committed cache', async () => {
  const rejecting = {resolve() {
    return {then(_resolve, reject) {
      try { reject(new Error('rejected')); }
      catch (error) { return Promise.reject(error); }
      return Promise.resolve();
    }};
  }};
  const {provider, calls} = harness({Promise: rejecting});
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  await assert.rejects(provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), /rejected/);
  assert.strictEqual(source._cache, prior);
  assert.equal(calls.uninstall, 1);
});

test('deferred first getView binds a validated runtime id before native lookup', async () => {
  const observed = 'dddddddd-dddd-4ddd-8ddd-dddddddddddd';
  const {provider, calls} = harness();
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
    allowDeferredFirstViewTrial: true}), true);
  assert.equal(await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype}), undefined);
  assert.notStrictEqual(source._cache, prior);
  assert.equal(source.getExperienceId(), EXPERIENCE);
  assert.equal(calls.overlay, 0, 'full overlay waits for the first view id');
  assert.equal(provider.status().pendingFirstView, true);
  assert.equal(provider.status().stage, 3);
  assert.equal(provider.observeFirstView(source, observed,
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: true}), true);
  assert.equal(source.getView(observed).id, observed);
  assert.equal(source.getView(FIRST), null);
  assert.equal(provider.status().pendingFirstView, false);
  assert.equal(provider.status().stage, 6);
  assert.deepEqual(calls, {get: 2, overlay: 1, navigation: 1,
    views: 1, details: 1, uninstall: 0});
  assert.equal(provider.observeFirstView(source,
    'eeeeeeee-eeee-4eee-8eee-eeeeeeeeeeee',
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: true}), false,
  'later view requests must not be aliased');
});

test('deferred seed restores the exact cold cache when navigation arrives first', async () => {
  const {provider, calls} = harness();
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
    allowDeferredFirstViewTrial: true}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  assert.equal(provider.noteNavRead(source), true);
  assert.strictEqual(source._cache, prior);
  assert.equal(provider.status().stage, 8);
  assert.equal(provider.status().reason, 13);
  provider.stop();
  assert.equal(provider.status().reason, 13,
    'one-run telemetry keeps the decline after rollback');
  assert.deepEqual(prior, {id: '', views: []});
  assert.equal(calls.overlay, 0);
  assert.equal(provider.observeFirstView(source, FIRST,
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: true}), false);
});

test('stopping before the first view restores the exact cold cache', async () => {
  const {provider} = harness();
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
    allowDeferredFirstViewTrial: true}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  provider.stop();
  assert.strictEqual(source._cache, prior);
  assert.deepEqual(prior, {id: '', views: []});
  assert.equal(provider.status().pendingFirstView, false);
});

test('stopping after an explicit commit restores cache and overlay', async () => {
  const {provider, calls} = harness();
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, initialViewId: FIRST}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  assert.notStrictEqual(source._cache, prior);
  provider.stop();
  assert.strictEqual(source._cache, prior);
  assert.equal(calls.uninstall, 1);
  assert.equal(provider.status().stage, 0);
});

test('stopping after a deferred first-view commit restores cache and overlay', async () => {
  const {provider, calls} = harness();
  const source = new BgsSource();
  const prior = source._cache;
  assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
    allowDeferredFirstViewTrial: true}), true);
  await provider.tryLoad(source, 'storeExperience',
    {expectedPrototype: BgsSource.prototype});
  assert.equal(provider.observeFirstView(source,
    'dddddddd-dddd-4ddd-8ddd-dddddddddddd',
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: true}), true);
  assert.notStrictEqual(source._cache, prior);
  provider.stop();
  assert.strictEqual(source._cache, prior);
  assert.equal(calls.uninstall, 1);
  assert.equal(provider.status().stage, 0);
});

test('deferred seed rejects an unproved first-view call and restores cache', async () => {
  for (const options of [
    {expectedPrototype: BgsSource.prototype, firstCall: false,
      beforeNav: true},
    {expectedPrototype: BgsSource.prototype, firstCall: true,
      beforeNav: false},
    {expectedPrototype: {}, firstCall: true, beforeNav: true}
  ]) {
    const {provider, calls} = harness();
    const source = new BgsSource();
    const prior = source._cache;
    assert.equal(provider.arm({activeBundle: true, deferInitialView: true,
      allowDeferredFirstViewTrial: true}), true);
    await provider.tryLoad(source, 'storeExperience',
      {expectedPrototype: BgsSource.prototype});
    assert.equal(provider.observeFirstView(source,
      'dddddddd-dddd-4ddd-8ddd-dddddddddddd', options), false);
    assert.equal(provider.status().reason, 14);
    assert.strictEqual(source._cache, prior);
    assert.equal(calls.overlay, 0);
  }
});
