"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { isActiveTransfer } = require("../src/job-state");

test("queued and downloading jobs block publication", () => {
  assert.equal(isActiveTransfer({ phase: "queued" }), true);
  assert.equal(isActiveTransfer({ phase: "downloading" }), true);
});

test("stalled or errored jobs do not block publication", () => {
  assert.equal(isActiveTransfer({ phase: "downloading", stalled: true }), false);
  assert.equal(isActiveTransfer({
    phase: "downloading", error: "Transfer interrupted"
  }), false);
});

test("finished and unknown phases do not block publication", () => {
  for (const phase of ["done", "failed", "cancelled", undefined, null])
    assert.equal(isActiveTransfer({ phase }), false);
  assert.equal(isActiveTransfer(null), false);
});
