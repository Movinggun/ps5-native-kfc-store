'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

test('cached-module scan reports are numeric, coalesced and capped', () => {
  const messages = [];
  const timers = [];
  const scan = {scans: 0, refreshMaxMs: 0};
  const context = vm.createContext({
    console: {log: message => messages.push(message)},
    setTimeout: (callback, delay) => {
      timers.push({callback, delay});
      return timers.length;
    },
    clearTimeout: () => {},
    KfcLegacyCompanions: {status: () => scan},
  });
  const source = fs.readFileSync(path.join(__dirname, '..', '..',
    'store-rnps-js-hook', 'store-runtime-family-status.js'), 'utf8');
  vm.runInContext(source, context);
  const reporter = context.__kfcStoreRuntimeFamilyStatusV1;
  reporter.emit();
  reporter.emit();
  assert.deepEqual(messages.filter(line => line.startsWith('kfcsn1|')),
    ['kfcsn1|0|0|1']);
  scan.scans = 5;
  scan.refreshMaxMs = 23;
  reporter.scan();
  reporter.scan();
  const queued = timers.filter(item => item.delay === 500);
  assert.equal(queued.length, 1);
  queued[0].callback();
  assert.deepEqual(messages.filter(line => line.startsWith('kfcsn1|')),
    ['kfcsn1|0|0|1', 'kfcsn1|5|23|2']);
  for (let index = 6; index < 60; ++index) {
    scan.scans = index;
    reporter.emit();
  }
  const markers = messages.filter(line => line.startsWith('kfcsn1|'));
  assert.equal(markers.length, 32);
  assert.ok(markers.every(line => /^kfcsn1\|[0-9|]+$/.test(line)));
});
