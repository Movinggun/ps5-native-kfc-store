"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { createTransferRateTracker, createTransferPacer, transferReadChunkBytes } =
  require("../src/installs");

test("transfer rate tracks unique progress and expires after a stall", () => {
  let clock = 0;
  const rates = createTransferRateTracker(() => clock);
  rates.record("job", 0, 250_000);
  assert.equal(rates.get("job"), 0);

  clock = 1000;
  rates.record("job", 250_000, 2_250_000);
  assert.equal(rates.get("job"), 2_250_000);

  clock = 1500;
  rates.record("job", 2_250_000, 2_250_000); // duplicate range
  assert.equal(rates.get("job"), 2_250_000);
  clock = 6000;
  assert.equal(rates.get("job"), 0);

  clock = 7000;
  rates.record("job", 2_250_000, 3_250_000); // resumed transfer
  assert.equal(rates.get("job"), 0);
  clock = 8000;
  rates.record("job", 3_250_000, 4_250_000);
  assert.equal(rates.get("job"), 2_000_000);
  rates.clear("job");
  assert.equal(rates.get("job"), 0);
});

test("fractional pacing reaches gigabit rates without weakening low limits", async () => {
  let clock = 0;
  const waits = [];
  const pace = createTransferPacer(() => clock, async ms => {
    waits.push(ms); clock += ms;
  });
  for (let i = 0; i < 20; i++) await pace("gigabit", 1000, 65_536);
  const totalWait = waits.reduce((sum, ms) => sum + ms, 0);
  assert.ok(totalWait >= 8 && totalWait <= 13,
    `20 gigabit chunks should reserve roughly 10 ms, got ${totalWait}`);

  clock = 0;
  const sustained = createTransferPacer(() => clock, async ms => { clock += ms; });
  for (let i = 0; i < 2000; i++) await sustained("gigabit", 1000, 65_536);
  assert.ok(clock >= 1040 && clock <= 1192,
    `sustained gigabit pacing should allow at least 110 MB/s, got ${clock} ms`);

  clock = 0;
  const larger = createTransferPacer(() => clock, async ms => { clock += ms; });
  for (let i = 0; i < 500; i++)
    await larger("gigabit", 1000, transferReadChunkBytes(1000));
  assert.ok(clock >= 1040 && clock <= 1192,
    `larger gigabit chunks must keep the same pacing budget, got ${clock} ms`);

  clock = 0;
  const slowWaits = [];
  const slow = createTransferPacer(() => clock, async ms => {
    slowWaits.push(ms); clock += ms;
  });
  for (let i = 0; i < 4; i++) await slow("limited", 10, 65_536);
  assert.ok(slowWaits.reduce((sum, ms) => sum + ms, 0) >= 157,
    "10 Mb/s pacing must keep cumulative debt");
  const before = slowWaits.length;
  await slow("another-console", 10, 65_536);
  assert.equal(slowWaits.length, before,
    "a second console has an independent rate budget");
});
