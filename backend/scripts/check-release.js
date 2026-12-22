"use strict";

const fs = require("node:fs");
const path = require("node:path");

const argument = process.argv[2];
const strict = argument === "--release-dir";
if (argument && argument !== "--release-dir" && argument !== "--root") {
  console.error("Usage: node scripts/check-release.js [--root DIR | --release-dir DIR]");
  process.exit(2);
}
const root = path.resolve(process.argv[3] || path.resolve(__dirname, ".."));
const blockedNames = new Set(["config.json", "catalog.json", "state.json",
  "ticket-key.bin", ".env"]);
const blockedDirectories = new Set(["data", "media", "node_modules",
  "test", "tests", "__tests__"]);
const workingOnly = new Set([".git", "data", "media", "node_modules",
  "test", "tests", "__tests__"]);
const blockedExtensions = new Set([".pkg", ".elf", ".self", ".sprx", ".pfs"]);
const textExtensions = new Set([".js", ".json", ".md", ".txt", ".html", ".css",
  ".example", ".gitignore"]);
const privatePatterns = [
  { name: "private LAN address", pattern: /\b(?:10\.\d{1,3}|192\.168)\.\d{1,3}\.\d{1,3}\b/ },
  { name: "NAS path", pattern: /\/var\/lib\/kfc-shop|\\\\[^\s\\]+\\(?:PS5|Media)\\/i },
  { name: "password in URL", pattern: /https?:\/\/[^\s/:]+:[^\s/@]+@/i }
];
const problems = [];
function inspect(directory, top = false) {
  for (const entry of fs.readdirSync(directory, { withFileTypes: true })) {
    const full = path.join(directory, entry.name);
    const relative = path.relative(root, full).replaceAll("\\", "/");
    if (!strict && top &&
        (workingOnly.has(entry.name) || blockedNames.has(entry.name))) continue;
    if (entry.isDirectory()) {
      if (blockedDirectories.has(entry.name)) problems.push(`runtime directory: ${relative}`);
      else if (entry.name === ".git") {
        if (strict) problems.push(`Git metadata in release: ${relative}`);
      } else inspect(full);
      continue;
    }
    if (!entry.isFile()) { problems.push(`unexpected file type: ${relative}`); continue; }
    if (blockedNames.has(entry.name) || blockedExtensions.has(path.extname(entry.name).toLowerCase()))
      problems.push(`runtime or media file: ${relative}`);
    if (strict && /(?:^|\/)[^/]+\.(?:test|spec)\.[cm]?js$/i.test(relative))
      problems.push(`test file in release: ${relative}`);
    if ([".png", ".jpg", ".jpeg"].includes(path.extname(entry.name).toLowerCase()) &&
        !relative.startsWith("docs/screenshots/"))
      problems.push(`artwork outside documentation: ${relative}`);
    if (textExtensions.has(path.extname(entry.name).toLowerCase()) ||
        entry.name === ".gitignore") {
      const contents = fs.readFileSync(full, "utf8");
      for (const item of privatePatterns)
        if (item.pattern.test(contents)) problems.push(`${item.name}: ${relative}`);
    }
  }
}
inspect(root, true);
for (const name of ["catalog.jpg", "subscriptions.jpg"])
  if (!fs.existsSync(path.join(root, "docs", "screenshots", name)))
    problems.push(`missing documentation screenshot: ${name}`);
if (problems.length) {
  for (const problem of problems) console.error(problem);
  process.exitCode = 1;
} else console.log("Source-only release check passed");
