"use strict";
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const source = fs.readFileSync(path.join(__dirname, "diagnostics.js"), "utf8");

function harness() {
  const lines = [], timers = [];
  const context = vm.createContext({ console: { log: line => lines.push(line) },
    setTimeout: (fn, delay) => timers.push({fn, delay}),
    __kfcStoreBgsAdapterV1: {status: () => ({state: 3, bgsCalls: 0, secret: "private"})} });
  vm.runInContext(source, context);
  return {context, lines, timers};
}

test("records delayed loader counters, omits non-counter fields, and bounds events", () => {
  const {context, lines, timers} = harness();
  context.__kfcStoreDiagnosticsV1.sample();
  assert.deepEqual(timers.map(t => t.delay), [1000, 5000, 15000]);
  timers.forEach(t => t.fn());
  assert.equal(lines.length, 5);
  assert.equal(lines.some(l => l.includes("private")), false);
  assert.equal(JSON.parse(lines[4].slice(9)).bgs.state, 3);
  for (let i = 0; i < 100; i++) context.__kfcStoreDiagnosticsV1.report("repeat");
  assert.equal(lines.length, 32);
  assert.ok(lines.every(l => l.length <= 3009));
});

test("redacts URLs and console tokens from actual error messages", () => {
  const {context, lines} = harness();
  context.__kfcStoreDiagnosticsV1.report("failure", new Error(
    "fetch https://user:password@host/path?secret=value Bearer hidden kfcs_ABC kfcd_DEF\nfailed"));
  const error = JSON.parse(lines[1].slice(9)).error;
  assert.equal(error.name, "Error");
  assert.match(error.message, /<url>/);
  assert.doesNotMatch(error.message, /password|secret=value|hidden|ABC|DEF|\n/);
});

test("keeps the working log sink when the Store replaces console.log", () => {
  const {context, lines, timers} = harness();
  context.console.log = () => {};
  context.__kfcStoreDiagnosticsV1.sample();
  context.console = {log() { throw new Error("replacement logger"); }};
  timers.forEach(t => t.fn());
  assert.deepEqual(lines.map(l => JSON.parse(l.slice(9)).stage),
    ["diagnostics-ready", "bundle-return", "after-1000ms", "after-5000ms", "after-15000ms"]);
});

test("installDraftFromAdapter reports the actual exception and rethrows it unchanged", () => {
  const {context, lines} = harness();
  const expected = new Error("specific catalog failure");
  context.__kfcStoreFetchAdapterV1 = {syntheticCategoryPage() { throw expected; }};
  vm.runInContext(fs.readFileSync(path.join(__dirname, "../kfc-store-ems/full-overlay.js"), "utf8"), context);
  assert.throws(() => context.KfcFullOverlay.installDraftFromAdapter("unused"), e => e === expected);
  const report = JSON.parse(lines[1].slice(9));
  assert.equal(report.stage, "install-draft-threw");
  assert.equal(report.error.message, expected.message);
});

test("diagnostic sink failure cannot replace the original exception", () => {
  const {context} = harness();
  const expected = new Error("original");
  context.__kfcStoreFetchAdapterV1 = {syntheticCategoryPage() { throw expected; }};
  context.__kfcStoreDiagnosticsV1.report = () => { throw new Error("sink failed"); };
  vm.runInContext(fs.readFileSync(path.join(__dirname, "../kfc-store-ems/full-overlay.js"), "utf8"), context);
  assert.throws(() => context.KfcFullOverlay.installDraftFromAdapter("unused"), e => e === expected);
});

test("a failing adapter status cannot hide the captured exception", () => {
  const {context, lines} = harness();
  context.__kfcStoreBgsAdapterV1.status = () => { throw new Error("status failed"); };
  context.__kfcStoreDiagnosticsV1.report("failure", new Error("original failure"));
  const report = JSON.parse(lines[1].slice(9));
  assert.equal(report.bgs.statusFailed, true);
  assert.equal(report.error.message, "original failure");
});
