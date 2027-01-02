'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

test('category diagnostics record bounded page geometry after a delayed flush', () => {
  const source = fs.readFileSync(path.join(__dirname, '..', '..',
    'store-rnps-js-hook', 'store-runtime-family-status.js'), 'utf8');
  const messages = [];
  const timers = [];
  const context = vm.createContext({
    console: {log: message => messages.push(message)},
    setTimeout: (callback, delay) => {
      timers.push({callback, delay});
      return timers.length;
    },
    clearTimeout: () => {},
  });
  vm.runInContext(source, context);
  const reporter = context.__kfcStoreRuntimeFamilyStatusV1;
  reporter.categoryPage(16, 0, 0, 0, 0, 0, false);
  reporter.categoryPage(1, 0, 20, 20, 250, 15, false);
  reporter.categoryPage(1, 20, 20, 20, 250, 45, false);
  assert.equal(messages.some(message => message.startsWith('kfcpg1|')), false);
  assert.equal(timers.filter(item => item.delay === 500).length, 1);
  context.console.log = () => {};
  timers.find(item => item.delay === 500).callback();
  assert.equal(messages.find(message => message.startsWith('kfcpg1|')),
    'kfcpg1|17|2|1|1|20|20|20|250|45|0|1');
});
