'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

const scripts = path.join(__dirname, '..', '..', 'store-rnps-js-hook');
function run(context, filename) {
  vm.runInContext(fs.readFileSync(path.join(scripts, filename), 'utf8'),
    context);
}

test('image shape counts inspect cached exports without loading modules', () => {
  const context = vm.createContext({});
  run(context, 'legacy-bgs-capability-classifier.js');
  run(context, 'legacy-bgs-role-resolver.js');
  const Bgs = function () {};
  Bgs.prototype.loadBgsExperience = function () {};
  const exports = [
    {default: Bgs},
    {getNetworkImageURL() {}, getBoxArtUrl() {}},
    {getNetworkImageURL() {}},
    {getBoxArtUrl() {}},
  ];
  let factoryCalls = 0;
  const loader = function () { ++factoryCalls; };
  loader.s = 0;
  loader.m = exports.map(() => function () { ++factoryCalls; });
  loader.c = Object.fromEntries(exports.map((entry, id) =>
    [id, {i: id, exports: entry}]));
  const report = context.KfcLegacyBgsCapabilityClassifier.inspect(loader);
  assert.equal(report.state, 2);
  assert.equal(report.imageCount, 1);
  assert.equal(report.imageNetworkOnlyCount, 1);
  assert.equal(report.imageBoxOnlyCount, 1);
  const resolved = context.KfcLegacyBgsRoleResolver.inspect(loader);
  assert.equal(resolved.imageCachedBoth, 1);
  assert.equal(resolved.imageNetworkOnly, 1);
  assert.equal(resolved.imageBoxOnly, 1);
  assert.equal(resolved.roles.image.moduleId, 1);
  assert.equal(factoryCalls, 0);
});

test('image marker is numeric, changes only, and capped', () => {
  const messages = [];
  const image = {imageCachedBoth: 0, imageNetworkOnly: 1,
    imageBoxOnly: 2, artCount: 0, roles: {image: false}};
  const context = vm.createContext({
    console: {log: message => messages.push(message)},
    setTimeout: () => 1,
    clearTimeout: () => {},
    KfcLegacyCompanions: {status: () => image},
  });
  run(context, 'store-runtime-family-status.js');
  const reporter = context.__kfcStoreRuntimeFamilyStatusV1;
  reporter.emit();
  reporter.emit();
  assert.deepEqual(messages.filter(message => message.startsWith('kfcimg1|')),
    ['kfcimg1|0|1|2|0|0|1']);
  for (let i = 1; i <= 10; ++i) {
    image.artCount = i;
    reporter.emit();
  }
  let markers = messages.filter(message => message.startsWith('kfcimg1|'));
  assert.equal(markers.length, 7);
  assert.equal(markers[6], 'kfcimg1|0|1|2|0|6|7');
  image.roles.image = true;
  reporter.emit();
  markers = messages.filter(message => message.startsWith('kfcimg1|'));
  assert.equal(markers.length, 8);
  assert.equal(markers[7], 'kfcimg1|0|1|2|1|10|8');
  assert.ok(markers.every(message => /^kfcimg1\|[0-9|]+$/.test(message)));
});
