"use strict";

const crypto = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");

const UUID = /^[a-f0-9]{8}-[a-f0-9]{4}-[1-8][a-f0-9]{3}-[89ab][a-f0-9]{3}-[a-f0-9]{12}$/;
const SECRET = /^kfcd_[A-Za-z0-9_-]{43}$/;
const TOKEN = /^kfcs_[A-Za-z0-9_-]{43}$/;
const POLL_INTERVAL_MS = 5 * 60 * 1000;
const TOKEN_LIFETIME_MS = 180 * 24 * 60 * 60 * 1000;
const ADMIN_SESSION_MS = 12 * 60 * 60 * 1000;

function passwordRecord(password) {
  const salt = crypto.randomBytes(16);
  return { version: 1, salt: salt.toString("base64url"),
    hash: crypto.scryptSync(password, salt, 64).toString("base64url") };
}
function readPasswordRecord(file) {
  if (!fs.existsSync(file)) return null;
  const record = JSON.parse(fs.readFileSync(file, "utf8"));
  if (record.version !== 1 || !/^[A-Za-z0-9_-]{22}$/.test(record.salt) ||
      !/^[A-Za-z0-9_-]{86}$/.test(record.hash))
    throw new Error("Invalid admin password file");
  return record;
}
function passwordMatches(password, record) {
  if (!record || typeof password !== "string" || password.length > 1024) return false;
  const actual = crypto.scryptSync(password, Buffer.from(record.salt, "base64url"), 64);
  return crypto.timingSafeEqual(actual, Buffer.from(record.hash, "base64url"));
}

function hash(value) {
  return crypto.createHash("sha256").update(value).digest("hex");
}
function equalHash(a, b) {
  if (!a || !b || a.length !== b.length) return false;
  return crypto.timingSafeEqual(Buffer.from(a, "hex"), Buffer.from(b, "hex"));
}
function tokenFor(secret, epoch) {
  return "kfcs_" + crypto.createHmac("sha256",
    Buffer.from(secret.slice(5), "base64url"))
    .update(`kfc-native-console-pairing-v1:${epoch}`, "ascii")
    .digest("base64url");
}
function createAuth(state, config) {
  const adminPassword = readPasswordRecord(config.adminCredentialsFile ||
    path.join(config.dataDirectory, "admin-password.json"));
  if (!adminPassword && !config.adminToken)
    throw new Error("Admin password is not set. Run first-time setup on this computer.");
  const adminSessions = new Map();
  const loginAttempts = new Map();
  function permissions(row) {
    const all = new Set(row.permissions || []);
    for (const groupId of row.groups || [])
      for (const permission of state.read().groups[groupId]?.permissions || [])
        all.add(permission);
    return all;
  }
  function start(remoteAddress) {
    const requester = hash(String(remoteAddress || "unknown").slice(0, 128));
    const now = Date.now();
    const recent = Object.values(state.read().consoles).filter(row =>
      row.requester === requester && now - row.createdAt < 15 * 60 * 1000).length;
    if (recent >= 5 || Object.keys(state.read().consoles).length >= 1000)
      throw Object.assign(new Error("Too many console identities"), { status: 429 });
    const consoleId = crypto.randomUUID();
    const consoleSecret = "kfcd_" + crypto.randomBytes(32).toString("base64url");
    state.update(data => {
      data.consoles[consoleId] = { consoleId, secretHash: hash(consoleSecret),
        tokenHash: "", tokenExpiresAt: 0, tokenEpoch: 1, requester,
        createdAt: now, lastSeenAt: now, approved: config.autoApproveConsoles,
        revoked: false, speedLimitMbps: config.defaultSpeedLimitMbps,
        permissions: ["catalog.read", "package.download"], groups: [] };
    });
    return { consoleId, consoleSecret };
  }
  function poll(consoleId, consoleSecret) {
    if (!UUID.test(consoleId || "") || !SECRET.test(consoleSecret || "")) return null;
    const row = state.read().consoles[consoleId];
    if (!row || !equalHash(row.secretHash, hash(consoleSecret))) return null;
    if (row.revoked) return { state: "denied" };
    if (!row.approved || !permissions(row).has("catalog.read"))
      return { state: "pending" };
    const token = tokenFor(consoleSecret, row.tokenEpoch);
    if (Date.now() - row.lastSeenAt > POLL_INTERVAL_MS ||
        row.tokenHash !== hash(token) || row.tokenExpiresAt <= Date.now())
      state.update(data => {
        const current = data.consoles[consoleId];
        current.lastSeenAt = Date.now();
        current.tokenHash = hash(token);
        current.tokenExpiresAt = Date.now() + TOKEN_LIFETIME_MS;
      });
    return { state: "approved", token };
  }
  function authenticate(token, permission) {
    if (!TOKEN.test(token || "")) return null;
    const digest = hash(token);
    const row = Object.values(state.read().consoles).find(item =>
      item.tokenHash && equalHash(item.tokenHash, digest));
    if (!row || !row.approved || row.revoked || row.tokenExpiresAt <= Date.now() ||
        (permission && !permissions(row).has(permission))) return null;
    return row;
  }
  function legacyAdminToken(token) {
    return !!config.adminToken && typeof token === "string" &&
      token.length === config.adminToken.length &&
      crypto.timingSafeEqual(Buffer.from(token), Buffer.from(config.adminToken));
  }
  function admin(token) {
    if (legacyAdminToken(token)) return true;
    const expiry = adminSessions.get(hash(String(token || "")));
    if (!expiry) return false;
    if (expiry <= Date.now()) { adminSessions.delete(hash(token)); return false; }
    return true;
  }
  function adminLogin(password, remoteAddress) {
    const key = hash(String(remoteAddress || "unknown"));
    const now = Date.now();
    const recent = (loginAttempts.get(key) || []).filter(time => now - time < 15 * 60 * 1000);
    if (recent.length >= 10)
      throw Object.assign(new Error("Too many login attempts. Try again in 15 minutes."), { status: 429 });
    if (!passwordMatches(password, adminPassword) && !legacyAdminToken(password)) {
      recent.push(now); loginAttempts.set(key, recent);
      throw Object.assign(new Error("Incorrect admin password"), { status: 401 });
    }
    loginAttempts.delete(key);
    for (const [digest, expiry] of adminSessions)
      if (expiry <= now) adminSessions.delete(digest);
    const token = crypto.randomBytes(32).toString("base64url");
    adminSessions.set(hash(token), now + ADMIN_SESSION_MS);
    return { token, expiresAt: new Date(now + ADMIN_SESSION_MS).toISOString() };
  }
  function updateConsole(id, patch) {
    const existing = state.read().consoles[id];
    if (!existing) return null;
    if (patch.name !== undefined && (typeof patch.name !== "string" ||
        patch.name.trim().length > 80 || /[\x00-\x1f\x7f]/.test(patch.name)))
      throw Object.assign(new Error("Use a console name of up to 80 characters"), { status: 400 });
    if (patch.speedLimitMbps !== undefined &&
        (!Number.isInteger(patch.speedLimitMbps) || patch.speedLimitMbps < 1 ||
         patch.speedLimitMbps > 10000))
      throw Object.assign(new Error("Speed must be 1–10000 Mb/s"), { status: 400 });
    if (patch.approved !== undefined && typeof patch.approved !== "boolean" ||
        patch.revoked !== undefined && typeof patch.revoked !== "boolean")
      throw Object.assign(new Error("Invalid approval state"), { status: 400 });
    if (patch.permissions !== undefined && (!Array.isArray(patch.permissions) ||
        patch.permissions.some(item => !["catalog.read", "package.download"].includes(item))))
      throw Object.assign(new Error("Invalid permissions"), { status: 400 });
    if (patch.groups !== undefined && (!Array.isArray(patch.groups) ||
        patch.groups.length > 20 || patch.groups.some(item =>
          typeof item !== "string" || item.length > 80 ||
          !state.read().groups[item])))
      throw Object.assign(new Error("Invalid groups"), { status: 400 });
    return state.update(data => {
      const row = data.consoles[id];
      if (row.revoked)
        throw Object.assign(new Error("Console is revoked"), { status: 409 });
      if (patch.name !== undefined) row.name = patch.name.trim();
      for (const key of ["approved", "revoked", "speedLimitMbps", "permissions", "groups"])
        if (patch[key] !== undefined) row[key] = patch[key];
      if (patch.approved === false || patch.revoked === true) {
        row.tokenEpoch++;
        row.tokenHash = "";
        row.tokenExpiresAt = 0;
      }
      return publicConsole(row);
    });
  }
  function publicConsole(row) {
    return { consoleId: row.consoleId, name: row.name ?? "", approved: row.approved,
      revoked: row.revoked, speedLimitMbps: row.speedLimitMbps,
      permissions: row.permissions, groups: row.groups,
      effectivePermissions: [...permissions(row)],
      createdAt: new Date(row.createdAt).toISOString(),
      lastSeenAt: new Date(row.lastSeenAt).toISOString() };
  }
  function consoleById(id) {
    const row = state.read().consoles[id];
    return row ? { ...row, permissions: [...permissions(row)] } : null;
  }
  return { start, poll, authenticate, admin, adminLogin, updateConsole,
    consoleById,
    listConsoles: () => Object.values(state.read().consoles).map(publicConsole) };
}

module.exports = { createAuth, hash, tokenFor, passwordRecord, readPasswordRecord };
