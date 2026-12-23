"use strict";

const { spawn, spawnSync } = require("node:child_process");

const root = __dirname;

function openBrowser(url) {
  const command = process.platform === "win32" ? "cmd.exe" :
    process.platform === "darwin" ? "open" : "xdg-open";
  const args = process.platform === "win32" ?
    ["/d", "/c", "start", "", url] : [url];
  const child = spawn(command, args, { cwd: root, detached: true,
    stdio: "ignore", windowsHide: true });
  child.on("error", () => console.log("Open the setup link above in your browser."));
  child.unref();
}

function ensureDependencies() {
  try { require("sharp"); return; }
  catch {
    console.log("Installing the Store server's required files. This can take a minute…");
    const command = process.platform === "win32" ? "cmd.exe" : "npm";
    const args = process.platform === "win32" ?
      ["/d", "/s", "/c", "npm.cmd ci --omit=dev"] : ["ci", "--omit=dev"];
    const result = spawnSync(command, args, {
      cwd: root, stdio: "inherit", windowsHide: true });
    if (result.status !== 0)
      throw new Error("Automatic dependency setup failed. Install Node.js 22.13 or newer, check internet access, then run this file again.");
    require("sharp");
  }
}

function main() {
  const [major, minor] = process.versions.node.split(".").map(Number);
  if (major < 22 || major === 22 && minor < 13)
    throw new Error("Native Store needs Node.js 22.13 or newer. Install it from nodejs.org, then run this file again.");
  ensureDependencies();
  const { setupRequired, startSetup } = require("./src/setup");
  const { startConfigured } = require("./src/server");
  if (setupRequired()) {
    startSetup(() => startConfigured(), process.argv.includes("--open") ? openBrowser : null);
  } else startConfigured();
}

if (require.main === module) {
  try { main(); }
  catch (cause) { console.error(cause.message || cause); process.exitCode = 1; }
}

module.exports = { main };
