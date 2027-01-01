"use strict";

const fs = require("node:fs");
const path = require("node:path");

const ID = /^[a-z][a-z0-9_-]{0,39}$/;

function configError(message) { throw new Error(`Configuration: ${message}`); }

function privateIpv4(hostname) {
  const parts = hostname.split(".").map(Number);
  if (parts.length !== 4 || parts.some(value =>
      !Number.isInteger(value) || value < 0 || value > 255)) return false;
  return parts[0] === 10 || parts[0] === 127 ||
    (parts[0] === 192 && parts[1] === 168) ||
    (parts[0] === 172 && parts[1] >= 16 && parts[1] <= 31);
}

function directoryMap(value, label, base, minimum = 1) {
  if (!Array.isArray(value) || value.length < minimum || value.length > 32)
    configError(`${label} must contain ${minimum}–32 named directories`);
  const result = new Map();
  for (const item of value) {
    if (!item || typeof item.id !== "string" || !ID.test(item.id) || typeof item.path !== "string" ||
        !item.path.trim() || result.has(item.id)) configError(`invalid ${label} entry`);
    result.set(item.id, path.resolve(base, item.path));
  }
  return result;
}

function scanConfig(value) {
  if (value === undefined) value = {};
  if (!value || typeof value !== "object" || Array.isArray(value))
    configError("scan must be an object");
  const scan = {
    enabled: value.enabled ?? true,
    intervalSeconds: value.intervalSeconds ?? 30,
    settleSeconds: value.settleSeconds ?? 60,
    maxDepth: value.maxDepth ?? 10
  };
  if (typeof scan.enabled !== "boolean") configError("scan.enabled must be a boolean");
  if (!Number.isInteger(scan.intervalSeconds) || scan.intervalSeconds < 1 ||
      scan.intervalSeconds > 3600)
    configError("scan.intervalSeconds must be 1–3600");
  if (!Number.isInteger(scan.settleSeconds) || scan.settleSeconds < 0 ||
      scan.settleSeconds > 86400)
    configError("scan.settleSeconds must be 0–86400");
  if (!Number.isInteger(scan.maxDepth) || scan.maxDepth < 0 ||
      scan.maxDepth > 32)
    configError("scan.maxDepth must be 0–32");
  return scan;
}

function loadConfig(file = process.env.NATIVE_STORE_CONFIG ||
    path.resolve(__dirname, "../config.json")) {
  const absolute = path.resolve(file);
  return parseConfig(JSON.parse(fs.readFileSync(absolute, "utf8")), absolute);
}

function parseConfig(input, absolute) {
  const base = path.dirname(absolute);
  if (!input || typeof input !== "object" || Array.isArray(input)) configError("expected an object");
  const host = input.listen?.host;
  const port = input.listen?.port;
  if (typeof host !== "string" || !host || !Number.isInteger(port) ||
      port < 1 || port > 65535) configError("listen.host and listen.port are required");
  let origin;
  try { origin = new URL(input.publicOrigin); }
  catch { configError("publicOrigin must be an HTTP(S) origin"); }
  if (!["http:", "https:"].includes(origin.protocol) || origin.username ||
      origin.password || origin.pathname !== "/" || origin.search || origin.hash)
    configError("publicOrigin must be an HTTP(S) origin without credentials or path");
  if (origin.protocol === "http:" && !privateIpv4(origin.hostname))
    configError("HTTP publicOrigin must use a private or loopback IPv4 address");
  if (typeof input.dataDirectory !== "string" || !input.dataDirectory ||
      typeof input.catalogFile !== "string" || !input.catalogFile)
    configError("dataDirectory and catalogFile are required");
  const speed = input.defaultSpeedLimitMbps;
  if (!Number.isInteger(speed) || speed < 1 || speed > 10000)
    configError("defaultSpeedLimitMbps must be 1–10000");
  if (typeof input.autoApproveConsoles !== "boolean")
    configError("autoApproveConsoles must be a boolean");
  const adminToken = process.env.NATIVE_STORE_ADMIN_TOKEN || "";
  if (adminToken && !/^[A-Za-z0-9_-]{32,256}$/.test(adminToken))
    configError("NATIVE_STORE_ADMIN_TOKEN must be 32–256 random URL-safe characters");
  const dataDirectory = path.resolve(base, input.dataDirectory);
  const generatedArtworkDirectory = path.join(dataDirectory, "artwork");
  const artworkDirectories = directoryMap(input.artworkDirectories ?? [],
    "artworkDirectories", base, 0);
  if (artworkDirectories.has("scanned") || artworkDirectories.has("metadata"))
    configError("artworkDirectories IDs scanned and metadata are reserved");
  artworkDirectories.set("scanned", generatedArtworkDirectory);
  let metadataDirectory = null;
  if (input.metadataDirectory !== undefined && input.metadataDirectory !== null) {
    if (typeof input.metadataDirectory !== "string" || !input.metadataDirectory.trim())
      configError("metadataDirectory must be a non-empty path");
    metadataDirectory = path.resolve(base, input.metadataDirectory);
    artworkDirectories.set("metadata", metadataDirectory);
  }
  const artworkEnrichment = input.artworkEnrichment ?? true;
  if (typeof artworkEnrichment !== "boolean")
    configError("artworkEnrichment must be a boolean");
  const campaignArtwork = input.campaignArtwork ?? true;
  if (typeof campaignArtwork !== "boolean")
    configError("campaignArtwork must be a boolean");
  return {
    configFile: absolute, host, port, origin: origin.origin, adminToken,
    dataDirectory,
    adminCredentialsFile: path.join(dataDirectory, "admin-password.json"),
    catalogFile: path.resolve(base, input.catalogFile),
    packageDirectories: directoryMap(input.packageDirectories, "packageDirectories", base),
    artworkDirectories, generatedArtworkDirectory, metadataDirectory,
    artworkEnrichment, enrichedArtworkDirectory: path.join(dataDirectory, "artwork-enrichment"),
    campaignArtwork, campaignArtworkDirectory: path.join(dataDirectory, "campaign-art"),
    scan: scanConfig(input.scan),
    autoApproveConsoles: input.autoApproveConsoles,
    defaultSpeedLimitMbps: speed
  };
}

module.exports = { loadConfig, parseConfig, ID };
