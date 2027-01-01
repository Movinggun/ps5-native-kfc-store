"use strict";

const net = require("node:net");
const crypto = require("node:crypto");

const FTP_PORT = 2121;
const FTP_TIMEOUT_MS = 5000;
const FTP_TOTAL_TIMEOUT_MS = 18000;
const FILES = [
  { name: "session.txt", path: "/user/data/KfcStoreProbe/session.txt", limit: 256 },
  { name: "support.txt", path: "/user/data/KfcStoreProbe/support.txt", limit: 4096 },
  { name: "visual.txt", path: "/user/data/KfcStoreProbe/visual.txt", limit: 8192 },
  { name: "runtime-family-visual.txt",
    path: "/user/data/KfcStoreProbe/runtime-family-visual.txt", limit: 8192,
    optional: true },
];

const SUPPORT_TEXT = new Set([
  "report_version", "session_marker", "status", "unsupported_reason", "failure_stage",
  "firmware_version", "system_manifest_version", "ota_manifest_version",
  "active_hbc_sha256", "installed_system_bundle_sha256",
  "installed_ota_bundle_sha256",
  "observation_reason", "active_capture_status",
  "installed_system_hbc_sha256", "installed_ota_hbc_sha256",
]);
const SUPPORT_NUMBERS = new Set([
  "failure_status", "loader_entry_id", "loader_module_count",
  "loader_candidate_count", "cached_module_count", "legacy_candidate_count",
  "legacy_candidate_module", "delivery_candidate_count",
  "delivery_candidate_module", "capability_flags", "capability_scans",
  "capability_errors", "profile_status", "legacy_bgs_calls",
  "experience_calls", "experience_resolved", "experience_rejected",
  "overlay_applied", "catalog_ready", "store_script_received_catalog",
  "overlay_install_eval_ok",
  "visual_status_received", "visual_status_samples", "fetch_overlay_hooks",
  "fetch_synthetic_replies", "bgs_shim_status_received",
  "bundle_support_status_received", "bgs_shim_state",
  "shellui_pid", "shellui_generation", "runscript_total",
  "runscript_exact_store", "runscript_title_variant", "runscript_other",
  "runscript_invalid", "loader_state", "owner_candidate_count",
  "owner_candidate_module", "client_candidate_count",
  "client_candidate_module", "facade_candidate_count",
  "facade_candidate_module", "console_bridge_available",
  "discovery_state", "factory_candidate_count",
  "profile_factory_candidate_count", "experience_factory_candidate_count",
  "profile_factory_module", "experience_factory_module", "factory_evidence",
  "relationship_flags", "client_relation_match_count",
  "client_relation_module", "delivery_relation_match_count",
  "delivery_relation_module",
]);
const VISUAL_TEXT = new Set(["snapshot"]);
const SESSION_TEXT = new Set(["session_version", "session_marker"]);
const VISUAL_NUMBERS = new Set([
  "snapshot_bytes", "store_seen", "pre_fetch_check", "pre_promise_check",
  "pre_response_check", "post_owns_fetch", "post_timeout", "post_console",
  "pre_canary_fetch_calls", "pre_canary_ems_requests",
  "pre_canary_synthetic_ems", "canary_eval_code", "stage_count",
  "pre_stages_applied", "pre_adapter_code", "pre_stage_code",
  "post_stages_applied", "post_adapter_code", "post_stage_code",
  "status_bridge", "status_timer_eval", "status_received", "status_samples",
  "status_overlay_attempts", "status_overlay_hooks", "status_fallbacks",
  "status_synthetic_replies", "adapter_eval", "full_overlay_eval",
  "full_active_immediate", "live_fetch_result", "live_load_result",
]);
const RUNTIME_TEXT = new Set(["route"]);
// Only bounded, numeric stage and action fields from the native runtime-family
// report are exported. Never include arbitrary console text or backend URLs.
const RUNTIME_NUMBERS = new Set([
  "pid", "generation", "prelude_stage", "store_preludes", "last_eval_code",
  "projection_stages_expected", "projection_stages_applied",
  "projection_eval_ms", "module_eval_ms", "pre_original_ms",
  "original_bundle_ms", "post_original_ms", "total_prelude_ms",
  "route_back_count", "route_back_kind", "route_back_callback_ms",
  "route_back_first_view_ms", "route_back_first_scene_ms",
  "route_max_view_ms", "route_max_scene_ms", "route_timing_samples",
  "preflight_bundle_present", "preflight_projection_present",
  "preflight_projection_stages", "preflight_category_length",
  "preflight_wait_ms", "preflight_projection_age_ms",
  "console_bridge_available", "status_samples", "action_status_samples",
  "install_js_status_samples", "native_handoff_samples",
  "public_listener_active", "public_account_signed_in",
  "public_listener_served", "public_listener_rejected", "public_js_polls",
  "public_js_accepted", "public_js_rejected", "public_js_refresh",
  "public_js_errors", "install_enabled", "native_actions_enabled",
  "install_module_eval", "install_nonce_eval", "install_scene_latch",
  "install_helper_key_ready", "install_activation_attempts",
  "install_activation_outcome", "install_bridge_epoch_present",
  "search_module_eval", "search_arm_eval", "search_enable_eval",
  "search_press_markers", "search_ime_open", "search_mailbox_published",
  "search_mailbox_served", "search_query_submitted", "search_mailbox_errors",
  "bootstrap_state", "bootstrap_reason", "family", "entry_id",
  "module_count", "loader_calls", "handoffs", "bgs_state", "bgs_calls",
  "bgs_cold_seeds", "first_view_handoffs", "first_view_declines",
  "bgs_errors", "cold_stage", "cold_attempts", "cold_seeds",
  "cold_declines", "cold_first_view_pending", "native_state",
  "native_delivery_armed",
  "companion_state", "companion_reason", "companion_roles_mask",
  "bgs_reason", "bgs_seed_gate_reason", "cold_reason", "cold_errors",
  "adapter_installed", "adapter_owns_fetch", "full_overlay_installed",
  "full_overlay_active", "bgs_nav_calls", "bgs_nav_items",
  "bgs_nav_errors", "bgs_view_calls", "bgs_view_children",
  "bgs_view_errors", "manager_found", "manager_nav_calls",
  "manager_nav_roots", "manager_nav_errors", "manager_scene_calls",
  "manager_scene_children", "manager_scene_errors", "category_calls",
  "category_products", "category_errors", "full_overlay_mode",
  "install_navigation_mask", "install_arm_polls",
  "search_handler_calls", "search_bridge_calls",
  "search_bridge_accepted", "search_bridge_rejected",
  "search_utility_attempts", "search_utility_opened", "search_delegated",
  "cart_handler_calls", "cart_utility_attempts", "cart_utility_opened",
  "cart_delegated", "utility_navigation_attempts",
  "utility_navigation_returned", "utility_navigation_rejected",
  "search_ready", "search_js_presses", "search_js_rejected",
  "search_js_errors", "search_js_submissions",
  "late_ambiguous_roles_mask", "late_lazy_factories",
  "late_lazy_factory_calls", "search_back_handled", "search_back_refused",
  "install_js_navigation_mask", "install_js_arm_polls",
  "install_js_arm_accepted", "install_js_arm_rejected",
  "install_js_status_polls", "install_js_status_accepted",
  "install_js_status_rejected", "install_js_status_errors",
  "install_js_native_state", "install_js_native_fresh",
  "install_js_mounted_detail", "install_js_refreshes",
  "install_js_remounts", "install_js_intents_emitted",
  "native_action_attempt", "native_action_stage",
  "native_action_reason", "native_action_ready",
  "native_optional_attach_attempts", "native_optional_attach_ready",
  "native_cache_notify_attempts", "native_cache_notify_ready",
  "native_install_attached", "install_js_status_timeouts",
]);

function validPrivateIPv4(value) {
  if (typeof value !== "string" || !/^(?:0|[1-9][0-9]{0,2})(?:\.(?:0|[1-9][0-9]{0,2})){3}$/.test(value))
    return false;
  const octets = value.split(".").map(Number);
  if (octets.some(octet => octet > 255) || octets[3] === 0 || octets[3] === 255)
    return false;
  return octets[0] === 10 ||
    (octets[0] === 172 && octets[1] >= 16 && octets[1] <= 31) ||
    (octets[0] === 192 && octets[1] === 168);
}

function withTimeout(promise, ms = FTP_TIMEOUT_MS) {
  let timer;
  return Promise.race([
    promise,
    new Promise((_, reject) => {
      timer = setTimeout(() => reject(new Error("FTP timeout")), ms);
    }),
  ]).finally(() => clearTimeout(timer));
}

async function connect(ip, port) {
  const socket = net.createConnection({ host: ip, port });
  try {
    await withTimeout(new Promise((resolve, reject) => {
      socket.once("connect", resolve);
      socket.once("error", reject);
    }));
    return socket;
  } catch (cause) {
    socket.destroy();
    throw cause;
  }
}

class FtpControl {
  constructor(socket) {
    this.socket = socket;
    this.partial = "";
    this.lines = [];
    this.waiters = [];
    this.failure = null;
    socket.setEncoding("utf8");
    socket.on("data", chunk => {
      this.partial += chunk;
      if (this.partial.length > 16384) return this.fail(new Error("FTP reply too long"));
      let end;
      while ((end = this.partial.indexOf("\n")) >= 0) {
        const line = this.partial.slice(0, end).replace(/\r$/, "");
        this.partial = this.partial.slice(end + 1);
        if (line.length > 2048) return this.fail(new Error("FTP reply too long"));
        const waiter = this.waiters.shift();
        if (waiter) waiter.resolve(line);
        else this.lines.push(line);
        if (this.lines.length > 64) return this.fail(new Error("Too many FTP replies"));
      }
    });
    socket.on("error", cause => this.fail(cause));
    socket.on("close", () => this.fail(new Error("FTP connection closed")));
  }

  fail(cause) {
    if (this.failure) return;
    this.failure = cause;
    this.socket.destroy();
    for (const waiter of this.waiters.splice(0)) waiter.reject(cause);
  }

  line() {
    if (this.lines.length) return Promise.resolve(this.lines.shift());
    if (this.failure) return Promise.reject(this.failure);
    return withTimeout(new Promise((resolve, reject) => this.waiters.push({ resolve, reject })));
  }

  async reply() {
    const first = await this.line();
    const match = /^(\d{3})([ -])/.exec(first);
    if (!match) throw new Error("Invalid FTP reply");
    if (match[2] === "-") {
      let found = false;
      for (let count = 0; count < 64; count++) {
        if ((await this.line()).startsWith(`${match[1]} `)) {
          found = true;
          break;
        }
      }
      if (!found) throw new Error("FTP reply too long");
    }
    return { code: Number(match[1]), message: first };
  }

  async command(command) {
    if (!this.socket.write(`${command}\r\n`)) await withTimeout(new Promise(
      resolve => this.socket.once("drain", resolve)));
    return this.reply();
  }
}

function readLimited(socket, limit) {
  return withTimeout(new Promise((resolve, reject) => {
    const chunks = [];
    let size = 0;
    socket.on("data", chunk => {
      size += chunk.length;
      if (size > limit) {
        socket.destroy();
        reject(new Error("FTP file too large"));
      } else chunks.push(chunk);
    });
    socket.once("end", () => resolve(Buffer.concat(chunks)));
    socket.once("error", reject);
    socket.once("close", () => {
      if (!socket.readableEnded) reject(new Error("FTP data connection closed"));
    });
  })).finally(() => socket.destroy());
}

async function retrieve(control, ip, file) {
  const passive = await control.command("PASV");
  if (passive.code !== 227) throw new Error("FTP passive mode unavailable");
  const tuple = /\((\d{1,3}),(\d{1,3}),(\d{1,3}),(\d{1,3}),(\d{1,3}),(\d{1,3})\)/.exec(passive.message);
  if (!tuple) throw new Error("Invalid FTP passive reply");
  const numbers = tuple.slice(1).map(Number);
  if (numbers.some(number => number > 255)) throw new Error("Invalid FTP passive reply");
  const dataPort = numbers[4] * 256 + numbers[5];
  if (dataPort < 1024) throw new Error("Invalid FTP passive port");
  // Ignore the server-provided address. Data may only come from the chosen PS5.
  const dataSocket = await connect(ip, dataPort);
  const data = readLimited(dataSocket, file.limit);
  data.catch(() => {});
  try {
    const preliminary = await control.command(`RETR ${file.path}`);
    if (preliminary.code === 550) return { status: "missing" };
    if (preliminary.code !== 125 && preliminary.code !== 150)
      throw new Error("FTP retrieval rejected");
    const bytes = await data;
    const complete = await control.reply();
    if (complete.code !== 226 && complete.code !== 250)
      throw new Error("FTP retrieval incomplete");
    return { status: "ok", bytes };
  } finally {
    dataSocket.destroy();
  }
}

async function collectFtpFiles(ip, port = FTP_PORT) {
  let socket;
  let deadline;
  const files = {};
  let status = "ok";
  try {
    socket = await connect(ip, port);
    deadline = setTimeout(() => socket.destroy(new Error("FTP collection timeout")),
      FTP_TOTAL_TIMEOUT_MS);
    const control = new FtpControl(socket);
    if ((await control.reply()).code !== 220) throw new Error("FTP welcome failed");
    const user = await control.command("USER anonymous");
    if (user.code === 331) {
      if ((await control.command("PASS anonymous@localhost")).code !== 230)
        throw new Error("FTP login failed");
    } else if (user.code !== 230) throw new Error("FTP login failed");
    if ((await control.command("TYPE I")).code !== 200)
      throw new Error("FTP binary mode failed");
    for (const file of FILES) files[file.name] = await retrieve(control, ip, file);
  } catch {
    status = "unavailable";
  } finally {
    if (deadline) clearTimeout(deadline);
    if (socket) socket.destroy();
  }
  for (const file of FILES)
    if (!files[file.name]) files[file.name] = { status: "unavailable" };
  return { status, files };
}

function sanitizeLines(bytes, textKeys, numberKeys) {
  const fields = {};
  const source = bytes.toString("utf8");
  for (const line of source.split(/\r?\n/)) {
    const match = /^([a-z][a-z0-9_]*)=(.{0,128})$/.exec(line);
    if (!match || Object.hasOwn(fields, match[1])) continue;
    const [, key, value] = match;
    if (numberKeys.has(key) && /^(?:unknown|-?[0-9]{1,20})$/.test(value))
      fields[key] = value;
    else if (textKeys.has(key) && safeTextValue(key, value))
      fields[key] = value;
  }
  return fields;
}

function safeTextValue(key, value) {
  if (key === "report_version") return /^[0-9]{1,2}$/.test(value);
  if (key === "session_version") return value === "1";
  if (key === "session_marker") return /^[a-f0-9]{32}$/.test(value);
  if (key === "status") return ["unsupported", "render_unverified",
    "ready", "not_observed"].includes(value);
  if (key === "observation_reason") return ["awaiting_store_prelude",
    "no_store_prelude", "none"].includes(value);
  if (key === "active_capture_status") return ["not_observed",
    "unavailable_ijsbundle", "unavailable_byte_array",
    "validated_byte_array", "unknown"].includes(value);
  if (key === "route") return value === "runtime_family_visual_candidate";
  if (key === "failure_stage") return ["preflight", "bundle", "loader", "module",
    "delivery", "experience", "overlay", "action", "unknown"].includes(value);
  if (key === "unsupported_reason") return ["firmware_unrecognized",
    "diagnostic_only", "active_bundle_unverified",
    "loader_not_seen", "loader_shape_changed", "loader_ambiguous",
    "delivery_method_missing", "delivery_method_ambiguous",
    "experience_shape_changed", "overlay_not_applied",
    "action_path_unverified", "store_sign_in_gate",
    "capability_scan_failed", "unknown"].includes(value);
  if (key.endsWith("_sha256")) return value === "unknown" || /^[a-f0-9]{64}$/.test(value);
  if (key === "firmware_version")
    return value === "unknown" || /^[0-9]{1,2}\.[0-9]{1,2}$/.test(value);
  if (key.endsWith("_manifest_version"))
    return value === "unknown" ||
      /^[0-9]{1,3}(?:\.[0-9]{1,4}){0,2}(?:\+[0-9]{1,8})?$/.test(value);
  if (key === "snapshot") return ["ready", "directory_unavailable",
    "file_unavailable", "invalid_file", "hash_mismatch", "unsafe_shape",
    "resident_unavailable", "unknown"].includes(value);
  return false;
}

function crc32(bytes) {
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit++)
      crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function zipStored(entries) {
  const local = [];
  const central = [];
  let offset = 0;
  for (const [name, content] of entries) {
    const nameBytes = Buffer.from(name, "ascii");
    const bytes = Buffer.isBuffer(content) ? content : Buffer.from(content, "utf8");
    const checksum = crc32(bytes);
    const header = Buffer.alloc(30);
    header.writeUInt32LE(0x04034b50, 0);
    header.writeUInt16LE(20, 4);
    header.writeUInt16LE(33, 12);
    header.writeUInt32LE(checksum, 14);
    header.writeUInt32LE(bytes.length, 18);
    header.writeUInt32LE(bytes.length, 22);
    header.writeUInt16LE(nameBytes.length, 26);
    local.push(header, nameBytes, bytes);

    const directory = Buffer.alloc(46);
    directory.writeUInt32LE(0x02014b50, 0);
    directory.writeUInt16LE(20, 4);
    directory.writeUInt16LE(20, 6);
    directory.writeUInt16LE(33, 14);
    directory.writeUInt32LE(checksum, 16);
    directory.writeUInt32LE(bytes.length, 20);
    directory.writeUInt32LE(bytes.length, 24);
    directory.writeUInt16LE(nameBytes.length, 28);
    directory.writeUInt32LE(offset, 42);
    central.push(directory, nameBytes);
    offset += header.length + nameBytes.length + bytes.length;
  }
  const directoryBytes = Buffer.concat(central);
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(entries.length, 8);
  end.writeUInt16LE(entries.length, 10);
  end.writeUInt32LE(directoryBytes.length, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...local, directoryBytes, end]);
}

// These cumulative UI observations cannot establish a current authorization,
// a submitted job or its outcome. Missing counters must never imply zero.
function summarizeInstallAvailability(runtime) {
  const flag = value => value === "1" ? true : value === "0" ? false : null;
  const observed = value => /^\d+$/.test(value) ? /[1-9]/.test(value) : null;
  const signedIn = flag(runtime.public_account_signed_in);
  const installEnabled = flag(runtime.install_enabled);
  const polled = observed(runtime.install_js_arm_polls);
  const confirmed = observed(runtime.install_js_arm_accepted);
  const intentObserved = observed(runtime.install_js_intents_emitted);
  const readiness = confirmed === true ? "confirmation_observed" :
    polled === true && confirmed === false ? "check_without_confirmation" : "unknown";
  const hasEvidence = [signedIn, installEnabled, polled, confirmed, intentObserved]
    .some(value => value !== null);
  return { freshness: hasEvidence ? "unverified" : "unknown",
    signedIn, installEnabled, readiness, intentObserved };
}

function buildSafeArchive(ftp, backend) {
  const sessionFile = ftp.files["session.txt"] || { status: "missing" };
  const supportFile = ftp.files["support.txt"];
  const visualFile = ftp.files["visual.txt"];
  const runtimeFile = ftp.files["runtime-family-visual.txt"] ||
    { status: "missing" };
  const session = sessionFile.status === "ok" ?
    sanitizeLines(sessionFile.bytes, SESSION_TEXT, new Set()) : {};
  const observedSupport = supportFile.status === "ok" ?
    sanitizeLines(supportFile.bytes, SUPPORT_TEXT, SUPPORT_NUMBERS) : {};
  const observedVisual = visualFile.status === "ok" ?
    sanitizeLines(visualFile.bytes, VISUAL_TEXT, VISUAL_NUMBERS) : {};
  const observedRuntime = runtimeFile.status === "ok" ?
    sanitizeLines(runtimeFile.bytes, RUNTIME_TEXT, RUNTIME_NUMBERS) : {};
  const sessionConsistency = session.session_marker &&
    observedSupport.session_marker ?
    session.session_marker === observedSupport.session_marker ?
      "matched" : "mismatch" : "unverified";
  // A report from an earlier ShellUI run must not be presented as current.
  const support = sessionConsistency === "mismatch" ? {} : observedSupport;
  const visual = sessionConsistency === "mismatch" ? {} : observedVisual;
  const runtimeFamily = sessionConsistency === "mismatch" ? {} : observedRuntime;
  const report = {
    formatVersion: 1,
    generatedAt: new Date().toISOString(),
    backend: {
      version: String(backend.version || "unknown").slice(0, 40),
      games: backend.games,
      packages: backend.packages,
      catalogRevision: backend.catalogRevision,
    },
    ftp: {
      port: FTP_PORT,
      status: ftp.status,
      session: sessionFile.status,
      support: supportFile.status,
      visual: visualFile.status,
      runtimeFamily: runtimeFile.status,
    },
    sessionConsistency,
    // visual.txt has no session marker, even when support.txt does.
    visualFreshness: visualFile.status === "ok" ? "unverified" : "missing",
    runtimeFamilyFreshness: runtimeFile.status === "ok" ? "unverified" : "missing",
    session,
    support,
    visual,
    runtimeFamily,
    installAvailability: summarizeInstallAvailability(runtimeFamily),
  };
  const text = fields => Object.entries(fields).map(([key, value]) =>
    `${key}=${value}\n`).join("");
  const entries = [
    ["report.json", JSON.stringify(report, null, 2) + "\n"],
    ["README.txt", "Native Store compatibility report\n" +
      "This archive contains validated status fields only. It contains no Store bundle or package files.\n" +
      "A matched session marker links support.txt to the current session.txt; it does not prove that Store pixels rendered.\n" +
      "visual.txt has no session marker; its freshness remains unverified even when support.txt matches.\n" +
      "runtime-family-visual.txt also has no session marker; treat it as unverified.\n" +
      "In report.json, installAvailability summarizes unverified Store activity. Null means unknown.\n" +
      "Readiness and intent counters can include earlier actions. They cannot confirm download permission, a queued job or an install.\n" +
      "On a marker mismatch, older support/visual fields are isolated as stale or unverified.\n" +
      "If FTP is unavailable, start FTP on the PS5 and collect the report again.\n"],
  ];
  if (sessionFile.status === "ok") entries.push(["session.txt", text(session)]);
  if (supportFile.status === "ok") entries.push([
    sessionConsistency === "mismatch" ? "stale-support.txt" : "support.txt",
    text(observedSupport)]);
  if (visualFile.status === "ok") entries.push([
    sessionConsistency === "mismatch" ? "unverified-visual.txt" : "visual.txt",
    text(observedVisual)]);
  if (runtimeFile.status === "ok") entries.push([
    sessionConsistency === "mismatch" ? "unverified-runtime-family-visual.txt" :
      "runtime-family-visual.txt", text(observedRuntime)]);
  const checksums = entries.map(([name, content]) =>
    `${crypto.createHash("sha256").update(content).digest("hex")}  ${name}\n`).join("");
  entries.push(["SHA256SUMS.txt", checksums]);
  return zipStored(entries);
}

function reportAvailability(ftp) {
  let sessionMatched = false;
  if (ftp.files["session.txt"]?.status === "ok" &&
      ftp.files["support.txt"]?.status === "ok") {
    const session = sanitizeLines(ftp.files["session.txt"].bytes,
      SESSION_TEXT, new Set());
    const support = sanitizeLines(ftp.files["support.txt"].bytes,
      SUPPORT_TEXT, SUPPORT_NUMBERS);
    if (session.session_marker && support.session_marker &&
        session.session_marker !== support.session_marker)
      return "session-mismatch";
    sessionMatched = !!session.session_marker &&
      session.session_marker === support.session_marker;
  }
  const results = FILES.filter(file => !file.optional).map(file =>
    ftp.files[file.name]?.status || "missing");
  const anyFilePresent = FILES.some(file =>
    ftp.files[file.name]?.status === "ok");
  return results.every(status => status === "ok") ?
    sessionMatched ? "complete" : "session-unverified" :
    anyFilePresent ? "partial" :
    ftp.status === "unavailable" ? "ftp-unavailable" : "no-files";
}

async function createCompatibilityReport(ip, backend) {
  if (!validPrivateIPv4(ip))
    throw Object.assign(new Error("Enter a private PS5 IPv4 address"), { status: 400 });
  const ftp = await collectFtpFiles(ip);
  return { archive: buildSafeArchive(ftp, backend),
    availability: reportAvailability(ftp) };
}

module.exports = { validPrivateIPv4, collectFtpFiles, buildSafeArchive,
  reportAvailability, createCompatibilityReport };
