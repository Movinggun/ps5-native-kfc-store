"use strict";

// Match the full backend's package query: title COLLATE NOCASE, version DESC.
// SQLite NOCASE folds ASCII only, then compares the remaining UTF-8 bytes.
function sqliteNoCase(value) {
  return Buffer.from(String(value || "").replace(/[A-Z]/g, letter => letter.toLowerCase()));
}

function compareCatalogPackages(a, b) {
  return Buffer.compare(sqliteNoCase(a.title), sqliteNoCase(b.title)) ||
    -Buffer.compare(Buffer.from(String(a.version || "")),
      Buffer.from(String(b.version || ""))) ||
    a.id.localeCompare(b.id);
}

module.exports = { compareCatalogPackages };
