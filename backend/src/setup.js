"use strict";

const fs = require("node:fs");
const fsp = require("node:fs/promises");
const http = require("node:http");
const net = require("node:net");
const os = require("node:os");
const path = require("node:path");
const crypto = require("node:crypto");
const { loadConfig } = require("./config");
const { passwordRecord } = require("./auth");
const { walkPkgs } = require("./pkg");

const root = path.resolve(__dirname, "..");
const configFile = () => path.resolve(process.env.NATIVE_STORE_CONFIG ||
  path.join(root, "config.json"));

function existingSettings() {
  const file = configFile();
  if (!fs.existsSync(file)) return {};
  const input = JSON.parse(fs.readFileSync(file, "utf8"));
  if (!input || typeof input !== "object" || Array.isArray(input))
    throw new Error("The existing config.json is invalid");
  return input;
}

function setupRequired() {
  const file = configFile();
  if (!fs.existsSync(file)) return true;
  if (process.env.NATIVE_STORE_ADMIN_TOKEN) return false;
  const input = existingSettings();
  const data = path.resolve(path.dirname(file), input.dataDirectory || "./data");
  return !fs.existsSync(path.join(data, "admin-password.json"));
}

function networkAddresses() {
  const result = [];
  for (const [name, entries] of Object.entries(os.networkInterfaces()))
    for (const entry of entries || []) {
      if (entry.family !== "IPv4" || entry.internal) continue;
      const address = entry.address;
      if (/^10\.|^192\.168\.|^172\.(1[6-9]|2\d|3[01])\./.test(address))
        result.push({ name, address });
    }
  return result;
}

async function inspectDirectory(input, { scanPackages = false } = {}) {
  if (typeof input !== "string" || !input.trim())
    return { path: "", readable: false, message: "Choose a folder." };
  const directory = path.resolve(input.trim());
  try {
    const stat = await fsp.stat(directory);
    if (!stat.isDirectory()) return { path: directory, readable: false,
      message: "This path is a file, not a folder." };
    const names = await fsp.readdir(directory, { withFileTypes: true });
    const result = { path: directory, readable: true,
      pkgFilesHere: names.filter(item => item.isFile() && /\.pkg$/i.test(item.name)).length,
      message: "Folder is readable. The scanner also checks subfolders." };
    if (scanPackages) {
      let count = 0;
      let unreadableDirectories = 0;
      for await (const _file of walkPkgs(directory, 10,
          () => { unreadableDirectories++; })) {
        count++;
        if (count > 1000) break;
      }
      result.pkgFilesTotal = Math.min(count, 1000);
      result.pkgFilesTruncated = count > 1000;
      result.unreadableDirectories = unreadableDirectories;
    }
    return result;
  } catch (cause) {
    return { path: directory, readable: false,
      message: cause.code === "ENOENT" ? "Folder does not exist." :
        cause.code === "EACCES" || cause.code === "EPERM" ?
          "This server cannot read the folder. Check permissions or the network share." :
          "This server cannot open the folder." };
  }
}

async function checkOrigin(origin) {
  try {
    const response = await fetch(new URL("/api/health", origin), {
      signal: AbortSignal.timeout(3000), redirect: "error" });
    const data = await response.json();
    return { reachable: response.ok && data.ok === true,
      message: response.ok && data.ok === true ?
        "The server responds at this address." : "The server did not return a healthy response." };
  } catch {
    return { reachable: false,
      message: "This computer cannot reach the server URL. Check the address, firewall, or proxy." };
  }
}

async function availablePort(port) {
  return new Promise(resolve => {
    const probe = net.createServer();
    probe.once("error", () => resolve(false));
    probe.listen(port, "0.0.0.0", () => probe.close(() => resolve(true)));
  });
}

function privatePeer(req, port) {
  const remote = String(req.socket.remoteAddress || "").replace(/^::ffff:/, "");
  const hosts = new Set(["127.0.0.1", ...networkAddresses().map(item => item.address)]);
  const [host, hostPort] = String(req.headers.host || "").split(":");
  const privateAddress = /^10\.|^127\.|^192\.168\.|^172\.(1[6-9]|2\d|3[01])\./;
  return privateAddress.test(remote) && hosts.has(host) && Number(hostPort) === port;
}

function reply(res, status, value) {
  const bytes = Buffer.from(JSON.stringify(value));
  res.writeHead(status, { "Content-Type": "application/json; charset=utf-8",
    "Content-Length": bytes.length, "Cache-Control": "no-store",
    "X-Content-Type-Options": "nosniff" });
  res.end(bytes);
}

async function readBody(req) {
  if (!String(req.headers["content-type"] || "").startsWith("application/json"))
    throw Object.assign(new Error("Expected JSON"), { status: 415 });
  let length = 0; const chunks = [];
  for await (const chunk of req) {
    length += chunk.length;
    if (length > 64 * 1024)
      throw Object.assign(new Error("Setup request is too large"), { status: 413 });
    chunks.push(chunk);
  }
  let value;
  try { value = JSON.parse(Buffer.concat(chunks).toString("utf8")); }
  catch { throw Object.assign(new Error("Invalid setup form"), { status: 400 }); }
  if (!value || typeof value !== "object" || Array.isArray(value))
    throw Object.assign(new Error("Invalid setup form"), { status: 400 });
  return value;
}

function writePrivate(file, contents) {
  fs.mkdirSync(path.dirname(file), { recursive: true, mode: 0o700 });
  const temporary = `${file}.${process.pid}.${crypto.randomBytes(4).toString("hex")}.tmp`;
  try {
    fs.writeFileSync(temporary, contents, { flag: "wx", mode: 0o600 });
    fs.renameSync(temporary, file);
  } finally {
    if (fs.existsSync(temporary)) fs.rmSync(temporary);
  }
}

function setupPagePath(route, nonce) {
  return route === `/setup/${nonce}` ? "index.html" :
    route === "/setup/setup.js" ? "setup.js" :
    route === "/setup/setup.css" ? "setup.css" : null;
}

function startSetup(onComplete, openBrowser) {
  const nonce = crypto.randomBytes(32).toString("base64url");
  let complete = false, writing = false;
  const server = http.createServer((req, res) => {
    Promise.resolve().then(async () => {
      const port = server.address().port;
      if (!privatePeer(req, port))
        return reply(res, 403, { error: "Open the setup link printed by the server on your private network." });
      const url = new URL(req.url, "http://localhost");
      const route = url.pathname;
      if (complete) return reply(res, 410, { error: "Setup is complete." });
      const file = setupPagePath(route, nonce);
      if (req.method === "GET" && file) {
        const bytes = fs.readFileSync(path.join(root, "setup", file));
        const type = file.endsWith(".js") ? "text/javascript" :
          file.endsWith(".css") ? "text/css" : "text/html";
        res.writeHead(200, { "Content-Type": `${type}; charset=utf-8`,
          "Content-Length": bytes.length, "Cache-Control": "no-store",
          "X-Content-Type-Options": "nosniff", "X-Frame-Options": "DENY",
          "Referrer-Policy": "no-referrer",
          "Content-Security-Policy": "default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; img-src 'self'; base-uri 'none'; form-action 'none'" });
        return res.end(bytes);
      }
      if (req.method === "GET" && route === "/api/setup/status") {
        if (req.headers["x-setup-key"] !== nonce)
          return reply(res, 403, { error: "Use the setup link printed by the server." });
        const current = existingSettings();
        const addresses = networkAddresses();
        const port = current.listen?.port || 4178;
        const roots = process.platform === "win32" ?
          "ABCDEFGHIJKLMNOPQRSTUVWXYZ".split("").map(letter => `${letter}:\\`)
            .filter(drive => fs.existsSync(drive)) : ["/"];
        return reply(res, 200, { addresses, roots,
          settings: { port, publicOrigin: current.publicOrigin ||
              (addresses[0] ? `http://${addresses[0].address}:${port}` : ""),
            packageDirectories: (current.packageDirectories || []).map(row => row.path),
            artworkDirectory: current.artworkDirectories?.[0]?.path || "",
            autoApproveConsoles: current.autoApproveConsoles ?? true,
            defaultSpeedLimitMbps: current.defaultSpeedLimitMbps || 10 },
          homeDirectory: os.homedir(), platform: process.platform });
      }
      if (req.method !== "POST" || !route.startsWith("/api/setup/"))
        return reply(res, 404, { error: "Not found" });
      if (req.headers.origin && req.headers.origin !== `http://${req.headers.host}`)
        return reply(res, 403, { error: "Open the setup link printed by the server." });
      if (req.headers["x-setup-key"] !== nonce)
        return reply(res, 403, { error: "Reload the setup page and try again." });
      if (complete || writing)
        return reply(res, 409, { error: "Setup is already finishing." });
      const input = await readBody(req);
      if (route === "/api/setup/check-directory") {
        if (typeof input.path !== "string" || input.path.length > 4096)
          return reply(res, 400, { error: "Enter a folder path." });
        return reply(res, 200, await inspectDirectory(input.path,
          { scanPackages: input.scanPackages === true }));
      }
      if (route === "/api/setup/list-directories") {
        if (typeof input.path !== "string" || input.path.length > 4096)
          return reply(res, 400, { error: "Enter a folder path." });
        const directory = path.resolve(input.path);
        const entries = (await fsp.readdir(directory, { withFileTypes: true }))
          .filter(item => item.isDirectory()).map(item => item.name)
          .sort((a, b) => a.localeCompare(b)).slice(0, 500);
        return reply(res, 200, { path: directory, parent: path.dirname(directory), entries });
      }
      if (route !== "/api/setup/complete")
        return reply(res, 404, { error: "Not found" });
      writing = true;
      try {
        if (typeof input.password !== "string" || input.password.length < 10 ||
            input.password.length > 256 || input.password !== input.confirmPassword)
          throw Object.assign(new Error("Use a matching admin password of at least 10 characters."), { status: 400 });
        if (!Array.isArray(input.packageDirectories) || !input.packageDirectories.length ||
            input.packageDirectories.length > 32)
          throw Object.assign(new Error("Choose at least one package folder."), { status: 400 });
        const packageDirectories = [];
        for (const [index, item] of input.packageDirectories.entries()) {
          if (typeof item !== "string" || !item.trim() || item.length > 4096)
            throw Object.assign(new Error("Enter a valid package folder."), { status: 400 });
          const inspected = await inspectDirectory(item.trim());
          if (!inspected.readable)
            throw Object.assign(new Error(`Package folder ${index + 1}: ${inspected.message}`), { status: 400 });
          packageDirectories.push({ id: index ? `packages${index + 1}` : "packages",
            path: inspected.path });
        }
        let artworkDirectories = [];
        if (input.artworkDirectory) {
          if (typeof input.artworkDirectory !== "string" || input.artworkDirectory.length > 4096)
            throw Object.assign(new Error("Enter a valid artwork folder."), { status: 400 });
          const inspected = await inspectDirectory(input.artworkDirectory.trim());
          if (!inspected.readable)
            throw Object.assign(new Error(`Artwork folder: ${inspected.message}`), { status: 400 });
          artworkDirectories = [{ id: "artwork", path: inspected.path }];
        }
        const requestedPort = Number(input.port);
        if (!Number.isInteger(requestedPort) || requestedPort < 1024 || requestedPort > 65535)
          throw Object.assign(new Error("Choose a port from 1024 to 65535."), { status: 400 });
        if (!await availablePort(requestedPort))
          throw Object.assign(new Error("That port is already in use. Choose another one."), { status: 409 });
        let requestedOrigin;
        try { requestedOrigin = new URL(String(input.publicOrigin || "")); }
        catch { throw Object.assign(new Error("Enter the server address your PS5 will use."), { status: 400 }); }
        if (requestedOrigin.hostname === "127.0.0.1")
          throw Object.assign(new Error("127.0.0.1 only means this computer. Choose a LAN address for your PS5."), { status: 400 });
        if (networkAddresses().some(item => item.address === requestedOrigin.hostname) &&
            Number(requestedOrigin.port || (requestedOrigin.protocol === "https:" ? 443 : 80)) !== requestedPort)
          throw Object.assign(new Error("The server address port must match the server port above."), { status: 400 });
        const current = existingSettings();
        const candidate = { ...current,
          listen: { host: "0.0.0.0", port: requestedPort },
          publicOrigin: String(input.publicOrigin || "").trim(),
          dataDirectory: current.dataDirectory || "./data",
          catalogFile: current.catalogFile || "./catalog.json",
          packageDirectories, artworkDirectories,
          metadataDirectory: current.metadataDirectory || "./metadata",
          artworkEnrichment: current.artworkEnrichment ?? true,
          campaignArtwork: current.campaignArtwork ?? true,
          scan: current.scan || { enabled: true, intervalSeconds: 10,
            settleSeconds: 15, maxDepth: 10 },
          autoApproveConsoles: input.autoApproveConsoles === true,
          defaultSpeedLimitMbps: Number(input.defaultSpeedLimitMbps) || 10 };
        const destination = configFile();
        const temporary = `${destination}.${process.pid}.setup.tmp`;
        fs.writeFileSync(temporary, JSON.stringify(candidate, null, 2) + "\n",
          { flag: "wx", mode: 0o600 });
        let validated;
        try { validated = loadConfig(temporary); }
        finally { fs.rmSync(temporary, { force: true }); }
        const credentialFile = validated.adminCredentialsFile;
        if (fs.existsSync(credentialFile))
          throw Object.assign(new Error("An admin password already exists. Restart the server."), { status: 409 });
        if (fs.existsSync(destination)) {
          const backup = `${destination}.before-setup-${Date.now()}`;
          fs.copyFileSync(destination, backup, fs.constants.COPYFILE_EXCL);
        }
        writePrivate(destination, JSON.stringify(candidate, null, 2) + "\n");
        writePrivate(credentialFile, JSON.stringify(passwordRecord(input.password)) + "\n");
        complete = true;
        const host = String(req.headers.host).split(":")[0];
        const adminUrl = `http://${host}:${requestedPort}/admin`;
        reply(res, 200, { ok: true, adminUrl, publicOrigin: validated.origin });
        console.log(`Setup complete. Open ${adminUrl}`);
        server.close(() => {
          try { onComplete(); }
          catch (cause) { console.error("Could not start the configured server:", cause); }
        });
      } finally { writing = false; }
    }).catch(cause => {
      const expectedError = Number.isInteger(cause.status) && cause.status < 500;
      if (!res.headersSent) reply(res, expectedError ? cause.status : 500,
        { error: expectedError ? cause.message : "Setup could not finish. Check the terminal." });
      if (!expectedError) console.error("Setup request failed:", cause);
    });
  });
  server.listen(0, "0.0.0.0", () => {
    const port = server.address().port;
    const localUrl = `http://127.0.0.1:${port}/setup/${nonce}`;
    const addresses = networkAddresses();
    console.log("First-time setup is ready. Open this one-time link:");
    for (const entry of addresses)
      console.log(`${entry.name}: http://${entry.address}:${port}/setup/${nonce}`);
    console.log(`On this computer: ${localUrl}`);
    console.log("The setup link closes as soon as your Store is created.");
    if (openBrowser) openBrowser(localUrl);
  });
  return server;
}

module.exports = { startSetup, setupRequired, inspectDirectory, checkOrigin };
