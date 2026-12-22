"use strict";

const crypto = require("node:crypto");

const UUID = /^[a-f0-9]{8}-[a-f0-9]{4}-[1-8][a-f0-9]{3}-[89ab][a-f0-9]{3}-[a-f0-9]{12}$/;
const SECRET = /^kfcd_[A-Za-z0-9_-]{43}$/;
const TOKEN = /^kfcs_[A-Za-z0-9_-]{43}$/;
const POLL_INTERVAL_MS = 5 * 60 * 1000;
const TOKEN_LIFETIME_MS = 180 * 24 * 60 * 60 * 1000;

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
    if (!row.approved || !permissions(row).has("catalog.read") ||
        !permissions(row).has("package.download")) return { state: "pending" };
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
  function admin(token) {
    return typeof token === "string" && token.length === config.adminToken.length &&
      crypto.timingSafeEqual(Buffer.from(token), Buffer.from(config.adminToken));
  }
  function updateConsole(id, patch) {
    const existing = state.read().consoles[id];
    if (!existing) return null;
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
    return { consoleId: row.consoleId, approved: row.approved,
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
  return { start, poll, authenticate, admin, updateConsole,
    consoleById,
    listConsoles: () => Object.values(state.read().consoles).map(publicConsole) };
}

module.exports = { createAuth, hash, tokenFor };
