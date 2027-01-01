"use strict";

const fs = require("node:fs");
const http = require("node:http");
const net = require("node:net");
const os = require("node:os");
const path = require("node:path");
const crypto = require("node:crypto");
const { parseConfig } = require("./config");
const { passwordRecord } = require("./auth");
const { filesystemRoots, listSubdirectories, inspectDirectory, validateSources,
  validateManualFolders } = require("./source-folders");
const { createCatalog } = require("./catalog");

const root = path.resolve(__dirname, "..");
const DEFAULT_SPEED_MBPS = 10_000;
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
        const packageDirectories = (current.packageDirectories || []).map(row =>
          path.resolve(path.dirname(configFile()), row.path));
        return reply(res, 200, { addresses, roots: filesystemRoots(packageDirectories),
          settings: { port, publicOrigin: current.publicOrigin ||
              (addresses[0] ? `http://${addresses[0].address}:${port}` : ""),
            packageDirectories,
            artworkDirectory: current.artworkDirectories?.[0]?.path ?
              path.resolve(path.dirname(configFile()), current.artworkDirectories[0].path) : "",
            autoApproveConsoles: current.autoApproveConsoles ?? true,
            defaultSpeedLimitMbps: current.defaultSpeedLimitMbps ?? DEFAULT_SPEED_MBPS },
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
      if (complete || writing)
        return reply(res, 409, { error: "Setup is already finishing." });
      if (route === "/api/setup/check-directory") {
        if (typeof input.path !== "string" || input.path.length > 4096)
          return reply(res, 400, { error: "Enter a folder path." });
        return reply(res, 200, await inspectDirectory(input.path,
          { scanPackages: input.scanPackages === true }));
      }
      if (route === "/api/setup/list-directories")
        return reply(res, 200, await listSubdirectories(input.path));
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
        const current = existingSettings();
        const previous = new Map((current.packageDirectories || []).map(row =>
          [row.id, path.resolve(path.dirname(configFile()), row.path)]));
        const { entries: packageDirectories } = await validateSources(
          input.packageDirectories.map((item, index) => {
            const matching = typeof item === "string" && [...previous].find(([, dir]) =>
              dir === path.resolve(item.trim()));
            return { id: matching?.[0] || (previous.size ? "" :
              index ? `packages${index + 1}` : "packages"), path: item };
          }), previous.keys());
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
          defaultSpeedLimitMbps: Number(input.defaultSpeedLimitMbps ?? DEFAULT_SPEED_MBPS) };
        const destination = configFile();
        const validated = parseConfig(candidate, destination);
        if (!validated.scan.enabled) {
          const { manifest } = createCatalog(validated).load();
          await validateManualFolders(manifest, validated.packageDirectories, previous);
        }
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
