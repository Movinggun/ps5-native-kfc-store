'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

const classifier = fs.readFileSync(path.join(__dirname, '..',
  'legacy-bgs-capability-classifier.js'), 'utf8');
const resolver = fs.readFileSync(path.join(__dirname, '..',
  'legacy-bgs-role-resolver.js'), 'utf8');
const adapter = fs.readFileSync(path.join(__dirname, '..',
  'dynamic-bgs-experience.js'), 'utf8');

function harness({entry = 7, bgs = 53, moduleCount = 73, otherBgs = null,
  unsupported = false, readonlyCache = false, emptyCache = false} = {}) {
  let timer = null;
  const context = vm.createContext({
    setTimeout(fn) { timer = fn; return 17; },
    clearTimeout() { timer = null; }
  });
  vm.runInContext(classifier, context);
  vm.runInContext(resolver, context);
  vm.runInContext(adapter, context);
  vm.runInContext(`
    var stock = {id: 'experience', navTree: {items: []}, views: []};
    var overlay = {id: 'experience', navTree: {items: []}, views: [{id: 'kfc'}]};
    var mock = {overlayCalls: 0, detailChecks: 0,
      fullCommitted: false, uninstallCalls: 0};
    __kfcStoreFetchAdapterV1 = {
      status: function () { return {installed: true}; },
      overlayExperience: function () { return null; },
      confirmDetailViewsInExperience: function (cache) {
        mock.detailChecks += 1;
        return cache === overlay;
      }
    };
    KfcFullOverlay = {
      overlayExperience: function (cache) {
        mock.overlayCalls += 1;
        return cache === stock ? overlay : null;
      },
      confirmNavigationInExperience: function (cache) {
        return cache === overlay;
      },
      confirmViewsInExperience: function (cache) {
        if (cache === overlay) mock.fullCommitted = true;
        return cache === overlay;
      },
      uninstall: function () {
        mock.uninstallCalls += 1;
        mock.fullCommitted = false;
      }
    };
    var fixture = (function () {
      var entry = ${entry}, bgs = ${bgs}, otherBgs = ${otherBgs ?? 'null'};
      var modules = new Array(${moduleCount}), cache = {};
      function createSource(module, exports) {
        function Source() { this._cache = null; this.calls = 0; }
        ${unsupported ? '' : `Source.prototype.loadBgsExperience = function (key) {
          this.calls += 1;
          ${emptyCache ? '' : 'this._cache = stock;'}
          ${readonlyCache ? `Object.defineProperty(this, '_cache', {
            value: stock, writable: false, configurable: false
          });` : ''}
          return Promise.resolve('native');
        };`}
        exports.default = Source;
      }
      modules[bgs] = createSource;
      if (otherBgs !== null)
        modules[otherBgs] = function (module, exports) {
          function Other() {}
          Other.prototype.loadBgsExperience = function () {};
          exports.default = Other;
        };
      modules[entry] = function (module, exports, req) {
        if (otherBgs !== null) req(otherBgs);
        exports.Source = req(bgs).default;
      };
      function req(id) {
        if (cache[id]) return cache[id].exports;
        var module = cache[id] = {i: id, exports: {}};
        modules[id].call(module.exports, module, module.exports, req);
        return module.exports;
      }
      req.s = entry;
      req.m = modules;
      req.c = cache;
      return {req: req};
    })();
  `, context);
  return {
    context, api: context.KfcDynamicBgsExperience, moduleCount,
    originalCall: vm.runInContext('Function.prototype.call', context),
    currentCall: () => vm.runInContext('Function.prototype.call', context),
    runEntry: () => vm.runInContext(`fixture.req(${entry})`, context),
    fireTimeout() { assert.equal(typeof timer, 'function'); timer(); },
    timerArmed: () => typeof timer === 'function'
  };
}

function arm(h, entry, bgs) {
  return h.api.arm({activeBundle: true, entryId: entry,
    moduleCount: h.moduleCount, bgsCandidates: [bgs]});
}

function stageCapturedEntry(h, entry) {
  vm.runInContext(`fixture.req.c[${entry}] =
    {i: ${entry}, exports: {}};`, h.context);
  return () => vm.runInContext(`
    var module = fixture.req.c[${entry}];
    fixture.req.m[${entry}].call(module.exports,
      module, module.exports, fixture.req);
  `, h.context);
}

test('a handed live loader installs the BGS seam before entry without a second call observer', async () => {
  for (const [entry, moduleCount, bgs] of [
    [606, 1774, 1107], [605, 1764, 1108]
  ]) {
    const h = harness({entry, moduleCount, bgs});
    const continueEntry = stageCapturedEntry(h, entry);
    assert.equal(h.api.armCaptured(h.context.fixture.req,
      {activeBundle: true, bgsCandidates: [bgs],
        entryId: entry, moduleCount}), true);
    assert.equal(h.currentCall(), h.originalCall);
    assert.equal(h.api.status().state, 2);
    assert.equal(h.api.status().captureMode, 2);
    assert.equal(h.api.roles(), null, 'uncached BGS export is not guessed');
    continueEntry();
    assert.equal(h.api.status().state, 3);
    const roles = h.api.roles();
    assert.equal(roles.state, 2);
    assert.equal(roles.roles.bgs.moduleId, bgs);
    assert.equal(roles.entryId, entry);
    const source = vm.runInContext(`new (fixture.req.c[${entry}]
      .exports.Source)()`, h.context);
    assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
    assert.equal(source._cache, h.context.overlay);
    assert.equal(h.api.status().overlays, 1);
    h.api.uninstall();
  }
});

test('handed loader rejects stale geometry and an unverified candidate without touching entry', () => {
  const h = harness({entry: 605, moduleCount: 1764, bgs: 1108});
  stageCapturedEntry(h, 605);
  const factory = h.context.fixture.req.m[1108];
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: false, bgsCandidates: [1108]}), false);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108], moduleCount: 1774}), false);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108, 1109]}), false);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108], roles: {
      state: 2, entryId: 605, moduleCount: 1764,
      roles: {bgs: {moduleId: 1107}}
    }}), false);
  assert.equal(h.context.fixture.req.m[1108], factory);
  assert.equal(h.currentCall(), h.originalCall);
  assert.equal(h.api.status().state, 0);
});

test('handed loader expires an unused factory wrapper and preserves native entry', () => {
  const h = harness({entry: 605, moduleCount: 1764, bgs: 1108});
  const continueEntry = stageCapturedEntry(h, 605);
  const factory = h.context.fixture.req.m[1108];
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108]}), true);
  assert.notEqual(h.context.fixture.req.m[1108], factory);
  h.fireTimeout();
  assert.equal(h.context.fixture.req.m[1108], factory);
  assert.equal(h.api.status().state, 5);
  assert.doesNotThrow(continueEntry);
  assert.equal(h.currentCall(), h.originalCall);
});

test('handed loader accepts a matching cached role snapshot without replacing its factory', async () => {
  const h = harness({entry: 605, moduleCount: 1764, bgs: 1108});
  vm.runInContext('fixture.req(1108)', h.context);
  stageCapturedEntry(h, 605);
  const factory = h.context.fixture.req.m[1108];
  const roles = h.context.KfcLegacyBgsRoleResolver.inspect(
    h.context.fixture.req);
  assert.equal(roles.state, 2);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108], roles}), true);
  assert.equal(h.api.status().state, 3);
  assert.equal(h.context.fixture.req.m[1108], factory);
  const source = vm.runInContext('new (fixture.req(1108).default)()',
    h.context);
  await source.loadBgsExperience('storeExperience');
  assert.equal(source._cache, h.context.overlay);
});

test('handed loader refuses duplicate live BGS exports after natural entry', async () => {
  const h = harness({entry: 605, moduleCount: 1764,
    bgs: 1108, otherBgs: 1200});
  const continueEntry = stageCapturedEntry(h, 605);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108]}), true);
  assert.doesNotThrow(continueEntry);
  assert.equal(h.api.status().state, 6);
  assert.equal(h.api.status().reason, 5);
  const source = vm.runInContext('new (fixture.req(1108).default)()',
    h.context);
  await source.loadBgsExperience('storeExperience');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.currentCall(), h.originalCall);
});

test('validated BGS wrapper offers the cold provider the first exact Store call', async () => {
  const h = harness({entry: 605, moduleCount: 1764,
    bgs: 1108, emptyCache: true});
  const continueEntry = stageCapturedEntry(h, 605);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108]}), true);
  continueEntry();
  h.context.KfcStoreRuntimeFamilySelector = {
    inspect: () => ({state: 3})
  };
  vm.runInContext(`KfcColdBgsSeed = {
    calls: 0,
    tryLoad(source, key, options) {
      ++this.calls;
      if (key !== 'storeExperience' ||
          !options.expectedPrototype.isPrototypeOf(source)) return null;
      source._cache = stock;
      return Promise.resolve(undefined);
    }
  };`, h.context);
  const source = vm.runInContext('new (fixture.req(1108).default)()',
    h.context);
  assert.equal(await source.loadBgsExperience('otherExperience'), 'native');
  assert.equal(source.calls, 1);
  assert.equal(h.context.KfcColdBgsSeed.calls, 0);
  assert.equal(await source.loadBgsExperience('storeExperience'), undefined);
  assert.equal(source.calls, 1, 'native BGS was skipped for validated seed');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.api.status().coldSeeds, 1);
});

test('a declining cold provider leaves native BGS and cache unchanged', async () => {
  const h = harness({entry: 605, moduleCount: 1764,
    bgs: 1108, emptyCache: true});
  const continueEntry = stageCapturedEntry(h, 605);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108]}), true);
  continueEntry();
  h.context.KfcStoreRuntimeFamilySelector = {
    inspect: () => ({state: 3})
  };
  vm.runInContext(`KfcColdBgsSeed = {
    calls: 0, tryLoad() { ++this.calls; return null; }
  };`, h.context);
  const source = vm.runInContext('new (fixture.req(1108).default)()',
    h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source.calls, 1);
  assert.equal(source._cache, null);
  assert.equal(h.context.KfcColdBgsSeed.calls, 1);
  assert.equal(h.api.status().coldSeeds, 0);
  assert.equal(h.api.status().seedGateReason, 6);
});

test('a declined second Store source cannot uninstall the first committed graph', async () => {
  const h = harness({entry: 605, moduleCount: 1764, bgs: 1108});
  const continueEntry = stageCapturedEntry(h, 605);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108]}), true);
  continueEntry();
  h.context.KfcStoreRuntimeFamilySelector = {inspect: () => ({state: 3})};
  vm.runInContext(`KfcColdBgsSeed = {
    tryLoad() { return null; },
    protectsSeedFrom() { return true; }
  };`, h.context);
  h.context.mock.fullCommitted = true;
  const second = vm.runInContext('new (fixture.req(1108).default)()', h.context);
  assert.equal(await second.loadBgsExperience('storeExperience'), 'native');
  assert.equal(second._cache, h.context.stock);
  assert.equal(h.context.mock.overlayCalls, 0);
  assert.equal(h.context.mock.uninstallCalls, 0);
  assert.equal(h.context.mock.fullCommitted, true);
});

test('a committed deferred graph hands a second source its cache without rearming first view', async () => {
  const h = harness({entry: 605, moduleCount: 1764,
    bgs: 1108, emptyCache: true});
  const continueEntry = stageCapturedEntry(h, 605);
  assert.equal(h.api.armCaptured(h.context.fixture.req,
    {activeBundle: true, bgsCandidates: [1108]}), true);
  continueEntry();
  h.context.KfcStoreRuntimeFamilySelector = {inspect: () => ({state: 3})};
  vm.runInContext(`KfcColdBgsSeed = {
    status() { return {deferred: true, stage: 6,
      pendingFirstView: false}; },
    tryLoad(source) { source._cache = overlay;
      return Promise.resolve(undefined); }
  };`, h.context);
  const second = vm.runInContext('new (fixture.req(1108).default)()', h.context);
  assert.equal(await second.loadBgsExperience('storeExperience'), undefined);
  assert.equal(second.calls, 0, 'no native reload after a committed handoff');
  assert.strictEqual(second._cache, h.context.overlay);
  assert.equal(h.api.status().coldSeeds, 1);
  assert.equal(h.context.mock.uninstallCalls, 0);
});

test('captures arbitrary active loader IDs and overlays only after natural BGS completion', async () => {
  for (const [entry, bgs] of [[7, 53], [11, 62]]) {
    const h = harness({entry, bgs});
    assert.equal(arm(h, entry, bgs), true);
    assert.notEqual(h.currentCall(), h.originalCall);
    h.runEntry();
    assert.equal(h.currentCall(), h.originalCall);
    assert.equal(h.api.status().state, 3);
    const source = vm.runInContext(`new (fixture.req(${entry}).Source)()`,
      h.context);
    assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
    assert.equal(source._cache, h.context.overlay);
    assert.equal(h.api.status().overlays, 1);
    assert.equal(h.api.status().cacheSeen, 1);
    assert.equal(h.context.mock.detailChecks, 1);
    h.api.uninstall();
    assert.equal(h.api.status().state, 7);
    const later = vm.runInContext(`new (fixture.req(${entry}).Source)()`,
      h.context);
    assert.equal(await later.loadBgsExperience('storeExperience'), 'native');
    assert.equal(later._cache, h.context.stock);
  }
});

test('13.20 and 14.42-style loader shapes use the supplied unique BGS role', async () => {
  // The activeBundle flag is a test premise, not proof about a real console.
  for (const [entry, moduleCount, bgs] of [
    [606, 1774, 1107], [605, 1764, 1108]
  ]) {
    const h = harness({entry, moduleCount, bgs});
    assert.equal(arm(h, entry, bgs), true);
    h.runEntry();
    assert.equal(h.currentCall(), h.originalCall);
    assert.equal(h.api.status().state, 3);
    assert.equal(h.api.status().entryId, entry);
    assert.equal(h.api.status().moduleCount, moduleCount);
    assert.equal(h.api.status().candidateId, bgs);
    const source = vm.runInContext(`new (fixture.req(${entry}).Source)()`,
      h.context);
    assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
    assert.equal(source._cache, h.context.overlay);
    assert.equal(h.api.status().overlays, 1);
    h.api.uninstall();
  }
});

test('14.42-style cold BGS source with no experience cache stays unchanged', async () => {
  const h = harness({entry: 605, moduleCount: 1764, bgs: 1108,
    emptyCache: true});
  assert.equal(arm(h, 605, 1108), true);
  h.runEntry();
  assert.equal(h.api.status().state, 3);
  const source = vm.runInContext('new (fixture.req(605).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, null);
  assert.equal(h.api.status().bgsCalls, 1);
  assert.equal(h.api.status().cacheSeen, 0);
  assert.equal(h.api.status().overlays, 0);
  assert.equal(h.api.status().misses, 1);
  assert.equal(h.context.mock.overlayCalls, 0);
  assert.equal(h.currentCall(), h.originalCall);
});

test('14.42-style duplicate live BGS exports reject an offline unique hint', async () => {
  const h = harness({entry: 605, moduleCount: 1764,
    bgs: 1108, otherBgs: 1200});
  assert.equal(arm(h, 605, 1108), true);
  h.runEntry();
  assert.equal(h.api.status().state, 6);
  assert.equal(h.api.status().reason, 5);
  assert.equal(h.currentCall(), h.originalCall);
  const source = vm.runInContext('new (fixture.req(605).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.api.status().overlays, 0);
});

test('refuses absent or ambiguous active-bundle BGS candidates', () => {
  const h = harness();
  assert.equal(h.api.arm({activeBundle: false, entryId: 7,
    moduleCount: 73, bgsCandidates: [53]}), false);
  assert.equal(h.api.arm({activeBundle: true, entryId: 7,
    moduleCount: 73, bgsCandidates: []}), false);
  assert.equal(h.api.arm({activeBundle: true, entryId: 7,
    moduleCount: 73, bgsCandidates: [53, 54]}), false);
  assert.equal(h.currentCall(), h.originalCall);
});

test('leaves native BGS unmodified when unique runtime export proof fails', async () => {
  const h = harness({otherBgs: 54});
  assert.equal(arm(h, 7, 53), true);
  h.runEntry();
  assert.equal(h.api.status().state, 6);
  assert.equal(h.api.status().reason, 5);
  assert.equal(h.currentCall(), h.originalCall);
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
});

test('a wrong module candidate and an unsupported export fail closed', () => {
  const wrong = harness();
  assert.equal(arm(wrong, 7, 54), true);
  wrong.runEntry();
  assert.equal(wrong.api.status().state, 1);
  wrong.fireTimeout();
  assert.equal(wrong.api.status().state, 5);
  assert.equal(wrong.currentCall(), wrong.originalCall);
  const unsupported = harness({unsupported: true});
  assert.equal(arm(unsupported, 7, 53), true);
  unsupported.runEntry();
  assert.equal(unsupported.api.status().state, 6);
  assert.equal(unsupported.api.status().overlays, 0);
});

test('entry miss expires without retaining the global call interceptor', () => {
  const h = harness();
  assert.equal(arm(h, 11, 53), true);
  h.runEntry();
  assert.equal(h.api.status().state, 1);
  h.fireTimeout();
  assert.equal(h.api.status().state, 5);
  assert.equal(h.currentCall(), h.originalCall);
});

test('deferred entry after RunScript return stays bounded and restores the call hook', () => {
  const h = harness();
  assert.equal(arm(h, 7, 53), true);
  h.api.finishBundle();
  assert.equal(h.timerArmed(), true);
  assert.notEqual(h.currentCall(), h.originalCall);
  h.runEntry();
  assert.equal(h.api.status().state, 3);
  assert.equal(h.currentCall(), h.originalCall);
});

test('non-Store load and rejected full overlay preserve the native cache', async () => {
  const h = harness();
  assert.equal(arm(h, 7, 53), true);
  h.runEntry();
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  await source.loadBgsExperience('otherExperience');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.api.status().bgsCalls, 0);
  h.context.KfcFullOverlay.confirmViewsInExperience = () => false;
  await source.loadBgsExperience('storeExperience');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.api.status().overlays, 0);
  assert.equal(h.api.status().misses, 1);
});

test('a naturally preloaded unique BGS export is decorated without a factory swap', async () => {
  const h = harness();
  vm.runInContext('fixture.req(53)', h.context);
  const nativeLoad = vm.runInContext(
    'fixture.req.c[53].exports.default.prototype.loadBgsExperience',
    h.context);
  const naturalFactory = vm.runInContext('fixture.req.m[53]', h.context);
  assert.equal(arm(h, 7, 53), true);
  h.runEntry();
  assert.equal(h.api.status().state, 3);
  assert.equal(vm.runInContext('fixture.req.m[53]', h.context), naturalFactory);
  assert.equal(h.api.status().factoryCalls, 0);
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  await source.loadBgsExperience('storeExperience');
  assert.equal(source._cache, h.context.overlay);
  h.api.uninstall();
  assert.equal(vm.runInContext(
    'fixture.req.c[53].exports.default.prototype.loadBgsExperience',
    h.context), nativeLoad);
});

test('read-only native cache rolls back a committed full overlay', async () => {
  const h = harness({readonlyCache: true});
  assert.equal(arm(h, 7, 53), true);
  h.runEntry();
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.context.mock.fullCommitted, false);
  assert.equal(h.context.mock.uninstallCalls, 1);
  assert.equal(h.api.status().overlays, 0);
  assert.equal(h.api.status().misses, 1);
});

test('invalid full navigation and a null pending overlay both clean up', async () => {
  for (const nullOverlay of [false, true]) {
    const h = harness();
    if (nullOverlay) {
      h.context.KfcFullOverlay.overlayExperience = () => {
        h.context.mock.fullCommitted = true;
        return null;
      };
    } else {
      h.context.KfcFullOverlay.confirmNavigationInExperience = () => false;
    }
    assert.equal(arm(h, 7, 53), true);
    h.runEntry();
    const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
    assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
    assert.equal(source._cache, h.context.stock);
    assert.equal(h.context.mock.fullCommitted, false);
    assert.equal(h.context.mock.uninstallCalls, 1);
    assert.equal(h.api.status().overlays, 0);
  }
});

test('a throwing prototype Proxy after native factory completion fails closed', async () => {
  const h = harness();
  vm.runInContext(`
    var nativeFactory = fixture.req.m[53];
    fixture.req.m[53] = function (module, exports, req) {
      nativeFactory(module, exports, req);
      var source = exports.default, original = source.prototype, checks = 0;
      source.prototype = new Proxy(original, {
        getOwnPropertyDescriptor: function (target, key) {
          if (key === 'loadBgsExperience' && ++checks === 3)
            throw Error('prototype inspection trap');
          return Reflect.getOwnPropertyDescriptor(target, key);
        }
      });
    };
  `, h.context);
  assert.equal(arm(h, 7, 53), true);
  assert.doesNotThrow(h.runEntry);
  assert.equal(h.currentCall(), h.originalCall);
  assert.equal(h.api.status().state, 6);
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
});

test('a throwing loader cache descriptor preserves the native entry result', async () => {
  const h = harness();
  vm.runInContext(`
    fixture.req.c = new Proxy(fixture.req.c, {
      getOwnPropertyDescriptor: function (target, key) {
        if (key === '53') throw Error('cache inspection trap');
        return Reflect.getOwnPropertyDescriptor(target, key);
      }
    });
  `, h.context);
  assert.equal(arm(h, 7, 53), true);
  assert.doesNotThrow(h.runEntry);
  assert.equal(h.currentCall(), h.originalCall);
  assert.equal(h.api.status().state, 6);
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
});

test('a transient factory-table read trap restores its hook and returns native result', async () => {
  const h = harness();
  vm.runInContext(`
    var candidateReads = 0;
    fixture.req.m = new Proxy(fixture.req.m, {
      get: function (target, key, receiver) {
        if (key === '53' && ++candidateReads === 4)
          throw Error('factory restore trap');
        return Reflect.get(target, key, receiver);
      }
    });
  `, h.context);
  const naturalFactory = vm.runInContext('fixture.req.m[53]', h.context);
  assert.equal(arm(h, 7, 53), true);
  assert.doesNotThrow(h.runEntry);
  assert.equal(h.currentCall(), h.originalCall);
  assert.equal(h.api.status().state, 6);
  assert.equal(vm.runInContext('fixture.req.m[53]', h.context), naturalFactory);
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
});

test('a throwing fetch status accessor does not reject a successful native load', async () => {
  const h = harness();
  assert.equal(arm(h, 7, 53), true);
  h.runEntry();
  Object.defineProperty(h.context.__kfcStoreFetchAdapterV1, 'status', {
    get() { throw Error('fetch status accessor trap'); }, configurable: true
  });
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.equal(await source.loadBgsExperience('storeExperience'), 'native');
  assert.equal(source._cache, h.context.stock);
  assert.equal(h.api.status().overlays, 0);
  assert.equal(h.api.status().misses, 1);
});

test('the native BGS method exception propagates unchanged', () => {
  const h = harness();
  vm.runInContext(`
    var nativeFactory = fixture.req.m[53];
    var nativeError = Error('native BGS failure');
    fixture.req.m[53] = function (module, exports, req) {
      nativeFactory(module, exports, req);
      exports.default.prototype.loadBgsExperience = function () {
        throw nativeError;
      };
    };
  `, h.context);
  assert.equal(arm(h, 7, 53), true);
  h.runEntry();
  const source = vm.runInContext('new (fixture.req(7).Source)()', h.context);
  assert.throws(() => source.loadBgsExperience('storeExperience'),
    error => error === h.context.nativeError);
});
