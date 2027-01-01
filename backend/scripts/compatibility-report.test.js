"use strict";

const assert = require("node:assert/strict");
const net = require("node:net");
const { test } = require("node:test");
const { validPrivateIPv4, collectFtpFiles, buildSafeArchive,
  reportAvailability, createCompatibilityReport } = require("../src/compatibility-report");
const ip = (...parts) => parts.join(".");
const sessionMarker = "0123456789abcdef0123456789abcdef";

async function listen(server) {
  await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
  return server.address().port;
}

async function mockFtp(files) {
  const paths = [];
  const passiveServers = new Set();
  const server = net.createServer(control => {
    let partial = "";
    let passive = null;
    let dataConnection = null;
    let waitingDataSocket = null;
    control.write("220 Mock FTP ready\r\n");
    control.on("data", chunk => {
      partial += chunk.toString("utf8");
      let end;
      while ((end = partial.indexOf("\n")) >= 0) {
        const command = partial.slice(0, end).replace(/\r$/, "");
        partial = partial.slice(end + 1);
        void (async () => {
          if (command === "USER anonymous") return control.write("331 Password required\r\n");
          if (command === "PASS anonymous@localhost") return control.write("230 Logged in\r\n");
          if (command === "TYPE I") return control.write("200 Binary mode\r\n");
          if (command === "PASV") {
            passive = net.createServer(socket => {
              if (dataConnection) dataConnection(socket);
              else waitingDataSocket = socket;
            });
            passiveServers.add(passive);
            const port = await listen(passive);
            const p1 = Math.floor(port / 256);
            const p2 = port % 256;
            // The collector must ignore this address and use the chosen PS5 IP.
            control.write(`227 Entering Passive Mode (203,0,113,77,${p1},${p2})\r\n`);
            return;
          }
          if (command.startsWith("RETR ")) {
            const filename = command.slice(5);
            paths.push(filename);
            const socket = waitingDataSocket || await new Promise(resolve => {
              dataConnection = resolve;
            });
            waitingDataSocket = null;
            dataConnection = null;
            if (!Object.hasOwn(files, filename)) {
              control.write("550 File unavailable\r\n");
              socket.destroy();
            } else {
              control.write("150 Opening data\r\n");
              socket.end(files[filename]);
              socket.on("close", () => control.write("226 Transfer complete\r\n"));
            }
            passive.close();
            passiveServers.delete(passive);
          }
        })().catch(() => control.destroy());
      }
    });
  });
  const port = await listen(server);
  return {
    port, paths,
    async close() {
      for (const passive of passiveServers) passive.close();
      await new Promise(resolve => server.close(resolve));
    },
  };
}

function zipEntries(archive) {
  const entries = new Map();
  let offset = 0;
  while (archive.readUInt32LE(offset) === 0x04034b50) {
    const size = archive.readUInt32LE(offset + 18);
    const nameLength = archive.readUInt16LE(offset + 26);
    const extraLength = archive.readUInt16LE(offset + 28);
    const name = archive.subarray(offset + 30, offset + 30 + nameLength).toString("ascii");
    const start = offset + 30 + nameLength + extraLength;
    entries.set(name, archive.subarray(start, start + size).toString("utf8"));
    offset = start + size;
  }
  return entries;
}

test("accepts only ordinary private IPv4 hosts", () => {
  for (const candidate of [ip(10, 0, 6, 184), ip(172, 16, 1, 2),
    ip(172, 31, 255, 254), ip(192, 168, 0, 2)])
    assert.equal(validPrivateIPv4(candidate), true, candidate);
  for (const candidate of [ip(127, 0, 0, 1), ip(169, 254, 1, 2), ip(8, 8, 8, 8),
    ip(172, 32, 0, 1), ip(192, 168, 0, 0), ip(192, 168, 0, 255),
    ip(192, 168, "001", 2), `${ip(192, 168, 1, 5)}:2121`,
    "localhost", `${ip(192, 168, 1, 2)}\r\nQUIT`])
    assert.equal(validPrivateIPv4(candidate), false, candidate);
  assert.rejects(createCompatibilityReport("127.0.0.1", {}), { status: 400 });
});

test("reads only fixed status files and builds a redacted ZIP", async () => {
  const ftp = await mockFtp({
    "/user/data/KfcStoreProbe/session.txt":
      `session_version=1\nsession_marker=${sessionMarker}\n` +
      "backend_token=never-export-this\n",
    "/user/data/KfcStoreProbe/support.txt":
      `report_version=3\nsession_marker=${sessionMarker}\n` +
      "status=unsupported\nfirmware_version=13.60\n" +
      "loader_module_count=1904\noverlay_install_eval_ok=0\n" +
      "consoleSecret=do-not-share-me\n" +
      `backend_url=http://${ip(192, 168, 1, 5)}/token\n`,
    "/user/data/KfcStoreProbe/visual.txt":
      "snapshot=ready\nstatus_received=1\nstatus_overlay_hooks=0\n" +
      "run_arg=private-string\nadmin_password=another-secret\n",
    "/user/data/KfcStoreProbe/runtime-family-visual.txt":
      "route=runtime_family_visual_candidate\nprojection_stages_applied=152\n" +
      "native_action_ready=1\nnative_install_attached=1\n" +
      "backend_token=runtime-secret\n",
  });
  try {
    const result = await collectFtpFiles("127.0.0.1", ftp.port);
    assert.equal(result.status, "ok");
    assert.deepEqual(ftp.paths, [
      "/user/data/KfcStoreProbe/session.txt",
      "/user/data/KfcStoreProbe/support.txt",
      "/user/data/KfcStoreProbe/visual.txt",
      "/user/data/KfcStoreProbe/runtime-family-visual.txt",
    ]);
    const archive = buildSafeArchive(result, {
      version: "0.2.0", games: 3, packages: 4, catalogRevision: 7,
    });
    const entries = zipEntries(archive);
    assert.deepEqual([...entries.keys()], ["report.json", "README.txt",
      "session.txt", "support.txt", "visual.txt",
      "runtime-family-visual.txt", "SHA256SUMS.txt"]);
    const report = JSON.parse(entries.get("report.json"));
    assert.equal(report.sessionConsistency, "matched");
    assert.equal(report.visualFreshness, "unverified");
    assert.equal(report.session.session_marker, sessionMarker);
    assert.equal(report.support.session_marker, sessionMarker);
    assert.equal(report.support.firmware_version, "13.60");
    assert.equal(report.support.loader_module_count, "1904");
    assert.equal(report.support.overlay_install_eval_ok, "0");
    assert.equal(report.visual.status_overlay_hooks, "0");
    assert.equal(report.runtimeFamily.projection_stages_applied, "152");
    assert.equal(report.runtimeFamily.native_action_ready, "1");
    assert.equal(report.runtimeFamilyFreshness, "unverified");
    assert.equal(report.ftp.support, "ok");
    assert.equal(report.ftp.session, "ok");
    assert.equal(report.ftp.visual, "ok");
    assert.equal(reportAvailability(result), "complete");
    assert.equal(archive.includes(Buffer.from("do-not-share-me")), false);
    assert.equal(archive.includes(Buffer.from("never-export-this")), false);
    assert.equal(archive.includes(Buffer.from("private-string")), false);
    assert.equal(archive.includes(Buffer.from("another-secret")), false);
    assert.equal(archive.includes(Buffer.from("runtime-secret")), false);
    assert.equal(archive.includes(Buffer.from(ip(192, 168, 1, 5))), false);
  } finally { await ftp.close(); }
});

const unknownAvailability = {
  freshness: "unknown", signedIn: null, installEnabled: null,
  readiness: "unknown", intentObserved: null,
};

test("reports unverified availability checks separately from install intents", () => {
  const summary = runtime => {
    const archive = buildSafeArchive({ status: "ok", files: {
      "session.txt": { status: "ok", bytes: Buffer.from(`session_marker=${sessionMarker}\n`) },
      "support.txt": { status: "ok", bytes: Buffer.from(`session_marker=${sessionMarker}\n`) },
      "visual.txt": { status: "missing" },
      "runtime-family-visual.txt": { status: "ok", bytes: Buffer.from(runtime) },
    } }, {});
    assert.equal(archive.includes(Buffer.from("private-value")), false);
    return JSON.parse(zipEntries(archive).get("report.json")).installAvailability;
  };
  // Issue #2 reported a single check and no confirmation. The report did
  // not include an intent counter or an explicit denial.
  assert.deepEqual(summary("public_account_signed_in=1\ninstall_js_arm_polls=1\n" +
    "install_js_arm_accepted=0\nconsole_secret=private-value\n"), {
    freshness: "unverified", signedIn: true, installEnabled: null,
    readiness: "check_without_confirmation", intentObserved: null,
  });
  assert.deepEqual(summary("install_enabled=1\ninstall_js_arm_polls=3\n" +
    "install_js_arm_accepted=2\ninstall_js_intents_emitted=0\n"), {
    freshness: "unverified", signedIn: null, installEnabled: true,
    readiness: "confirmation_observed", intentObserved: false,
  });
  assert.deepEqual(summary("install_js_intents_emitted=2\n"), {
    ...unknownAvailability, freshness: "unverified", intentObserved: true,
  });
  assert.deepEqual(summary("public_account_signed_in=0\ninstall_enabled=0\n" +
    "install_js_arm_polls=1\n"), {
    ...unknownAvailability, freshness: "unverified", signedIn: false, installEnabled: false,
  });
  assert.deepEqual(summary("install_js_arm_polls=-1\ninstall_js_arm_accepted=unknown\n" +
    "public_account_signed_in=4\ninstall_enabled=private-value\n"), unknownAvailability);
});

test("isolates a support report from an earlier ShellUI session", () => {
  const oldMarker = "fedcba9876543210fedcba9876543210";
  const ftp = { status: "ok", files: {
    "session.txt": { status: "ok", bytes: Buffer.from(
      `session_version=1\nsession_marker=${sessionMarker}\n`) },
    "support.txt": { status: "ok", bytes: Buffer.from(
      `report_version=3\nsession_marker=${oldMarker}\n` +
      "status=unsupported\nfirmware_version=13.60\n") },
    "visual.txt": { status: "ok", bytes: Buffer.from(
      "snapshot=ready\nstatus_overlay_hooks=99\n") },
    "runtime-family-visual.txt": { status: "ok", bytes: Buffer.from(
      "route=runtime_family_visual_candidate\nbootstrap_state=3\n" +
      "install_js_arm_accepted=1\ninstall_js_intents_emitted=1\n") },
  } };
  assert.equal(reportAvailability(ftp), "session-mismatch");
  const entries = zipEntries(buildSafeArchive(ftp, { version: "0.2.0" }));
  assert.equal(entries.has("support.txt"), false);
  assert.equal(entries.has("visual.txt"), false);
  assert.equal(entries.has("stale-support.txt"), true);
  assert.equal(entries.has("unverified-visual.txt"), true);
  assert.equal(entries.has("unverified-runtime-family-visual.txt"), true);
  const report = JSON.parse(entries.get("report.json"));
  assert.equal(report.sessionConsistency, "mismatch");
  assert.equal(report.visualFreshness, "unverified");
  assert.deepEqual(report.support, {});
  assert.deepEqual(report.visual, {});
  assert.deepEqual(report.runtimeFamily, {});
  assert.deepEqual(report.installAvailability, unknownAvailability);
  assert.equal(entries.get("stale-support.txt").includes("13.60"), true);
});

test("does not call invalid session markers complete", () => {
  const ftp = { status: "ok", files: {
    "session.txt": { status: "ok", bytes: Buffer.from(
      "session_version=1\nsession_marker=unsafe-value\n") },
    "support.txt": { status: "ok", bytes: Buffer.from(
      `report_version=3\nsession_marker=${sessionMarker}\n`) },
    "visual.txt": { status: "ok", bytes: Buffer.from("snapshot=ready\n") },
  } };
  assert.equal(reportAvailability(ftp), "session-unverified");
  const entries = zipEntries(buildSafeArchive(ftp, { version: "0.2.0" }));
  const report = JSON.parse(entries.get("report.json"));
  assert.equal(report.sessionConsistency, "unverified");
  assert.equal(report.visualFreshness, "unverified");
  assert.equal(entries.get("session.txt").includes("unsafe-value"), false);
});

test("keeps bounded runtime-family reports without claiming a fresh session", () => {
  const ftp = { status: "ok", files: {
    "session.txt": { status: "missing" },
    "support.txt": { status: "ok", bytes: Buffer.from(
      "report_version=1\nstatus=ready\nobservation_reason=none\n" +
      "firmware_version=14.42\nshellui_pid=92\n" +
      "shellui_generation=1700000000000000000\n" +
      "active_capture_status=validated_byte_array\n" +
      "installed_system_hbc_sha256=unknown\n" +
      "console_secret=never-export\n") },
    "visual.txt": { status: "missing" },
    "runtime-family-visual.txt": { status: "ok", bytes: Buffer.from(
      "route=runtime_family_visual_candidate\nbootstrap_state=3\n" +
      "native_cache_notify_ready=1\nprojection_stages_applied=152\n" +
       "projection_eval_ms=14\nmodule_eval_ms=106\n" +
       "pre_original_ms=185\noriginal_bundle_ms=31\n" +
       "post_original_ms=12\ntotal_prelude_ms=228\n" +
       "route_back_count=1\nroute_back_callback_ms=4\n" +
       "route_back_first_view_ms=312\nroute_max_scene_ms=220\n" +
      "search_js_submissions=2\ninstall_js_intents_emitted=1\n" +
      "server_origin=private-address\n") },
  } };
  assert.equal(reportAvailability(ftp), "partial");
  const entries = zipEntries(buildSafeArchive(ftp, { version: "0.2.0" }));
  const report = JSON.parse(entries.get("report.json"));
  assert.equal(report.sessionConsistency, "unverified");
  assert.equal(report.support.status, "ready");
  assert.equal(report.support.firmware_version, "14.42");
  assert.equal(report.support.shellui_generation, "1700000000000000000");
  assert.equal(report.runtimeFamily.bootstrap_state, "3");
  assert.equal(report.runtimeFamily.module_eval_ms, "106");
  assert.equal(report.runtimeFamily.original_bundle_ms, "31");
  assert.equal(report.runtimeFamily.total_prelude_ms, "228");
  assert.equal(report.runtimeFamily.route_back_first_view_ms, "312");
  assert.equal(report.runtimeFamily.route_max_scene_ms, "220");
  assert.equal(report.runtimeFamily.native_cache_notify_ready, "1");
  assert.equal(report.runtimeFamily.search_js_submissions, "2");
  assert.equal(report.runtimeFamily.install_js_intents_emitted, "1");
  assert.equal(report.runtimeFamilyFreshness, "unverified");
  assert.equal(entries.has("runtime-family-visual.txt"), true);
  assert.equal(entries.get("runtime-family-visual.txt").includes("server_origin"), false);
  assert.equal(entries.get("support.txt").includes("console_secret"), false);
});

test("rejects address-shaped values in version fields", () => {
  const address = ip(192, 168, 1, 5);
  const archive = buildSafeArchive({ status: "ok", files: {
    "support.txt": { status: "ok", bytes: Buffer.from(
      `firmware_version=${address}\nsystem_manifest_version=${address}\n` +
      "ota_manifest_version=10.4.0+11692\n") },
    "visual.txt": { status: "missing" },
  } }, { version: "0.2.0" });
  const entries = zipEntries(archive);
  const report = JSON.parse(entries.get("report.json"));
  assert.equal(report.sessionConsistency, "unverified");
  assert.equal(report.visualFreshness, "missing");
  assert.equal(report.support.firmware_version, undefined);
  assert.equal(report.support.system_manifest_version, undefined);
  assert.equal(report.support.ota_manifest_version, "10.4.0+11692");
  assert.equal(archive.includes(Buffer.from(address)), false);
});

test("reports missing files without inventing Store diagnostics", async () => {
  const ftp = await mockFtp({});
  try {
    const result = await collectFtpFiles("127.0.0.1", ftp.port);
    assert.equal(result.files["support.txt"].status, "missing");
    assert.equal(result.files["visual.txt"].status, "missing");
    assert.equal(reportAvailability(result), "no-files");
    const entries = zipEntries(buildSafeArchive(result, { version: "0.2.0" }));
    assert.equal(entries.has("support.txt"), false);
    assert.equal(entries.has("visual.txt"), false);
    const report = JSON.parse(entries.get("report.json"));
    assert.equal(report.ftp.support, "missing");
    assert.deepEqual(report.installAvailability, unknownAvailability);
    assert.equal(reportAvailability({ status: "ok", files: {
      "support.txt": { status: "ok" }, "visual.txt": { status: "missing" },
    } }), "partial");
  } finally { await ftp.close(); }
});

test("rejects an oversized FTP status file", async () => {
  const ftp = await mockFtp({
    "/user/data/KfcStoreProbe/support.txt": Buffer.alloc(4097, 65),
  });
  try {
    const result = await collectFtpFiles("127.0.0.1", ftp.port);
    assert.notEqual(result.files["support.txt"].status, "ok");
    assert.equal(reportAvailability(result), "ftp-unavailable");
    const entries = zipEntries(buildSafeArchive(result, { version: "0.2.0" }));
    assert.equal(entries.has("support.txt"), false);
  } finally { await ftp.close(); }
});
