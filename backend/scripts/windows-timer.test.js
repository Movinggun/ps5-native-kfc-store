"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { createTransferPacer } = require("../src/installs");

test("timer batching preserves per-console limits with coarse timers", async () => {
  let clock = 0;
  const waits = [];
  const pace = createTransferPacer(() => clock, async ms => {
    waits.push(ms);
    clock += Math.ceil(ms / 15.625) * 15.625;
  }, 20);
  for (let i = 0; i < 10; i++) await pace("fast", 1000, 250_000);
  assert.equal(waits.length, 0);
  await pace("other", 1000, 250_000);
  assert.equal(waits.length, 0);
  await pace("fast", 1000, 250_000);
  assert.deepEqual(waits, [20]);
  await pace("slow", 1, 65_536);
  await pace("slow", 1, 65_536);
  assert.equal(waits.at(-1), 524);
  const count = waits.length;
  for (let i = 0; i < 101; i++) await pace("ten-gig", 10_000, 250_000);
  assert.equal(waits.length, count + 1);
  assert.equal(waits.at(-1), 20);
});
