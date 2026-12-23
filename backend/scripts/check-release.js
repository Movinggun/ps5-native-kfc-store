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
  "ticket-key.bin", "admin-password.json", ".env"]);
const blockedDirectories = new Set(["data", "media", "node_modules",
  "metadata", "test", "tests", "__tests__", ".runtime"]);
const workingOnly = new Set([".git", "data", "media", "node_modules",
  "metadata", "test", "tests", "__tests__", ".runtime"]);
const blockedExtensions = new Set([".pkg", ".elf", ".self", ".sprx", ".pfs"]);
const textExtensions = new Set([".js", ".json", ".md", ".txt", ".html", ".css", ".ts", ".tsx",
  ".mjs", ".ps1", ".example", ".gitignore"]);
const allowedExtensions = new Set([...textExtensions, ".png", ".jpg", ".jpeg"]);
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
    if (!strict && ((top && (workingOnly.has(entry.name) || blockedNames.has(entry.name))) ||
        entry.name === "node_modules" || entry.name.endsWith(".tsbuildinfo"))) continue;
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
    if (entry.name !== "LICENSE" && entry.name !== ".gitignore" &&
        relative !== "start-store.cmd" &&
        !allowedExtensions.has(path.extname(entry.name).toLowerCase()))
      problems.push(`unexpected file extension: ${relative}`);
    if (strict && /(?:^|\/)[^/]+\.(?:test|spec)\.[cm]?js$/i.test(relative))
      problems.push(`test file in release: ${relative}`);
    if ([".png", ".jpg", ".jpeg"].includes(path.extname(entry.name).toLowerCase()) &&
        !relative.startsWith("docs/screenshots/"))
      problems.push(`artwork outside documentation: ${relative}`);
    if (textExtensions.has(path.extname(entry.name).toLowerCase()) ||
        relative === "start-store.cmd" ||
        entry.name === ".gitignore") {
      const contents = fs.readFileSync(full, "utf8");
      for (const item of privatePatterns)
        if (item.pattern.test(contents)) problems.push(`${item.name}: ${relative}`);
    }
  }
}
inspect(root, true);
// The standalone backend carries the exact native planner used by the client.
// A backend-only source archive has no sibling client tree, so it remains
// independently checkable after extraction.
const clientPlanner = path.resolve(root, "../client/apps/kfc-store-ems/full-overlay.js");
const backendPlanner = path.resolve(root, "src/native-store-overlay-planner.js");
if (fs.existsSync(clientPlanner) && fs.existsSync(backendPlanner) &&
    !fs.readFileSync(clientPlanner).equals(fs.readFileSync(backendPlanner)))
  problems.push("backend native Store planner differs from client planner");
for (const name of ["catalog.jpg", "subscriptions.jpg"])
  if (!fs.existsSync(path.join(root, "docs", "screenshots", name)))
    problems.push(`missing documentation screenshot: ${name}`);
if (problems.length) {
  for (const problem of problems) console.error(problem);
  process.exitCode = 1;
} else console.log("Source-only release check passed");
