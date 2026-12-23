"use strict";

const fs = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");

function createState(dataDirectory) {
  fs.mkdirSync(dataDirectory, { recursive: true, mode: 0o700 });
  const file = path.join(dataDirectory, "state.json");
  let value = { version: 1, consoles: {}, jobs: {}, groups: {}, groupRevision: 0,
    catalogRevision: 0, catalogOverrides: {}, packageOverrides: {},
    layoutV1: null, layoutV2: null, layoutV1Revision: 0, layoutV2Revision: 0,
    layoutV1UpdatedAt: null, layoutV2UpdatedAt: null,
    layoutActiveSource: null,
    layoutV1History: [], layoutV2History: [],
    layoutV2Draft: null, layoutV2DraftRevision: 0, layoutV2DraftUpdatedAt: null };
  if (fs.existsSync(file)) {
    const disk = JSON.parse(fs.readFileSync(file, "utf8"));
    if (disk.version !== 1 || !disk.consoles || !disk.jobs)
      throw new Error("Unsupported native Store state file");
    value = { ...value, ...disk };
  }
  function save(next = value) {
    const temporary = `${file}.${process.pid}.${crypto.randomBytes(4).toString("hex")}.tmp`;
    try {
      fs.writeFileSync(temporary, JSON.stringify(next), { mode: 0o600, flag: "wx" });
      fs.renameSync(temporary, file);
    } finally {
      if (fs.existsSync(temporary)) fs.rmSync(temporary);
    }
  }
  function update(action) {
    const next = structuredClone(value);
    const result = action(next);
    save(next);
    value = next;
    return result;
  }
  return { read: () => value, update, save };
}

module.exports = { createState };
