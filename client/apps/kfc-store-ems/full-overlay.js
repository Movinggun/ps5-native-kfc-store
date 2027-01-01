// Self-contained Store experience overlay. Elysion can evaluate this script
// after the Store-safe projection is installed; Node tests use module.exports.
// A caller must supply curated category pages and campaign artwork.
(function (root) {
"use strict";

// A Store executor may evaluate model stages more than once. Retain the
// overlay instance that owns any live wrappers and cached native state.
if (root && root.KfcFullOverlay &&
    root.KfcFullOverlay.__kfcFullOverlayRuntimeV1 === true) {
  if (typeof module !== "undefined" && module.exports)
    module.exports = root.KfcFullOverlay;
  return;
}

const KFC_NAMESPACE = "d3ba67aa9cdd4f2d87c952e78370e9e3";
const UUID = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
const PRODUCT = /^KF0000-KFCB00000_00-[0-9A-F]{16}$/;
const CONTROL = /[\u0000-\u001f\u007f-\u009f]/g;
const INVALID_URL = /[\u0000-\u001f\u007f-\u009f\s#]/;
const NATIVE_SEARCH_ACTION_VIEW = "4b464353-4541-8000-8004-4b4643534541";
const NATIVE_SIGN_IN_ACTION_VIEW = "4b464353-4947-8000-8005-4b4643534947";
// Search result routes can outlive their JS executor when the Store exits on
// Circle. Reserve a recognizable, read-only view namespace so a new executor
// can show a recovery page instead of asking CSDK for a vanished scene.
const SEARCH_RESULT_VIEW_PREFIX = "4b464353-5253-8000-8006-";

function searchResultViewId(needle) {
  return SEARCH_RESULT_VIEW_PREFIX +
    syntheticUuid(needle, "search-result-view").slice(-12);
}

function isSearchResultViewId(viewId) {
  return typeof viewId === "string" &&
    /^4b464353-5253-8000-8006-[0-9a-f]{12}$/i.test(viewId);
}

function nativeLoginArmed() {
  return root.__kfcStoreNativeLoginArmedV1 === true;
}

function integer(value) {
  return typeof value === "number" && isFinite(value) && Math.floor(value) === value;
}

function find(items, predicate) {
  for (let i = 0; i < items.length; ++i) if (predicate(items[i], i)) return items[i];
  return undefined;
}

function flatMap(items, mapper) {
  const output = [];
  for (let i = 0; i < items.length; ++i) {
    const mapped = mapper(items[i], i);
    for (let j = 0; j < mapped.length; ++j) output.push(mapped[j]);
  }
  return output;
}

function values(object) {
  return Object.keys(object).map(key => object[key]);
}

function imul(a, b) {
  const ah = (a >>> 16) & 0xffff;
  const al = a & 0xffff;
  const bh = (b >>> 16) & 0xffff;
  const bl = b & 0xffff;
  return (al * bl + (((ah * bl + al * bh) & 0xffff) << 16)) | 0;
}

function SimpleMap(entries) {
  this.keys = [];
  this.items = [];
  if (entries) for (let i = 0; i < entries.length; ++i) this.set(entries[i][0], entries[i][1]);
}
SimpleMap.prototype.has = function (key) { return this.keys.indexOf(key) !== -1; };
SimpleMap.prototype.get = function (key) {
  const index = this.keys.indexOf(key);
  return index === -1 ? undefined : this.items[index];
};
SimpleMap.prototype.set = function (key, value) {
  const index = this.keys.indexOf(key);
  if (index === -1) { this.keys.push(key); this.items.push(value); }
  else this.items[index] = value;
  return this;
};
Object.defineProperty(SimpleMap.prototype, "size", { get: function () { return this.keys.length; } });

function SimpleSet(items) {
  this.items = [];
  if (items) for (let i = 0; i < items.length; ++i) this.add(items[i]);
}
SimpleSet.prototype.has = function (item) { return this.items.indexOf(item) !== -1; };
SimpleSet.prototype.add = function (item) {
  if (!this.has(item)) this.items.push(item);
  return this;
};
Object.defineProperty(SimpleSet.prototype, "size", { get: function () { return this.items.length; } });

function syntheticUuid(value, role) {
  // Stable non-cryptographic IDs for local component/zone/curation labels.
  // A collision is rejected by the builders below. Product detail IDs use a
  // separate injective transform and do not depend on this hash.
  const input = `${KFC_NAMESPACE}:${role}:${value}`;
  function hash(seed) {
    let state = seed >>> 0;
    for (let i = 0; i < input.length; ++i) {
      state ^= input.charCodeAt(i);
      state = imul(state, 0x01000193) >>> 0;
    }
    return ("00000000" + state.toString(16)).slice(-8);
  }
  const hex = hash(0x811c9dc5) + hash(0x9e3779b9) +
    hash(0x85ebca6b) + hash(0xc2b2ae35);
  return `${hex.slice(0, 8)}-${hex.slice(8, 12)}-5${hex.slice(13, 16)}-` +
    `8${hex.slice(17, 20)}-${hex.slice(20, 32)}`;
}

function detailViewId(productId) {
  if (!PRODUCT.test(productId)) throw new TypeError("expected a synthetic KFC product ID");
  const suffix = productId.slice(-16).toLowerCase();
  return `${suffix.slice(0, 8)}-${suffix.slice(8, 12)}-8${suffix.slice(12, 15)}-` +
    `8${suffix.slice(15)}00-4b4643444554`;
}

function loginCategoryId(productId) {
  // The detail Sign in button opens the form without starting native IME.
  return detailViewId(productId).slice(0, 24) + "4b46434c4f47";
}

function loginActionCategoryId(productId) {
  // Field actions use distinct routes so pressing X opens only that field's IME.
  return detailViewId(productId).slice(0, 24) + "4b46434c4143";
}
function loginPasswordCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434c5057";
}
function loginSubmitCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434c5355";
}

function loginPageViewId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434c5047";
}

function loginActionViewId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434c4156";
}

function registerCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643525047";
}
function registerActionCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643524143";
}
function registerPasswordCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643525057";
}
function registerConfirmCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643524346";
}
function registerSubmitCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643525355";
}
function registerPageViewId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643525056";
}
function registerActionViewId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b4643524156";
}
function signOutCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434f5056";
}
function signOutActionCategoryId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434f4143";
}
function signOutPageViewId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434f5047";
}
function signOutActionViewId(productId) {
  return detailViewId(productId).slice(0, 24) + "4b46434f4156";
}

function confirmationViewId(productId) {
  // Keep the injective product prefix, with a distinct internal view role.
  return detailViewId(productId).slice(0, 24) + "4b4643494e53";
}

function text(value, label, max = 200) {
  if (typeof value !== "string") throw new TypeError(`${label} must be text`);
  const clean = value.replace(CONTROL, " ").replace(/\s+/g, " ").trim();
  if (!clean || clean.length > max) throw new RangeError(`${label} must contain 1-${max} characters`);
  return clean;
}

function imageUrl(value) {
  if (typeof value !== "string" || value.length > 2000 || value !== value.trim() ||
      INVALID_URL.test(value)) throw new TypeError("invalid image URL");
  const match = /^https?:\/\/([^/?#]+)(?:[/?][^#]*)?$/i.exec(value);
  if (!match || !match[1] || match[1].indexOf("@") !== -1) {
    throw new TypeError("artwork must be an absolute HTTP(S) URL without credentials or fragments");
  }
  return value;
}

function link(value) {
  if (typeof value !== "string") throw new TypeError("a Store-internal link is required");
  const match = /^EMS_(VIEW|CATEGORY):([0-9a-f-]{36})$/i.exec(value);
  if (!match || !UUID.test(match[2])) throw new TypeError("only Store-internal EMS links are allowed");
  return `EMS_${match[1].toUpperCase()}:${match[2].toLowerCase()}`;
}

function productsFromStoreSafe(storeSafe) {
  const first = storeSafe?.categoryResponse;
  const pages = storeSafe?.categoryPages || (first ? [first] : []);
  if (!first || !Array.isArray(pages) || pages.length < 1 || pages.length > 50 ||
      !integer(first.totalNumProducts) || first.totalNumProducts < 1 ||
      first.totalNumProducts > 1000) throw new TypeError("invalid Store-safe category pages");
  const products = new Array(first.totalNumProducts);
  let count = 0;
  for (const page of pages) {
    if (page?.categoryId !== first.categoryId || !integer(page.offset) ||
        !Array.isArray(page.products)) throw new TypeError("invalid Store-safe category page");
    for (let i = 0; i < page.products.length; ++i) {
      const product = page.products[i];
      const position = page.offset + i;
      if (position < 0 || position >= products.length || products[position] ||
          !PRODUCT.test(product?.id)) throw new TypeError("invalid or duplicate KFC product");
      products[position] = product;
      ++count;
    }
  }
  // Array.prototype.some skips unpopulated positions on a partial page.
  if (count !== products.length ||
      new SimpleSet(products.map(product => product.id)).size !== products.length) {
    throw new TypeError("incomplete or duplicate Store-safe products");
  }
  return products;
}

function foldSearch(value) {
  const lower = String(value || "").toLowerCase();
  return (typeof lower.normalize === "function" ? lower.normalize("NFKD") : lower)
    .replace(/[\u0300-\u036f]/g, "")
    .replace(/[^a-z0-9]+/g, " ").trim().replace(/\s+/g, " ");
}

function normalizeSearchQuery(query) {
  if (typeof query !== "string" || query.length > 80 ||
      /[\u0000-\u001f\u007f-\u009f]/.test(query)) {
    throw new TypeError("invalid KFC search query");
  }
  const display = query.trim().replace(/\s+/g, " ");
  const needle = foldSearch(display);
  if (needle && needle.split(" ").length > 8) {
    throw new TypeError("KFC search query has too many terms");
  }
  return { display, needle };
}

function matchProducts(storeSafe, query) {
  const needle = normalizeSearchQuery(query).needle;
  if (!needle) return [];
  const tokens = needle.split(" ");
  const matches = [];
  productsFromStoreSafe(storeSafe).forEach((product, index) => {
    const name = foldSearch(product.name);
    const names = foldSearch(product.nameEn);
    const extra = foldSearch([product.description,
      ...(Array.isArray(product.genres) ? product.genres : []),
      ...(Array.isArray(product.targetPlatforms) ? product.targetPlatforms : []),
      product.packageKind].join(" "));
    const title = `${name} ${names}`;
    const combined = `${title} ${extra}`;
    if (!tokens.every(token => combined.indexOf(token) !== -1)) return;
    const rank = name === needle ? 0 : name.indexOf(needle) === 0 ? 1 :
      name.indexOf(needle) !== -1 ? 2 :
      tokens.every(token => title.indexOf(token) !== -1) ? 3 : 4;
    matches.push({ product, index, rank });
  });
  matches.sort((a, b) => a.rank - b.rank || a.index - b.index);
  return matches.map(item => item.product);
}

function component(productId, role, type, x, y, z, width, height, attributes) {
  const id = `${syntheticUuid(productId, `${role}-component`)}-001-en-GB`;
  const zoneId = syntheticUuid(productId, `${role}-zone`);
  return {
    id, name: `KFC ${role}`, zoneId, componentType: type,
    offsetX: x, offsetY: y, offsetZ: z, width, height,
    attributes: { ...attributes, reportingName: `KFC ${role}`, sendAnalyticsImpression: false },
    telemetryData: { emsComponentId: id, emsZoneId: zoneId },
    criteriaGroups: { text: "" }
  };
}

function descriptionRows(value) {
  const rows = [];
  let remaining = value.trim();
  while (remaining && rows.length < 5) {
    if (remaining.length <= 70) {
      rows.push(remaining);
      remaining = "";
      break;
    }
    let cut = remaining.lastIndexOf(" ", 70);
    if (cut < 1) cut = 70;
    rows.push(remaining.slice(0, cut).trim());
    remaining = remaining.slice(cut).trim();
  }
  if (remaining && rows.length) rows[rows.length - 1] =
    rows[rows.length - 1].slice(0, 67).trim() + "...";
  return rows;
}

function bodyForSlot(value, width, height) {
  const columns = Math.floor(Number(width) / 16);
  const rows = Math.floor(Number(height) / 40);
  const limit = Math.min(180, columns * rows);
  if (!integer(limit) || limit < 16) throw new TypeError("invalid Store text slot");
  if (value.length <= limit) return value;
  const cut = value.lastIndexOf(" ", limit - 3);
  const prefix = value.slice(0, cut > 0 ? cut : limit - 3).replace(/\s+$/, "");
  return prefix + "...";
}

function accountDisplayState() {
  const value = root.__kfcStoreAccountStateV1;
  if (!value || typeof value !== "object" || Array.isArray(value))
    return { state: "error" };
  const consoleId = typeof value.consoleId === "string" &&
    UUID.test(value.consoleId) ? value.consoleId : "";
  const completedProof = root.__kfcStoreLastCompletedProgressV1;
  if (completedProof && (value.state === "signed_out" ||
      consoleId && completedProof.consoleId !== consoleId))
    root.__kfcStoreLastCompletedProgressV1 = null;
  if (value.state === "signed_in" || value.state === "signed_out" ||
      value.state === "error") return { state: value.state,
        consoleId,
        signedOutComplete: value.state === "signed_out" &&
          value.signedOutComplete === true };
  // The Store uses a native credential dialog. Legacy pairing state may still
  // reach this display projection, but its code and URI are never rendered.
  return value.state === "pending" ? { state: "pending", consoleId } :
    { state: "error" };
}

function nativeFormDisplayState(mode) {
  const value = root.__kfcStoreNativeFormStateV1;
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      value.mode !== mode) return { usernameEntered: false,
    passwordEntered: false, confirmEntered: false, phase: "idle", message: "" };
  const phases = ["idle", "editing", "submitting", "error", "complete"];
  // The native worker supplies status only. Credentials never enter Store JS.
  const message = typeof value.message === "string" ?
    value.message.replace(CONTROL, " ").replace(/\s+/g, " ").trim().slice(0, 140) : "";
  return { usernameEntered: value.usernameEntered === true,
    passwordEntered: value.passwordEntered === true,
    confirmEntered: value.confirmEntered === true,
    phase: phases.indexOf(value.phase) !== -1 ? value.phase : "idle",
    message };
}

function installObserverReady() {
  try {
    const observer = root.__kfcStoreInstallPressObserverV1;
    const status = observer && typeof observer.status === "function" ?
      observer.status() : null;
    return status?.state === "ready" &&
      (root.__kfcStoreRuntimeFamilyActionCandidateV1 !== true ||
        status.nativeFresh === true);
  } catch (_) { return false; }
}

function installDisplayState(productId, account) {
  const value = root.__kfcStoreInstallStateV1;
  const state = value && typeof value === "object" && !Array.isArray(value) ?
    value.state : "unavailable";
  if (account.state !== "signed_in") return "unavailable";
  if (!value || state === "checking_availability")
    return "checking_availability";
  if (value?.pendingProductId === productId &&
      value.pendingKind === "queue") return value.pendingPhase === "unconfirmed" ?
        "queue_unconfirmed" : value.pendingPhase === "checking" ?
          "queue_checking" : "queue_submitting";
  if (value?.rejectedProductId === productId) {
    if (value.queueOpen !== true) return "unavailable";
    if (installObserverReady()) return "retry_ready";
    return "unavailable";
  }
  if (value?.productId === productId && state === "failed" &&
      value.queueOpen === true) {
    if (installObserverReady()) return "retry_ready";
  }
  if (installQueuePosition(productId) > 0) return "queued";
  // Only the native installed-title probe can rearm a completed package.
  // Require the same ID in the observer's validated status; a stale BGS
  // script, lost status poll, or mismatched title cannot enable the CTA.
  if (value?.queueOpen === true && !value.pendingProductId &&
      Array.isArray(value.reinstallableProductIds) &&
      value.reinstallableProductIds.indexOf(productId) !== -1) {
    try {
      const observer = root.__kfcStoreInstallPressObserverV1;
      const observed = observer && typeof observer.status === "function" ?
        observer.status() : null;
      if (installObserverReady() &&
          Array.isArray(observed.reinstallableProductIds) &&
          observed.reinstallableProductIds.indexOf(productId) !== -1) {
        if (["accepted", "transferring", "finalizing"].indexOf(state) !== -1 &&
            value.productId !== productId) return "queue_ready";
        if (["ready", "completed", "failed"].indexOf(state) !== -1)
          return "ready";
      }
    } catch (_) { /* An unverified absence never enables a reinstall. */ }
  }
  if (value?.productId === productId &&
      ["dispatching", "submitting", "checking", "accepted", "transferring", "finalizing",
        "completed", "uncertain", "failed"].indexOf(state) !== -1)
    return state;
  if (Array.isArray(value?.failedQueueItems) &&
      value.failedQueueItems.some(entry => entry?.productId === productId))
    return "queue_failed";
  if (Array.isArray(value?.completedProductIds) &&
      value.completedProductIds.indexOf(productId) !== -1) return "completed";
  if (value?.pendingProductId && value.pendingProductId !== productId)
    return "busy";
  if (state === "armed" && typeof value.untilMs === "number" &&
      isFinite(value.untilMs) && value.untilMs >= Date.now() &&
      value.untilMs - Date.now() <= 120000) {
    if (root.__kfcStoreRuntimeFamilyActionCandidateV1 === true &&
        value.queueOpen !== true) return "checking_availability";
    if (installObserverReady()) return "ready";
  }
  if (state === "ready") {
    if (value.queueOpen !== true) return "unavailable";
    if (root.__kfcStoreRuntimeFamilyActionCandidateV1 === true &&
        !installObserverReady()) return "checking_availability";
    if (typeof value.untilMs === "number" &&
        (!isFinite(value.untilMs) || value.untilMs < Date.now() ||
         value.untilMs - Date.now() > 120000)) return "unavailable";
    return state;
  }
  if (value?.queueOpen === true &&
      ["accepted", "transferring", "finalizing"].indexOf(state) !== -1) {
    if (installObserverReady()) return "queue_ready";
  }
  if (value?.queueOpen === true &&
      ["completed", "failed"].indexOf(state) !== -1) {
    if (installObserverReady()) return "ready";
  }
  if (["dispatching", "submitting", "checking", "accepted", "transferring", "finalizing",
    "uncertain"].indexOf(state) !== -1 &&
      value.productId && value.productId !== productId) return "busy";
  if (["completed", "failed"].indexOf(state) !== -1 &&
      value.productId && value.productId !== productId)
    return "session_unavailable";
  return "unavailable";
}

function installQueuePosition(productId) {
  const queue = root.__kfcStoreInstallStateV1?.queue;
  if (!Array.isArray(queue)) return 0;
  const item = find(queue, entry => entry?.productId === productId &&
    integer(entry.position) && entry.position >= 1 && entry.position <= 64);
  return item ? item.position : 0;
}

// Native status already reports cumulative transferred bytes. Keep a short
// local window so the rate works with both the standalone and full-shop
// backends, without adding another request on every Store page refresh.
let transferRateSamples = { productId: "", total: 0, points: [] };
function transferRateMBps(productId, bytes, total) {
  const now = Date.now();
  if (!integer(now) || now < 0) return null;
  let points = transferRateSamples.points;
  const last = points[points.length - 1];
  if (transferRateSamples.productId !== productId ||
      transferRateSamples.total !== total ||
      last && (now < last.time || now - last.time > 12000 ||
        bytes < last.bytes)) {
    points = [{ time: now, bytes }];
    transferRateSamples = { productId, total, points };
    return null;
  }
  if (!last || now > last.time &&
      (bytes !== last.bytes || now - last.time >= 1000)) {
    points.push({ time: now, bytes });
  } else if (last && now === last.time && bytes > last.bytes) {
    last.bytes = bytes;
  }
  while (points.length > 2 && now - points[1].time >= 5000)
    points.shift();
  if (points.length < 2) return null;
  const elapsed = now - points[0].time;
  const delta = bytes - points[0].bytes;
  if (elapsed < 750 || delta < 0) return null;
  const mbps = delta * 1000 / elapsed / 1000000;
  return isFinite(mbps) && mbps <= 1000 ? mbps.toFixed(1) : null;
}

function installProgress(productId, state) {
  const value = root.__kfcStoreInstallStateV1;
  if (state !== "transferring" || value?.productId !== productId ||
      !integer(value.progress) || value.progress < 0 ||
      value.progress > 100 || !integer(value.bytes) || value.bytes < 0 ||
      !integer(value.total) || value.total < value.bytes ||
      value.total > 9007199254740991) return null;
  return { percent: value.progress,
    downloadedMiB: Math.floor(value.bytes / 1048576),
    totalMiB: Math.floor(value.total / 1048576),
    rateMBps: transferRateMBps(productId, value.bytes, value.total) };
}


function installLabel(account, state) {
  if (account.state !== "signed_in") return "Install unavailable";
  return ({ checking_availability: "Checking availability",
    ready: "Install", queue_ready: "Add to queue",
    retry_ready: "Retry install",
    queue_submitting: "Adding to queue",
    queue_checking: "Checking queue status", queued: "Queued",
    queue_unconfirmed: "Queue status unconfirmed",
    queue_failed: "Queue failed",
    dispatching: "Starting install",
    submitting: "Starting install",
    checking: "Checking install status",
    accepted: "Added to Downloads", transferring: "Added to Downloads",
    finalizing: "Added to Downloads",
    completed: "Added to Downloads", uncertain: "Check installation",
    failed: "Install failed", busy: "Install in progress",
    session_unavailable: "Install unavailable" })[state] ||
    "Install unavailable";
}

function installFailureMessage(state, productId) {
  const value = root.__kfcStoreInstallStateV1;
  if ((state !== "failed" && state !== "retry_ready") ||
      value?.state !== "failed" || value.productId !== productId ||
      !integer(value.nativeResult) || value.nativeResult < -2147483648 ||
      value.nativeResult > 2147483647 || value.nativeResult === 0) return null;
  const code = (value.nativeResult >>> 0).toString(16).toUpperCase().padStart(8, "0");
  const retry = state === "retry_ready" ? " Then select Retry install." : "";
  if (code === "80B21104")
    return ["Not enough space on the installation drive (0x80B21104).",
      "Free space in PS5 Settings > Storage." + retry];
  return [`PS5 install failed (0x${code}).`,
    "Check PS5 Downloads or notifications for details." + retry];
}

function accountMessage(account, state, productId) {
  if (account.consoleId && account.state === "signed_out") return [
    "This console is disconnected. Ask an admin to enable access again.",
    `Console ID: ${account.consoleId}`
  ];
  if (account.consoleId && account.state === "pending") return [
    "Waiting for an admin to enable this console.",
    `Console ID: ${account.consoleId}`
  ];
  if (account.consoleId && account.state === "error") return [
    "Cannot verify console access. Checking again...",
    `Console ID: ${account.consoleId}`
  ];
  if (account.state === "pending") return [
    "KFC Shop sign-in is pending.",
    "Waiting for account access. This page updates automatically."
  ];
  if (account.state === "signed_out") return [
    account.signedOutComplete ? "Signed out on this console." :
      "KFC Shop account: signed out",
    nativeLoginArmed() ? "Sign in here to install packages." :
      "Sign in setup unavailable."
  ];
  if (account.state === "error") return [
    "KFC Shop account status is unavailable.",
    "Checking console access again..."
  ];
  const failure = installFailureMessage(state, productId);
  if (failure) return failure;

  const detail = ({ checking_availability:
      "Checking this console for install access...",
    ready: "Ready to install from this Store page.",

    retry_ready: "The last install attempt failed. Select Retry install to try again.",
    queue_ready: "Another package is installing. Add this one to the queue.",
    queue_submitting: "Sending the queue request to the console...",
    queue_checking: "Check the console queue before trying again.",
    queue_unconfirmed: "No queue confirmation yet. Check Downloads/Uploads before trying again.",
    queued: `Queued #${installQueuePosition(productId)}.`,
    queue_failed: "The queued package could not start. Check console Downloads/Uploads before retrying.",
    dispatching: "The console is preparing this package.",
    submitting: "Sending the install request to the console...",
    checking: "Still checking the console's response. Do not press Install again.",
    accepted: "Added to Downloads. Check PS5 Downloads for progress, completion or errors.",
    transferring: "Added to Downloads. Check PS5 Downloads for progress, completion or errors.",
    finalizing: "Added to Downloads. Check PS5 Downloads for progress, completion or errors.",
    completed: "Added to Downloads. Check PS5 Downloads for progress, completion or errors.",
    uncertain: "Check the console download queue before retrying.",
    failed: "Install failed. Review the console status before retrying.",
    busy: "Another installation is already in progress.",
    session_unavailable: "Additional installs are unavailable in this session." })[state] ||
    "Installing from this Store is unavailable right now.";
  return [account.consoleId ? `Console ID: ${account.consoleId}` :
    "KFC Shop account: signed in", detail];
}

function detailView(product, categoryId, content = {}) {
  if (!content || typeof content !== "object" || Array.isArray(content)) {
    throw new TypeError("invalid KFC detail content");
  }
  if (!UUID.test(categoryId || "")) throw new TypeError("invalid KFC browse category");
  const productId = product.id;
  const viewId = detailViewId(productId);
  const title = text(product.name, "product title");
  const landscape = exactArtwork(product, 370, 209) || productImage(product, "PROMO_BROWSE") ||
    productImage(product, "HERO_BANNER");
  const square = productImage(product, "GAMEHUB_COVER_ART") || product.media?.images?.[0];
  const cover = square || landscape ||
    (content.heroUrl ? { url: content.heroUrl } : null);
  if (!cover) throw new TypeError(`KFC product ${productId} has no cover art`);
  const description = content.description || product.description ?
    text(content.description || product.description, "description", 700) : "";
  const kind = ["base", "update", "dlc"].indexOf(product.packageKind) !== -1 ?
    product.packageKind.toUpperCase() : "";
  const genres = Array.isArray(product.genres) ? product.genres.slice(0, 6) : [];
  const platform = Array.isArray(product.targetPlatforms) ?
    product.targetPlatforms.join("/") : "";
  const metadata = content.metadata ? text(content.metadata, "package metadata", 200) :
    [platform, kind, genres.join(" \u00b7 ")].filter(Boolean).join(" \u00b7 ").slice(0, 200);
  const coverWidth = square ? 300 : 370;
  const coverHeight = square ? 300 : 209;
  const infoX = square ? 520 : 590;
  const infoWidth = 1748 - infoX;
  const descriptionLines = description ? descriptionRows(description) :
    [`${platform ? `${platform} ` : ""}${kind ? `${kind.toLowerCase()} ` : ""}` +
      "package from KFC Store."];
  // Center the complete detail composition, including the account status,
  // instead of pinning a short cover and its actions near the top of the view.
  const buttonFromTop = Math.max(236,
    160 + (descriptionLines.length - 1) * 46 + 38 + 26);
  const contentHeight = Math.max(coverHeight, buttonFromTop + 86 + 38 + 34);
  const contentY = Math.floor((1080 - contentHeight) / 2);
  const descriptionY = contentY + 160;
  const buttonY = contentY + buttonFromTop;
  const account = accountDisplayState();
  const installState = installDisplayState(productId, account);
  const children = [
    component(productId, "cover", "IMAGE", 172, contentY, 1, coverWidth, coverHeight,
      { imageUrl: imageUrl(cover.url), altText: title, isFocusable: false }),
    component(productId, "title", "SIMPLE-TEXT", infoX, contentY, 2, infoWidth, 72,
      { text: title, isFocusable: false, isButton: false, fontSize: "SizeLarge" })
  ];
  if (account.state === "signed_in") {
    const installLink = `EMS_VIEW:${confirmationViewId(productId)}`;
    const canInstall = installState === "ready" ||
      installState === "queue_ready" || installState === "retry_ready";
    const install = component(productId, "install-cta", "SIMPLE-TEXT",
      infoX, buttonY, 3, 346, 72,
       { text: installState === "queued" ?
           `Queued #${installQueuePosition(productId)}` :
           installLabel(account, installState), isFocusable: canInstall,
        isButton: canInstall,
        ...(canInstall ? { link: installLink } : {}), fontSize: "SizeXSmall" });
    if (canInstall) install.telemetryData.interactLink = installLink;
    children.push(install);
    if (!account.consoleId) {
      const signOutLink = `EMS_CATEGORY:${signOutCategoryId(productId)}`;
      const signOut = component(productId, "store-sign-out", "SIMPLE-TEXT",
        infoX + 740, buttonY, 3, 346, 72,
        { text: "Sign out", isFocusable: true, isButton: true,
          link: signOutLink, fontSize: "SizeXSmall" });
      signOut.telemetryData.interactLink = signOutLink;
      children.push(signOut);
    }
  } else if (account.consoleId) {
    children.push(component(productId, "console-access-pending", "SIMPLE-TEXT",
      infoX, buttonY, 3, 346, 72,
      { text: "Awaiting console access", isFocusable: false,
        isButton: false, fontSize: "SizeXSmall" }));
  } else if (account.state === "signed_out" && nativeLoginArmed()) {
    const signInLink = `EMS_CATEGORY:${loginCategoryId(productId)}`;
    const signIn = component(productId, "store-sign-in", "SIMPLE-TEXT",
      infoX, buttonY, 3, 346, 72,
      { text: "Sign in", isFocusable: true, isButton: true,
        link: signInLink, fontSize: "SizeXSmall" });
    signIn.name = "KFC_STORE_SIGN_IN";
    signIn.telemetryData.interactLink = signInLink;
    children.push(signIn);
    const registerLink = `EMS_CATEGORY:${registerCategoryId(productId)}`;
    const register = component(productId, "store-register", "SIMPLE-TEXT",
      infoX + 740, buttonY, 3, 346, 72,
      { text: "Create account", isFocusable: true, isButton: true,
        link: registerLink, fontSize: "SizeXSmall" });
    register.telemetryData.interactLink = registerLink;
    children.push(register);
  } else {
    children.push(component(productId, "sign-in-unavailable", "SIMPLE-TEXT",
      infoX, buttonY, 3, 346, 72,
      { text: account.state === "error" ? "Checking account access" :
        "Sign in setup unavailable", isFocusable: false,
        isButton: false, fontSize: "SizeXSmall" }));
  }
  const browseLink = `EMS_CATEGORY:${categoryId}`;
  if (["dispatching", "submitting", "checking", "queue_submitting",
      "queue_checking"].indexOf(installState) === -1) {
    const browse = component(productId, "browse-packages", "SIMPLE-TEXT",
      infoX + 370, buttonY, 3, 346, 72,
      { text: "Browse packages", isFocusable: true, isButton: true,
        link: browseLink, fontSize: "SizeXSmall" });
    browse.telemetryData.interactLink = browseLink;
    children.push(browse);
  }
  if (metadata) children.splice(2, 0,
    component(productId, "metadata", "SIMPLE-TEXT", infoX, contentY + 92, 2,
      infoWidth, 36,
      { text: metadata, isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
  descriptionLines.slice(0, 5).forEach((line, index) => {
    children.push(component(productId, `description-${index}`, "SIMPLE-TEXT",
      infoX, descriptionY + index * 46, 2, infoWidth, 38,
      { text: line.trim(), isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
  });
  accountMessage(account, installState, productId).forEach((line, index) => {
    children.push(component(productId, `account-status-${index}`, "SIMPLE-TEXT",
      infoX, buttonY + 86 + index * 38, 2, infoWidth, 34,
      { text: line, isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
  });
  const progress = installProgress(productId, installState);
  if (progress) children.push(component(productId, "install-progress", "SIMPLE-TEXT",
    infoX, buttonY + 162, 2, infoWidth, 34,
    { text: `Downloaded ${progress.downloadedMiB} of ${progress.totalMiB} MiB` +
      ` (${progress.percent}%)` +
      (progress.rateMBps === null ? "" : ` \u00b7 ${progress.rateMBps} MB/s`),
      isFocusable: false, isButton: false,
      fontSize: "SizeXSmall" }));

  return {
    id: viewId, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(productId, "detail-blueprint"),
    attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0, offsetZ: 0,
      reportingName: "KFC product details", fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 }, children, hasExperiment: false,
    telemetryData: { emsViewId: viewId }, criteriaGroups: { text: "" }
  };
}

// Retain the action target ID required by the install dispatcher contract.
// Keep upstream progress views available without auto-navigating after acceptance.
function confirmationView(product, categoryId) {
  const productId = product.id;
  const viewId = confirmationViewId(productId);
  const title = text(product.name, "product title");
  const account = accountDisplayState();
  const installState = installDisplayState(productId, account);
  const completedProof = root.__kfcStoreLastCompletedProgressV1;
  const proofExpiresAt = completedProof?.expiresAt;
  const lastInstallCompleted = installState === "unavailable" &&
    (account.state === "signed_in" && account.consoleId ===
        completedProof?.consoleId ||
      account.state === "error" &&
        (!account.consoleId || account.consoleId === completedProof?.consoleId)) &&
    completedProof?.productId === productId &&
    typeof proofExpiresAt === "number" && integer(proofExpiresAt) &&
    proofExpiresAt >= Date.now() &&
    proofExpiresAt - Date.now() <= 120000;
  const progress = installProgress(productId, installState);
  const cover = productImage(product, "GAMEHUB_COVER_ART") ||
    product.media?.images?.[0] || productImage(product, "PROMO_BROWSE");
  const heading = lastInstallCompleted ? "Last install completed" :
    ({ checking_availability: "Checking availability",
    queue_submitting: "Adding to queue",
    ready: "Checking install status",
    queue_ready: "Checking queue status",
    unavailable: "Install status unavailable",
    busy: "Another install is in progress",
    session_unavailable: "Install status unavailable",
    retry_ready: "Install failed",
    queue_checking: "Checking queue status",
    queue_unconfirmed: "Queue status unconfirmed",
    queued: `Queued #${installQueuePosition(productId)}`,
    queue_failed: "Queue failed",
    dispatching: "Starting install",
    submitting: "Starting install",
    checking: "Checking install status", accepted: "Installing",
    transferring: progress ? `Installing \u00b7 ${progress.percent}%` : "Installing",
    finalizing: "Finishing install", completed: "Installed",
    failed: "Install failed", uncertain: "Checking installation" })[installState] ||
    "Install status unavailable";
  const detail = lastInstallCompleted ?
    "The console confirmed this install. Live Store status is unavailable." :
    ({ checking_availability:
      "Waiting for the console to confirm install access.",
    queue_submitting:
      "The console is checking whether this package can join the queue.",
    ready: "Waiting for the console to confirm this install request.",
    queue_ready: "Waiting for the console to confirm this queue request.",
    unavailable: "Return to the package to check whether Install is available.",
    busy: "Another package is currently installing.",
    session_unavailable: "Return to the package to check its current status.",
    retry_ready: installFailureMessage(installState, productId)?.join(" ") ||
      "Select Back to Store to open the package, then Retry install.",
    queue_checking: "The console has not confirmed this queue request yet.",
    queue_unconfirmed: "The console has not confirmed this queue request. Check Downloads/Uploads before trying again.",
    queued: "The console accepted this package into the install queue.",
    queue_failed: "The console could not start this queued package. Check Downloads/Uploads before retrying.",
    dispatching: "The console is preparing this package.",
    submitting: "The console is checking this package.",
    checking: "The console has not confirmed this install yet. Please wait.",
    accepted: "Your install request was accepted by the console.",
    transferring: progress ?
      `${progress.downloadedMiB} of ${progress.totalMiB} MiB transferred` +
      (progress.rateMBps === null ? "" : ` \u00b7 ${progress.rateMBps} MB/s`) :
      "The package is transferring to the console.",
    finalizing: "Transfer complete. Waiting for the console to finish.",
    completed: "This package finished installing on this console.",
    failed: installFailureMessage(installState, productId)?.join(" ") ||
      "The console could not finish this install.",
    uncertain: "Check the console download queue before trying again." })[installState] ||
    "Return to the package to check its current status.";
  const returnLink = `EMS_VIEW:${detailViewId(productId)}`;
  const back = component(productId, "confirmation-back", "SIMPLE-TEXT",
    590, 665, 3, 346, 72,
    { text: "Back to Store", isFocusable: true, isButton: true,
      link: returnLink, fontSize: "SizeXSmall" });
  back.telemetryData.interactLink = returnLink;
  const children = [
    ...(cover ? [component(productId, "confirmation-cover", "IMAGE",
      172, 280, 1, 300, 300,
      { imageUrl: imageUrl(cover.url), altText: title, isFocusable: false })] : []),
    component(productId, "confirmation-title", "SIMPLE-TEXT", 590, 270, 2, 1158, 64,
      { text: title, isFocusable: false, isButton: false, fontSize: "SizeLarge" }),
    component(productId, "confirmation-status", "SIMPLE-TEXT", 590, 390, 2, 1158, 64,
      { text: heading, isFocusable: false, isButton: false, fontSize: "SizeNormal" }),
    component(productId, "confirmation-detail", "SIMPLE-TEXT", 590, 470, 2, 1158, 50,
      { text: detail, isFocusable: false, isButton: false, fontSize: "SizeXSmall" }),
    component(productId, "confirmation-hint", "SIMPLE-TEXT", 590, 540, 2, 1158, 50,
      { text: lastInstallCompleted ?
          "Return to the package to check current availability." :
        ["dispatching", "submitting", "checking", "queue_submitting",
          "queue_checking"].indexOf(
          installState) !== -1 ?
          "Waiting for the console to accept this request." :
          installState === "retry_ready" ?
          "This package is not installing." :
          installState === "queue_failed" ?
          "Return to the package after checking console status." :
          installState === "queue_unconfirmed" ?
          "Check Downloads/Uploads before trying again." :
          ["completed", "failed", "uncertain"].indexOf(installState) !== -1 ?
          "You can browse more packages." :
          "You can browse while installation continues.",
        isFocusable: false, isButton: false, fontSize: "SizeXSmall" }),
    back
  ];
  return {
    id: viewId, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(productId, "confirmation-blueprint"),
    attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0, offsetZ: 0,
      reportingName: "KFC install progress", fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 }, children, hasExperiment: false,
    telemetryData: { emsViewId: viewId }, criteriaGroups: { text: "" }
  };

}

function buildDetailViews(storeSafe, contentByProductId = {}, browseCategoryId =
  storeSafe.categoryResponse.categoryId) {
  if (!contentByProductId || typeof contentByProductId !== "object" ||
      Array.isArray(contentByProductId)) throw new TypeError("invalid detail content map");
  const products = productsFromStoreSafe(storeSafe);
  const known = new SimpleSet(products.map(product => product.id));
  for (const id of Object.keys(contentByProductId)) {
    if (!known.has(id)) throw new TypeError("detail content references an unknown KFC product");
  }
  const views = products.map(product => detailView(product,
    browseCategoryId, contentByProductId[product.id]));
  return {
    views,
    detailViewMap: products.map(product => ({ productId: product.id, viewId: detailViewId(product.id) })),
    confirmationViews: products.map(product =>
      confirmationView(product, browseCategoryId))
  };
}

// Each visual category is a curated selection of IDs from the authenticated
// Store-safe snapshot. These responses must be served by a future multi-ID
// Catalog shim before any transformed strand or Browse grid is activated.
function buildCategoryResponses(storeSafe, definitions) {
  const products = productsFromStoreSafe(storeSafe);
  if (!Array.isArray(definitions) || definitions.length < 1 || definitions.length > 128) {
    throw new TypeError("expected 1-128 KFC category definitions");
  }
  const byId = new SimpleMap(products.map(product => [product.id, product]));
  const usedCategoryIds = new SimpleSet();
  return definitions.map(definition => {
    if (!UUID.test(definition?.categoryId || "") ||
        usedCategoryIds.has(definition.categoryId)) throw new TypeError("invalid KFC category ID");
    usedCategoryIds.add(definition.categoryId);
    const title = text(definition.title, "KFC category title");
    const productIds = definition.productIds;
    if (!Array.isArray(productIds) || productIds.length < 1 || productIds.length > 1000 ||
        new SimpleSet(productIds).size !== productIds.length ||
        productIds.some(id => !byId.has(id))) throw new TypeError("invalid KFC category product IDs");
    const pageSize = 20;
    const pages = [];
    for (let offset = 0; offset < productIds.length; offset += pageSize) {
      const pageProducts = productIds.slice(offset, offset + pageSize).map(id => byId.get(id));
      pages.push({
        categoryId: definition.categoryId, reportingName: title, localizedName: title,
        country: storeSafe.categoryResponse.country,
        language: storeSafe.categoryResponse.language,
        age: storeSafe.categoryResponse.age,
        sortField: "", sortDirection: "", appliedFacets: "",
        categoryType: "SCP_PRODUCTS", limit: pageSize, offset,
        numProducts: pageProducts.length, totalNumProducts: productIds.length,
        ...(productIds.length <= pageSize ? { maxResults: pageSize } : {}),
        allSortFields: [], facets: [], products: pageProducts
      });
    }
    return { categoryId: definition.categoryId, title, pages };
  });
}

// EMS_CATEGORY navigation asks EMS for a default VIEW before Catalog hydrates
// its GRID. These pages replace the whole screen (without the Store tab bar),
// so the captured tab grid's 824px height would clip the third row.
function categoryLandingView(category) {
  if (!UUID.test(category?.categoryId || "") ||
      !Array.isArray(category.pages) || !category.pages.length) {
    throw new TypeError("invalid KFC landing category");
  }
  const categoryId = category.categoryId;
  const title = text(category.title, "KFC category title");
  const viewId = syntheticUuid(categoryId, "category-landing-view");
  const grid = component(categoryId, "category-grid", "GRID",
    0, 128, 1, 1920, 952,
    { categoryId, isExpandable: true, previewType: "NONE",
      facetList: [], sortOrderList: [], shouldDisplayFacets: false,
      shouldDisplaySorts: false, contentSource: "emsGrid" });
  grid.telemetryData.emsCategoryId = categoryId;
  grid.telemetryData.contentSource = "emsGrid";
  const heading = component(categoryId, "category-heading", "SIMPLE-TEXT",
    220, 68, 2, 1528, 56,
    { text: title, isFocusable: false, isButton: false,
      fontSize: "SizeLarge" });
  return {
    id: viewId, type: "STORE_REGULAR_GRID_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(categoryId, "category-landing-blueprint"),
    attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0,
      offsetZ: 0, reportingName: `KFC ${title}`,
      fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 },
    children: [grid, heading], hasExperiment: false,
    telemetryData: { emsViewId: viewId }, criteriaGroups: { text: "" }
  };
}

function buildCategoryLandingViews(categoryResponses) {
  if (!Array.isArray(categoryResponses) || !categoryResponses.length ||
      categoryResponses.length > 128) throw new TypeError("invalid KFC landing categories");
  const seen = new SimpleSet();
  return categoryResponses.map(category => {
    if (seen.has(category?.categoryId)) throw new TypeError("duplicate KFC landing category");
    seen.add(category.categoryId);
    return { categoryId: category.categoryId, view: categoryLandingView(category) };
  });
}

// Mirrors the proposed #524 action seam. A live runtime implementation must
// additionally gate the exact OTA loader and executor before changing actions.
function rewriteSyntheticProductAction(action, detailViewMap) {
  if (!action || action.type !== "NAVIGATE" || action.targetType !== "PRODUCT") return action;
  const target = find(detailViewMap, pair => pair.productId === action.target);
  return target ? { ...action, targetType: "EMS_VIEW", target: target.viewId } : action;
}

function utilityViewIds() {
  return {
    search: "4b464355-544c-8000-8001-4b464355544c",
    wishlist: "4b464355-544c-8000-8002-4b464355544c",
    cart: "4b464355-544c-8000-8003-4b464355544c"
  };
}

function queueSnapshot() {
  const value = root.__kfcStoreQueueStateV1;
  if (!value || typeof value !== "object" || Object.keys(value).length !== 5 ||
      value.version !== 1 || typeof value.online !== "boolean" ||
      typeof value.truncated !== "boolean" ||
      !integer(value.unmappedCount) || value.unmappedCount < 0 ||
      value.unmappedCount > 1000 || !Array.isArray(value.items) ||
      value.items.length > 50) return null;
  const phases = ["queued", "downloading", "installing", "canceling",
    "submitted", "completed", "failed", "canceled"];
  for (const item of value.items) {
    if (!item || typeof item !== "object" || Object.keys(item).length !== 6 ||
        !PRODUCT.test(item.productId || "") ||
        phases.indexOf(item.phase) === -1 ||
        !integer(item.bytes) || item.bytes < 0 ||
        !integer(item.total) || item.total < item.bytes ||
        !integer(item.progress) || item.progress < 0 || item.progress > 100 ||
        typeof item.stalled !== "boolean") return null;
  }
  return value;
}

// The original Store's resident installer keeps waiting requests locally until
// the active job ends. These IDs are display hints, not server install jobs.
function nativeInstallQueueSnapshot() {
  const value = root.__kfcStoreInstallStateV1;
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      !Array.isArray(value.queue) || value.queue.length > 64) return null;
  const failed = value.failedQueueItems === undefined ? [] :
    value.failedQueueItems;
  if (!Array.isArray(failed) || failed.length > 16) return null;
  const seen = new SimpleSet();
  const active = ["accepted", "transferring", "finalizing"].indexOf(value.state) !== -1 &&
    PRODUCT.test(value.productId || "") ? value.productId : null;
  for (let index = 0; index < value.queue.length; ++index) {
    const entry = value.queue[index];
    if (!entry || typeof entry !== "object" || Array.isArray(entry) ||
        Object.keys(entry).length !== 2 ||
        !PRODUCT.test(entry.productId || "") ||
        entry.position !== index + 1 || seen.has(entry.productId) ||
        entry.productId === active) return null;
    seen.add(entry.productId);
  }
  const failedSeen = new SimpleSet();
  for (const entry of failed) {
    if (!entry || typeof entry !== "object" || Array.isArray(entry) ||
        Object.keys(entry).length !== 3 ||
        !/^[0-9a-f]{16}$/.test(entry.sequence || "") ||
        !PRODUCT.test(entry.productId || "") ||
        !["account_changed", "native_state_changed", "product_absent",
          "title_or_scene_changed", "native_rejected"].includes(
            entry.reason) || failedSeen.has(entry.sequence)) return null;
    failedSeen.add(entry.sequence);
  }
  const progress = value.state === "transferring" &&
    integer(value.progress) && value.progress >= 0 && value.progress <= 100 ?
    value.progress : null;
  return { active, state: value.state, progress,
    waiting: value.queue, failed };
}

function savedSnapshot() {
  const value = root.__kfcStoreSavedStateV1;
  if (!value || typeof value !== "object" || Object.keys(value).length !== 2 ||
      value.version !== 1 || !Array.isArray(value.items) ||
      value.items.length > 200) return null;
  const seen = new SimpleSet();
  for (const id of value.items) {
    if (typeof id !== "string" || !PRODUCT.test(id) || seen.has(id))
      return null;
    seen.add(id);
  }
  return value;
}

// A Browse shortcut represents the full pool even when the corresponding
// shelf has been renamed, limited to a few picks, or removed from the tabs.
const BROWSE_POOLS = [
  { label: "All packages", names: ["All KFC packages", "All packages"] },
  { label: "PS5 packages", names: ["PS5 game library", "PS5 games", "PS5 packages"],
    check: product => product.packageKind === "base" &&
      (product.targetPlatforms || []).indexOf("PS5") !== -1 },
  { label: "PS4 packages", names: ["PS4 games", "PS4 packages"],
    check: product => product.packageKind === "base" &&
      (product.targetPlatforms || []).indexOf("PS4") !== -1 },
  { label: "Add-ons", names: ["Game add-ons", "Add-ons"],
    check: product => product.packageKind === "dlc" },
  { label: "Updates", names: ["Game updates", "Updates"],
    check: product => product.packageKind === "update" }
];

function addBrowsePools(products, definitions, browseId) {
  const destinations = [];
  for (const pool of BROWSE_POOLS) {
    const ids = (pool.check ? products.filter(pool.check) : products).map(p => p.id);
    if (!ids.length) continue;
    // Reuse a full category only if it would give the same ordered result.
    let target = find(definitions, entry =>
      (pool.check ? pool.names.indexOf(entry.title) !== -1 : entry.categoryId === browseId) &&
      entry.productIds.length === ids.length &&
      entry.productIds.every((id, i) => id === ids[i]));
    if (!target) {
      target = { categoryId: syntheticUuid(pool.label, "browse-pool"),
        title: pool.names[0], productIds: ids };
      definitions.push(target);
    }
    destinations.push({ title: pool.label, categoryId: target.categoryId });
  }
  return destinations;
}

function buildUtilityViews(categoryId, categoryResponses = [], storeSafe = null, browsePools = null) {
  if (!UUID.test(categoryId || "")) throw new TypeError("utility views need a KFC category");
  if (!Array.isArray(categoryResponses) || !categoryResponses.length) {
    throw new TypeError("invalid KFC utility categories");
  }
  const available = categoryResponses.filter(category =>
    UUID.test(category?.categoryId || "") && Array.isArray(category.pages) &&
    category.pages.length > 0 && category.pages.every(page =>
      page?.categoryId === category.categoryId && Array.isArray(page.products)) &&
    category.pages.some(page => page.products.length > 0));
  if (!available.some(category => category.categoryId === categoryId)) {
    throw new TypeError("utility browse category has no KFC products");
  }
  const shortcuts = browsePools ? browsePools.slice() : [];
  const used = new SimpleSet();
  for (const choice of browsePools ? [] : BROWSE_POOLS) {
    const category = find(available, item =>
      !used.has(item.categoryId) && choice.names.indexOf(item.title) !== -1 &&
      (!choice.check || flatMap(item.pages, page => page.products).every(choice.check)));
    if (category) {
      used.add(category.categoryId);
      shortcuts.push({ title: choice.label, categoryId: category.categoryId });
    }
  }
  if (!shortcuts.length) shortcuts.push({ title: "Browse KFC packages", categoryId });
  const browse = find(available, category => category.categoryId === categoryId);
  const featured = [];
  const seenProducts = new SimpleSet();
  // This is a bounded browse list from the same authenticated visual snapshot.
  // No typed-query or saved-item state is inferred from the Search icon.
  const browseProducts = flatMap(browse.pages, page => page.products);
  const account = accountDisplayState();
  const queue = account.state === "signed_in" ? queueSnapshot() : null;
  const nativeQueue = account.state === "signed_in" ?
    nativeInstallQueueSnapshot() : null;
  const saved = account.state === "signed_in" ? savedSnapshot() : null;
  const utilityProducts = queue || saved || nativeQueue ? storeSafe ?
    productsFromStoreSafe(storeSafe) : flatMap(available, category =>
      flatMap(category.pages, page => page.products)) : [];
  const cartEntries = [];
  const cartSeen = new SimpleSet();
  function addCartEntry(productId, status) {
    if (cartSeen.has(productId)) return;
    const product = find(utilityProducts, item => item.id === productId);
    if (!product) return;
    cartSeen.add(productId);
    cartEntries.push({ productId, product, status });
  }
  if (nativeQueue?.active) {
    const state = nativeQueue.state;
    addCartEntry(nativeQueue.active, state === "finalizing" ?
      "Finishing install" : state === "transferring" &&
      nativeQueue.progress !== null ?
      `Installing - ${nativeQueue.progress}%` : "Installing");
  }
  if (nativeQueue) for (const entry of nativeQueue.failed)
    if (entry.productId !== nativeQueue.active &&
        !nativeQueue.waiting.some(waiting =>
          waiting.productId === entry.productId))
      addCartEntry(entry.productId, "Queue failed - check console status");
  if (nativeQueue) for (const entry of nativeQueue.waiting)
    addCartEntry(entry.productId, `Queued #${entry.position}`);
  if (queue) for (const item of queue.items) {
    const state = item.phase.charAt(0).toUpperCase() + item.phase.slice(1);
    addCartEntry(item.productId, `${state}${item.phase === "downloading" ?
      ` - ${item.progress}%` : ""}${item.stalled ? " - Stalled" : ""}`);
  }
  const visibleWaiting = nativeQueue?.waiting.some(entry =>
    cartSeen.has(entry.productId)) === true;
  for (const product of browseProducts) {
    if (featured.length === 4) break;
    if (product.packageKind !== "base" || seenProducts.has(product.id) ||
        !PRODUCT.test(product.id)) continue;
    const cover = find(product.media?.images || [], item =>
      item?.type === "GAMEHUB_COVER_ART" && typeof item.url === "string");
    if (!cover) continue;
    try { imageUrl(cover.url); } catch (_) { continue; }
    seenProducts.add(product.id);
    featured.push({ product, cover: cover.url });
  }
  const ids = utilityViewIds();
  const copy = [
    ["search", "Search KFC Store",
      "Search is temporarily unavailable. Browse a category below."],
    ["wishlist", account.state === "signed_in" ? "Saved KFC packages" :
      account.consoleId ? "Console access" : "KFC Store account",
      account.consoleId && account.state !== "signed_in" ?
      account.state === "pending" ?
        "Ask an admin to approve this console and assign its access." :
        account.state === "error" ?
          "Cannot verify console access. Checking again..." :
          "An admin can check this console's access in KFC Shop." :
      account.state !== "signed_in" ?
      account.state === "error" ?
        "Account status is unavailable. Checking again..." :
        account.state === "pending" ?
          "Waiting for account access." :
        account.signedOutComplete ?
          "Signed out on this console. Sign in to see your saved packages." :
          "Sign in to see your saved packages." : !saved ?
      "Saved packages are unavailable. Reopen the Store to retry." :
      saved.items.length ? "Your saved packages. Reopen the Store to refresh." :
      "No saved packages yet."],
    ["cart", "KFC install queue", nativeQueue?.failed.length ?
      "A queued package could not start. Check Downloads/Uploads before retrying." :
      visibleWaiting ?
      "Waiting packages start after the current install finishes." :
      cartEntries.length ?
      "Install activity on this console." :
      !queue && !nativeQueue ?
      "Queue status is unavailable. Reopen the Store to retry." :
      queue && !queue.online ? "The download service is offline." :
      "No installs yet. Browse packages to get started."]
  ];
  return copy.map(([kind, title, description]) => {
    const children = [
      component(`utility-${kind}`, "heading", "SIMPLE-TEXT", 172, 100, 1, 1576, 84,
        { text: title, isFocusable: false, isButton: false, fontSize: "SizeLarge" }),
      component(`utility-${kind}`, "body", "SIMPLE-TEXT", 172, 220, 1, 1576, 100,
        { text: description, isFocusable: false, isButton: false, fontSize: "SizeNormal" })
    ];
    if (kind === "wishlist" && account.consoleId &&
        account.state !== "signed_in") {
      children.push(component("utility-wishlist", "console-id", "SIMPLE-TEXT",
        172, 350, 1, 1500, 60,
        { text: `Console ID: ${account.consoleId}`, isFocusable: false,
          isButton: false, fontSize: "SizeNormal" }));
    }
    if (kind === "cart" && (queue || nativeQueue)) {
      const display = cartEntries.slice(0, 8);
      display.forEach((entry, index) => {
        const x = index % 2 ? 970 : 172;
        const y = 340 + Math.floor(index / 2) * 143;
        const target = `EMS_VIEW:${detailViewId(entry.productId)}`;
        const cover = find(entry.product.media?.images || [], image =>
          image?.type === "GAMEHUB_COVER_ART" && typeof image.url === "string");
        let hasCover = false;
        if (cover) {
          try {
            imageUrl(cover.url);
            children.push(component("utility-cart", `cover-${index}`, "IMAGE",
              x, y, 1, 100, 100,
              { imageUrl: cover.url, altText: text(entry.product.name,
                "product title"), isFocusable: false }));
            hasCover = true;
          } catch (_) { /* Keep the product link when artwork is unavailable. */ }
        }
        const labelX = hasCover ? x + 114 : x;
        const title = component("utility-cart", `item-${index}`, "SIMPLE-TEXT",
          labelX, y, 2, hasCover ? 606 : 720, 64,
          { text: text(entry.product.name, "product title"), isFocusable: true,
            isButton: true, link: target, fontSize: "SizeNormal" });
        title.telemetryData.interactLink = target;
        children.push(title);
        children.push(component("utility-cart", `status-${index}`, "SIMPLE-TEXT",
          labelX, y + 66, 1, hasCover ? 606 : 720, 50,
          { text: entry.status, isFocusable: false,
            isButton: false, fontSize: "SizeNormal" }));
      });
      if (queue?.truncated || cartEntries.length > display.length)
        children.push(component("utility-cart", "more", "SIMPLE-TEXT",
          1120, 930, 1, 620, 44,
          { text: "Showing recent installs", isFocusable: false,
            isButton: false, fontSize: "SizeNormal" }));
    }
    if (kind === "wishlist" && saved) {
      const display = saved.items.map(id => ({ id,
        product: find(utilityProducts, product => product.id === id) }))
        .filter(entry => !!entry.product).slice(0, 8);
      display.forEach((entry, index) => {
        const x = index % 2 ? 970 : 172;
        const y = 340 + Math.floor(index / 2) * 143;
        const cover = find(entry.product.media?.images || [], image =>
          image?.type === "GAMEHUB_COVER_ART" && typeof image.url === "string");
        if (cover) {
          try {
            imageUrl(cover.url);
            children.push(component("utility-wishlist", `cover-${index}`, "IMAGE",
              x, y, 1, 106, 106,
              { imageUrl: cover.url, altText: text(entry.product.name,
                "product title"), isFocusable: false }));
          } catch (_) { /* Keep the product link when artwork is unavailable. */ }
        }
        const target = `EMS_VIEW:${detailViewId(entry.id)}`;
        const title = component("utility-wishlist", `item-${index}`, "SIMPLE-TEXT",
          x + 124, y + 18, 2, 580, 84,
          { text: text(entry.product.name, "product title"), isFocusable: true,
            isButton: true, link: target, fontSize: "SizeNormal" });
        title.telemetryData.interactLink = target;
        children.push(title);
      });
      if (saved.items.length > display.length)
        children.push(component("utility-wishlist", "more", "SIMPLE-TEXT",
          1120, 930, 1, 620, 44,
          { text: "Showing recent saved packages", isFocusable: false,
            isButton: false, fontSize: "SizeNormal" }));
    }
    if (kind === "wishlist" && !account.consoleId &&
        account.state === "signed_out" &&
        nativeLoginArmed()) {
      const anchor = find(browseProducts, product => PRODUCT.test(product.id));
      if (anchor) {
        [["Sign in", loginCategoryId(anchor.id)],
         ["Create account", registerCategoryId(anchor.id)]].forEach((entry, index) => {
          const target = `EMS_CATEGORY:${entry[1]}`;
          const button = component("utility-wishlist", `account-${index}`,
            "SIMPLE-TEXT", 172 + index * 490, 380, 2, 460, 72,
            { text: entry[0], isFocusable: true, isButton: true,
              link: target, fontSize: "SizeNormal" });
          button.telemetryData.interactLink = target;
          children.push(button);
        });
      }
    }
    const links = kind === "search" ? shortcuts :
      [{ title: "Browse KFC packages", categoryId }];
    links.forEach((shortcut, index) => {
      const target = `EMS_CATEGORY:${shortcut.categoryId}`;
      const button = component(`utility-${kind}`, `browse-${index}`, "SIMPLE-TEXT",
        172, (kind === "search" ? 360 :
          (kind === "wishlist" && account.state !== "signed_in" &&
           account.consoleId) ? 520 :
          (kind === "wishlist" && account.state === "signed_out" &&
           nativeLoginArmed()) ? 520 :
          kind === "cart" && cartEntries.length ?
            Math.min(930, 382 + Math.ceil(Math.min(cartEntries.length, 8) / 2) * 143) :
          kind === "wishlist" && saved?.items.length ? 930 : 380) +
          index * 104, 1, 640, 72,
        { text: shortcut.title, isFocusable: true, isButton: true,
          link: target, fontSize: "SizeNormal" });
      button.telemetryData.interactLink = target;
      children.push(button);
    });
    if (kind === "search" && featured.length) {
      children.push(component("utility-search", "featured-heading", "SIMPLE-TEXT",
        910, 330, 1, 838, 48,
        { text: "Featured games", isFocusable: false, isButton: false,
          fontSize: "SizeNormal" }));
      featured.forEach((item, index) => {
        const y = 380 + index * 138;
        const target = `EMS_VIEW:${detailViewId(item.product.id)}`;
        children.push(component("utility-search", `featured-cover-${index}`, "IMAGE",
          910, y, 1, 106, 106,
          { imageUrl: item.cover, altText: text(item.product.name, "product title"),
            isFocusable: false }));
        const button = component("utility-search", `featured-link-${index}`,
          "SIMPLE-TEXT", 1038, y + 12, 2, 710, 84,
          { text: text(item.product.name, "product title"), isFocusable: true,
            isButton: true, link: target, fontSize: "SizeNormal" });
        button.telemetryData.interactLink = target;
        children.push(button);
      });
    }
    const id = ids[kind];
    return {
      id, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
      blueprintId: syntheticUuid(`utility-${kind}`, "blueprint"),
      attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0, offsetZ: 0,
        reportingName: `KFC ${kind}`, fixedExperience: false, fixedVC: false },
      extendedAttributes: { pixelDensity: 2 }, children, hasExperiment: false,
      telemetryData: { emsViewId: id }, criteriaGroups: { text: "" }
    };
  });
}

function nativeActionFallbackViews(categoryId) {
  if (!UUID.test(categoryId || "")) throw new TypeError("invalid KFC fallback category");
  return [
    [NATIVE_SEARCH_ACTION_VIEW, "Search input is unavailable",
      "Browse KFC packages below."],
    [NATIVE_SIGN_IN_ACTION_VIEW, "Sign in to KFC Store",
      "Complete sign-in using the PS5 keyboard. Press Circle to return to the package."]
  ].map(([id, title, message]) => {
    const target = `EMS_CATEGORY:${categoryId}`;
    const browse = component(id, "browse", "SIMPLE-TEXT", 172, 390, 2, 640, 72,
      { text: "Browse packages", isFocusable: true, isButton: true,
        link: target, fontSize: "SizeNormal" });
    browse.telemetryData.interactLink = target;
    return {
      id, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
      blueprintId: syntheticUuid(id, "native-action-fallback-blueprint"),
      attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0,
        offsetZ: 0, reportingName: "KFC action status",
        fixedExperience: false, fixedVC: false },
      extendedAttributes: { pixelDensity: 2 },
      children: [
        component(id, "heading", "SIMPLE-TEXT", 172, 110, 1, 1576, 80,
          { text: title, isFocusable: false, isButton: false,
            fontSize: "SizeLarge" }),
        component(id, "body", "SIMPLE-TEXT", 172, 230, 1, 1576, 100,
          { text: message, isFocusable: false, isButton: false,
            fontSize: "SizeNormal" }),
        browse
      ],
      hasExperiment: false, telemetryData: { emsViewId: id },
      criteriaGroups: { text: "" }
    };
  });
}

function nativeCredentialFormView(productId, mode, actionPage, browseCategoryId) {
  if (!PRODUCT.test(productId) || !UUID.test(browseCategoryId || "") ||
      (mode !== "sign_in" && mode !== "register"))
    throw new TypeError("invalid KFC account form");
  const registering = mode === "register";
  const rolePrefix = registering ? "register" : "login";
  const id = registering ? (actionPage ? registerActionViewId(productId) :
    registerPageViewId(productId)) :
    (actionPage ? loginActionViewId(productId) : loginPageViewId(productId));
  const form = nativeFormDisplayState(mode);
  const x = 520;
  const width = 880;
  if (actionPage) {
    // The system keyboard opens after this action view is fetched. Repeating
    // the form here briefly shows empty controls while native input is still
    // pending, and permits another field press during that transition.
    const waiting = form.phase !== "submitting" &&
      form.phase !== "error" && form.phase !== "complete";
    const progress = form.usernameEntered ? "Username entered  \u00b7  " : "";
    const status = waiting ? progress + (form.phase === "editing" ?
      "Waiting for the PS5 keyboard result..." :
      "Opening the PS5 keyboard...") :
      form.message || (form.phase === "submitting" ?
        (registering ? "Creating your account..." : "Signing in...") :
        form.phase === "complete" ? "Signed in." :
          "Could not complete this request.");
    const help = waiting ?
      "Press Done on the keyboard to return to your form." :
      form.phase === "error" ? "Press Circle to return to your form." :
        "Returning to your game...";
    return {
      id, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
      blueprintId: syntheticUuid(id, "credential-form-blueprint"),
      attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0,
        offsetZ: 0, reportingName: registering ? "KFC Store registration" :
          "KFC Store sign in", fixedExperience: false, fixedVC: false },
      extendedAttributes: { pixelDensity: 2 },
      children: [
        component(id, `${rolePrefix}-heading`, "SIMPLE-TEXT", x, 330, 1,
          width, 84, { text: registering ? "Create a KFC Store account" :
            "Sign in to KFC Store", isFocusable: false, isButton: false,
            fontSize: "SizeLarge" }),
        component(id, `${rolePrefix}-status`, "SIMPLE-TEXT", x, 465, 1,
          width, 72, { text: status, isFocusable: false, isButton: false,
            fontSize: "SizeNormal" }),
        component(id, `${rolePrefix}-help`, "SIMPLE-TEXT", x, 570, 1,
          width, 64, { text: help, isFocusable: false, isButton: false,
            fontSize: "SizeNormal" })
      ],
      hasExperiment: false, telemetryData: { emsViewId: id },
      criteriaGroups: { text: "" }
    };
  }
  const children = [
    component(id, `${rolePrefix}-heading`, "SIMPLE-TEXT", x, 108, 1, width, 84,
      { text: registering ? "Create a KFC Store account" :
        "Sign in to KFC Store", isFocusable: false, isButton: false,
        fontSize: "SizeLarge" }),
    component(id, `${rolePrefix}-help`, "SIMPLE-TEXT", x, 196, 1, width, 64,
      { text: form.phase === "error" ?
          (registering ? "Check the details below, then try again." :
            "Check your sign-in details, then try again.") :
          form.phase === "submitting" ? "Please wait..." :
          form.phase === "editing" ?
            "Waiting for the PS5 keyboard result..." :
            "Select a field with X to use the PS5 keyboard.",
        isFocusable: false, isButton: false, fontSize: "SizeNormal" })
  ];
  function field(role, label, entered, categoryId, y) {
    children.push(component(id, `${rolePrefix}-${role}-label`, "SIMPLE-TEXT",
      x, y - 42, 1, width, 34,
      { text: label, isFocusable: false, isButton: false,
        fontSize: "SizeNormal" }));
    const target = `EMS_CATEGORY:${categoryId}`;
    const value = entered ? (role === "username" ?
      "Username entered  \u00b7  Press X to edit" :
      "\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022  \u00b7  Press X to edit") :
      `Enter ${label.toLowerCase()}`;
    const control = component(id, `${rolePrefix}-${role}`, "SIMPLE-TEXT",
      x, y, 2, width, 64,
      // CSDK maps a focusable SIMPLE-TEXT with a link to a TEXT layout with
      // whileFocusedAction. A BUTTON layout forces a centered pill label and
      // ignores horizontalAlign. TEXT keeps a rectangular focus target and
      // left-aligned field content while preserving the native IME action.
      { text: value, isFocusable: true, isButton: false,
        link: target, fontSize: "SizeNormal", horizontalAlign: "left" });
    control.name = `KFC_${registering ? "REGISTER" : "LOGIN"}_${role.toUpperCase()}`;
    control.telemetryData.interactLink = target;
    children.push(control);
  }
  const firstY = registering ? 292 : 335;
  field("username", "Username", form.usernameEntered,
    registering ? registerActionCategoryId(productId) :
      loginActionCategoryId(productId), firstY);
  field("password", "Password", form.passwordEntered,
    registering ? registerPasswordCategoryId(productId) :
      loginPasswordCategoryId(productId), firstY + 126);
  if (registering) field("confirm", "Confirm password", form.confirmEntered,
    registerConfirmCategoryId(productId), firstY + 252);
  const submitReady = form.usernameEntered && form.passwordEntered &&
    (!registering || form.confirmEntered) &&
    form.phase !== "submitting" && form.phase !== "complete";
  const submitLink = `EMS_CATEGORY:${registering ?
    registerSubmitCategoryId(productId) : loginSubmitCategoryId(productId)}`;
  const submit = component(id, `${rolePrefix}-submit`, "SIMPLE-TEXT",
    x + 225, registering ? 684 : 585, 2, 430, 72,
    { text: form.phase === "submitting" ? "Please wait..." :
        form.phase === "error" ? (registering ? "Retry registration" :
          "Retry sign in") : registering ? "Create account" : "Sign in",
      isFocusable: submitReady, isButton: true,
      link: submitReady ? submitLink : undefined,
      fontSize: "SizeNormal" });
  submit.name = `KFC_${registering ? "REGISTER" : "LOGIN"}_SUBMIT`;
  if (submitReady) submit.telemetryData.interactLink = submitLink;
  children.push(submit);
  const fallback = form.phase === "error" ?
    "Could not complete this request. Review the fields and retry." :
    form.phase === "submitting" ? (registering ?
      "Creating your account..." : "Signing in...") :
    form.phase === "complete" ? (registering ?
      "Account created and signed in." : "Signed in.") :
    actionPage ? "Opening the PS5 keyboard..." :
      "Your password stays hidden on this page.";
  children.push(component(id, `${rolePrefix}-status`, "SIMPLE-TEXT",
    x, registering ? 770 : 675, 1, width, 58,
    { text: form.message || fallback, isFocusable: false, isButton: false,
      fontSize: "SizeNormal" }));
  const otherLink = `EMS_CATEGORY:${registering ?
    loginCategoryId(productId) : registerCategoryId(productId)}`;
  const other = component(id, registering ? "register-sign-in" :
    "login-register", "SIMPLE-TEXT",
    x, registering ? 862 : 770, 2, 430, 70,
    { text: registering ? "Already have an account? Sign in" :
      "Create an account", isFocusable: true, isButton: true,
      link: otherLink, fontSize: "SizeNormal" });
  other.telemetryData.interactLink = otherLink;
  const browseLink = `EMS_CATEGORY:${browseCategoryId}`;
  const browse = component(id, registering ? "register-browse" :
    "login-browse", "SIMPLE-TEXT",
    x + 450, registering ? 862 : 770, 2, 430, 70,
    { text: "Browse packages", isFocusable: true, isButton: true,
      link: browseLink, fontSize: "SizeNormal" });
  browse.telemetryData.interactLink = browseLink;
  children.push(other, browse);
  return {
    id, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(id, "credential-form-blueprint"),
    attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0,
      offsetZ: 0, reportingName: registering ? "KFC Store registration" :
        "KFC Store sign in", fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 }, children,
    hasExperiment: false, telemetryData: { emsViewId: id },
    criteriaGroups: { text: "" }
  };
}

function nativeSignInFormView(productId, actionPage, browseCategoryId) {
  return nativeCredentialFormView(productId, "sign_in", actionPage,
    browseCategoryId);
}

function nativeAccountFormView(productId, kind, actionPage, browseCategoryId) {
  if (!PRODUCT.test(productId) || !UUID.test(browseCategoryId || "") ||
      (kind !== "register" && kind !== "sign_out"))
    throw new TypeError("invalid KFC account form");
  if (kind === "register") return nativeCredentialFormView(productId,
    "register", actionPage, browseCategoryId);
  const registering = false;
  const account = accountDisplayState();
  const signOutComplete = !registering && account.state !== "signed_in";
  const id = registering ? (actionPage ? registerActionViewId(productId) :
    registerPageViewId(productId)) :
    (actionPage ? signOutActionViewId(productId) : signOutPageViewId(productId));
  const actionLink = `EMS_CATEGORY:${registering ?
    registerActionCategoryId(productId) : signOutComplete ?
      loginCategoryId(productId) : signOutActionCategoryId(productId)}`;
  const browseLink = `EMS_CATEGORY:${browseCategoryId}`;
  const canAct = !account.consoleId &&
    (!signOutComplete || nativeLoginArmed());
  const action = component(id, "account-action", "SIMPLE-TEXT",
    172, 410, 2, 660, 86,
    { text: registering ? "Create account" : account.consoleId ?
        "Managed by administrator" : signOutComplete ?
        "Sign in" : "Sign out on this console",
      isFocusable: canAct,
      isButton: canAct, link: canAct ? actionLink : undefined,
      fontSize: "SizeNormal" });
  if (canAct) action.telemetryData.interactLink = actionLink;
  const createLink = `EMS_CATEGORY:${registerCategoryId(productId)}`;
  const create = component(id, "account-create", "SIMPLE-TEXT",
    862, 410, 2, 660, 86,
    { text: "Create account", isFocusable: nativeLoginArmed(),
      isButton: true, link: nativeLoginArmed() ? createLink : undefined,
      fontSize: "SizeNormal" });
  create.telemetryData.interactLink = createLink;
  const browse = component(id, "account-browse", "SIMPLE-TEXT",
    172, 570, 2, 660, 72,
    { text: "Browse packages", isFocusable: true, isButton: true,
      link: browseLink, fontSize: "SizeNormal" });
  browse.telemetryData.interactLink = browseLink;
  return {
    id, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(id, "account-form-blueprint"),
    attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0,
      offsetZ: 0, reportingName: registering ? "KFC Store registration" :
        "KFC Store sign out", fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 },
    children: [
      component(id, "account-heading", "SIMPLE-TEXT", 172, 105, 1, 1576, 84,
        { text: registering ? "Create a KFC Store account" :
          account.consoleId ? "Console access" :
          signOutComplete ? "KFC Store account" : "Sign out of KFC Store",
          isFocusable: false, isButton: false,
          fontSize: "SizeLarge" }),
      component(id, "account-help", "SIMPLE-TEXT", 172, 225, 1, 1576, 130,
        { text: registering ?
          "Enter a username and password in the PS5 keyboard. Passwords must have at least 12 characters. Confirm the password to finish." :
           account.consoleId ?
             `Console ID: ${account.consoleId}. Access is managed by an admin.` :
          signOutComplete ? account.state === "error" ?
            "Account status is unavailable. Sign in to restore access." :
            "Signed out on this console. Sign in or create an account to continue." :
            root?.__kfcStoreSignOutFailedV1 === true ?
              "Could not sign out. Your account is still signed in. Please try again." :
              "This revokes the Store pairing on this console and clears its saved sign-in.",
          isFocusable: false, isButton: false, fontSize: "SizeNormal" }),
      action, ...(signOutComplete && !account.consoleId ? [create] : []), browse
    ],
    hasExperiment: false, telemetryData: { emsViewId: id },
    criteriaGroups: { text: "" }
  };
}

function clearCriteria(record) {
  return record.criteriaGroups ? { ...record, criteriaGroups: { text: "" } } : record;
}

function subscriptionGameTitle(spec) {
  const supplied = text(spec.media?.[0]?.altText, "subscription game title", 200);
  const packageSuffix = /\s+\u2014\s+(?:base|update|dlc)(?:\s|$)/i.exec(supplied);
  const title = packageSuffix ? supplied.slice(0, packageSuffix.index) : supplied;
  if (title.length <= 56) return title;
  const cut = title.lastIndexOf(" ", 53);
  return title.slice(0, cut > 15 ? cut : 53).trim() + "...";
}

function replaceComponents(view, spec, sectionKey = "") {
  const slots = { categories: 0, media: 0, texts: 0 };
  const bannerActions = view.type === "STORE_STANDARD_VIEW" &&
    view.children.some(node => node.componentType === "IMAGE" &&
      Number(node.width) >= 1500 && Number(node.height) >= 300) ?
    view.children.filter(node => node.componentType === "SIMPLE-TEXT" &&
      node.attributes?.isFocusable && Number(node.offsetX) >= 200) : [];
  const bannerAction = bannerActions.length ? bannerActions.reduce((left, right) =>
    Number(left.offsetX) <= Number(right.offsetX) ? left : right) : null;
  const subscriptionBackdrop = sectionKey.indexOf("SUBSCRIPTIONS/") === 0 ?
    find(view.children, node => node.componentType === "IMAGE" &&
      !node.attributes?.isFocusable && Number(node.offsetX) === 0 &&
      Number(node.offsetY) === 0 && Number(node.width) >= 1900 &&
      Number(node.height) >= 600) : null;
  function one(node) {
    if (Array.isArray(node.children) && !node.componentType) {
      return clearCriteria({ ...node, children: node.children.map(one) });
    }
    const type = node.componentType;
    if (["STRAND", "GRID", "IMAGE", "VIDEO", "SIMPLE-TEXT"].indexOf(type) === -1) {
      throw new TypeError(`unsupported Store component ${String(type)}`);
    }
    const attributes = { ...node.attributes, sendAnalyticsImpression: false,
      isAdCapable: false, reportingName: "KFC Store" };
    // Source provider hints belong to the Sony content being replaced. Keep
    // previewLink: GROUP actions drive the original six-slide carousel.
    delete attributes.contentSource;
    delete attributes.externalSource;
    delete attributes.audioDescription;
    const telemetryData = { emsComponentId: node.id, emsZoneId: node.zoneId };
    const result = { ...node, attributes, telemetryData, criteriaGroups: { text: "" } };
    // A large banner has its own title/action column. Inset its eyebrow from
    // the banner top and align it with that column. Ordinary shelf headings
    // stay aligned with the first card inside the native 58px header band.
    if (type === "SIMPLE-TEXT" && !attributes.isFocusable &&
        Number(node.offsetX) === 172 && Number(node.offsetY) === 0 &&
        Number(node.width) >= 1000 && Number(node.height) <= 40) {
      const inset = bannerAction ?
        (subscriptionBackdrop ? 82 : Number(bannerAction.offsetX)) - 172 : 0;
      result.offsetX = Number(node.offsetX) + inset;
      result.offsetY = bannerAction ? 20 : 0;
      result.width = Number(node.width) - inset;
      result.height = 40;
      attributes.fontSize = "SizeLarge";
    }
    if (subscriptionBackdrop && type === "SIMPLE-TEXT" &&
        attributes.isFocusable && Number(node.width) === 346 &&
        Number(node.height) === 72 && Number(node.offsetY) === 506) {
      // Keep both actions on one row inside the dark text side of the banner.
      // The original 346px controls put the second button over bright artwork.
      const browseAction = Number(node.offsetX) === 598;
      result.offsetX = browseAction ? 382 : 82;
      result.width = browseAction ? 340 : 288;
      result.offsetY = 506;
    }
    if (subscriptionBackdrop && type === "SIMPLE-TEXT" &&
        !attributes.isFocusable && Number(node.offsetX) === 236 &&
        Number(node.offsetY) === 358 && Number(node.width) === 574 &&
        Number(node.height) === 84) {
      result.offsetX = 82;
    }
    if (type === "STRAND" || type === "GRID") {
      const category = spec.categories?.[slots.categories++];
      if (!category || !UUID.test(category.categoryId) ||
          !integer(category.totalNumProducts) || category.totalNumProducts < 1 ||
          category.totalNumProducts > 1000) throw new TypeError("missing KFC category slot");
      attributes.categoryId = category.categoryId;
      // A page is a transport unit. A maxResults on a larger category
      // stops the grid from ever asking for its remaining pages.
      if (category.totalNumProducts > 20) delete attributes.maxResults;
      else attributes.maxResults = category.totalNumProducts;
      telemetryData.emsCategoryId = category.categoryId;
      if (type === "STRAND") {
        attributes.title = text(category.title, "KFC shelf title");
        attributes.viewAllLink = `EMS_CATEGORY:${category.viewAllCategoryId || category.categoryId}`;
      } else {
        attributes.isExpandable = true;
        attributes.facetList = [];
        attributes.sortOrderList = [];
        attributes.shouldDisplayFacets = false;
        attributes.shouldDisplaySorts = false;
      }
      delete attributes.priceSourceId;
      delete attributes.priceSourceType;
      return result;
    }
    if (type === "IMAGE" || type === "VIDEO") {
      const media = spec.media?.[slots.media++];
      if (!media) throw new TypeError("missing KFC image slot");
      attributes.imageUrl = imageUrl(media.url);
      attributes.altText = text(media.altText || "KFC Store", "image alt text");
      attributes.audioDescription = attributes.altText;
      if (attributes.isFocusable) {
        attributes.link = link(media.link);
        telemetryData.interactLink = attributes.link;
      } else delete attributes.link;
      delete attributes.videoUrl;
      delete attributes.playVolume;
      delete attributes.videoPlaybackBehavior;
      delete attributes.startTime;
      delete attributes.showAffordance;
      delete attributes.priceSourceId;
      delete attributes.priceSourceType;
      attributes.isProductTile = false;
      attributes.useProductTile = false;
      if (type === "VIDEO") result.componentType = "IMAGE";
      return result;
    }
    const value = spec.texts?.[slots.texts++];
    if (!value) throw new TypeError("missing KFC text slot");
    attributes.text = text(value.text, "KFC Store text", 1000);
    delete attributes.gensenStringId;
    if (attributes.isFocusable) {
      attributes.link = link(value.link);
      telemetryData.interactLink = attributes.link;
    } else delete attributes.link;
    return result;
  }
  const mapped = view.children.map(one);
  const children = subscriptionBackdrop ? mapped.filter((node, index) => {
    const original = view.children[index];
    return original === subscriptionBackdrop ||
      !((original.componentType === "IMAGE" || original.componentType === "VIDEO") &&
        !original.attributes?.isFocusable);
  }) : mapped;
  if (subscriptionBackdrop) {
    children.push(component(view.id, "campaign title", "SIMPLE-TEXT",
      82, 126, 3, 600, 200,
      { text: spec.headline || subscriptionGameTitle(spec), isFocusable: false,
        isButton: false, fontSize: "SizeLarge" }));
  }
  const updated = clearCriteria({ ...view, children });
  for (const key of Object.keys(slots)) {
    if (slots[key] !== (spec[key]?.length || 0)) throw new TypeError(`unused KFC ${key} slots`);
  }
  return updated;
}

function overlayFullExperience(experience, plan, detailViews, storeSafe = null) {
  if (!experience || !Array.isArray(experience.navTree?.items) ||
      !Array.isArray(experience.views) || !plan || typeof plan.sections !== "object" ||
      !Array.isArray(plan.categoryResponses) ||
      !Array.isArray(detailViews?.views) || !Array.isArray(detailViews.detailViewMap) ||
      !Array.isArray(detailViews.confirmationViews)) {
    throw new TypeError("invalid full-experience inputs");
  }
  const categories = new SimpleMap();
  for (const category of plan.categoryResponses) {
    if (!UUID.test(category?.categoryId || "") || categories.has(category.categoryId) ||
        !Array.isArray(category.pages) || !category.pages.length ||
        category.pages[0].categoryId !== category.categoryId) {
      throw new TypeError("invalid full-experience category responses");
    }
    categories.set(category.categoryId, category);
  }
  const originalViews = new SimpleMap(experience.views.map(view => [view.id, view]));
  if (originalViews.size !== experience.views.length) throw new TypeError("duplicate source view ID");
  const updatedViews = new SimpleMap();
  const visited = new SimpleSet();
  const navItems = experience.navTree.items.map(tab => {
    if (!Array.isArray(tab.items)) throw new TypeError("Store tab lacks sections");
    const sections = tab.items.map(section => {
      const key = `${tab.slug}/${section.slug}`;
      const spec = plan.sections[key];
      if (!spec) throw new TypeError(`missing campaign for ${key}`);
      if (visited.has(key)) throw new TypeError(`duplicate Store section ${key}`);
      visited.add(key);
      if (!Array.isArray(section.links) || section.links.length !== 1) {
        throw new TypeError(`unsupported links for ${key}`);
      }
      const target = /^EMS_VIEW:([0-9a-f-]{36})$/i.exec(section.links[0].link || "");
      const source = target && originalViews.get(target[1]);
      if (!source || !Array.isArray(source.children)) throw new TypeError(`missing view for ${key}`);
      if (updatedViews.has(source.id)) throw new TypeError("a view is shared by multiple sections");
      updatedViews.set(source.id, replaceComponents(source, spec, key));
      return clearCriteria({ ...section, ...(spec.sectionName ?
        { name: text(spec.sectionName, "section name", 100) } : {}),
        links: section.links.map(clearCriteria) });
    });
    return clearCriteria({ ...tab, items: sections });
  });
  if (visited.size !== Object.keys(plan.sections).length) throw new TypeError("unused campaign sections");
  if (updatedViews.size !== originalViews.size) throw new TypeError("unmapped original Store views");
  const allViews = experience.views.map(view => updatedViews.get(view.id) || view);
  const allIds = new SimpleSet(allViews.map(view => view.id));
  for (const view of detailViews.views) {
    if (!UUID.test(view?.id || "") || allIds.has(view.id) ||
        view.type !== "STORE_STANDARD_VIEW") throw new TypeError("invalid or colliding detail view");
    allIds.add(view.id);
    allViews.push(view);
  }
  if (detailViews.confirmationViews.length !== detailViews.views.length) {
    throw new TypeError("invalid confirmation view count");
  }
  for (const view of detailViews.confirmationViews) {
    if (!UUID.test(view?.id || "") || allIds.has(view.id) ||
        view.type !== "STORE_STANDARD_VIEW") {
      throw new TypeError("invalid or colliding confirmation view");
    }
    allIds.add(view.id);
    allViews.push(view);
  }
  const utilityViews = buildUtilityViews(plan.utilityCategoryId ||
    plan.categoryResponses[0]?.categoryId, plan.categoryResponses, storeSafe, plan.browsePools);
  for (const view of utilityViews) {
    if (allIds.has(view.id)) throw new TypeError("utility view ID collides with Store view");
    allIds.add(view.id);
    allViews.push(view);
  }
  const actionFallbackViews = nativeActionFallbackViews(plan.utilityCategoryId ||
    plan.categoryResponses[0]?.categoryId);
  for (const view of actionFallbackViews) {
    if (allIds.has(view.id)) throw new TypeError("native action view ID collides");
    allIds.add(view.id);
    allViews.push(view);
  }
  const map = detailViews.detailViewMap;
  if (map.length !== detailViews.views.length ||
      new SimpleSet(map.map(pair => pair.productId)).size !== map.length ||
      new SimpleSet(map.map(pair => pair.viewId)).size !== map.length ||
      map.some(pair => !PRODUCT.test(pair.productId) ||
        !allIds.has(pair.viewId) || pair.viewId !== detailViewId(pair.productId))) {
    throw new TypeError("invalid detail view map");
  }
  for (const pair of map) {
    const detail = find(detailViews.views, view => view.id === pair.viewId);
    const confirmationId = confirmationViewId(pair.productId);
    const confirmation = find(detailViews.confirmationViews,
      view => view.id === confirmationId);
    const cta = find(detail?.children || [], child => child.name === "KFC install-cta");
    const signIn = find(detail?.children || [],
      child => child.name === "KFC_STORE_SIGN_IN");
    const unavailable = find(detail?.children || [],
      child => child.name === "KFC sign-in-unavailable");
    const awaiting = find(detail?.children || [],
      child => child.name === "KFC console-access-pending");
    const back = find(confirmation?.children || [],
      child => child.name === "KFC confirmation-back");
    const installValid = !!cta && cta.id ===
      `${syntheticUuid(pair.productId, "install-cta-component")}-001-en-GB` &&
      cta.attributes?.link === `EMS_VIEW:${confirmationId}` &&
      cta.attributes?.isFocusable === true && cta.attributes?.isButton === true;
    const installInertValid = !!cta && cta.id ===
      `${syntheticUuid(pair.productId, "install-cta-component")}-001-en-GB` &&
      cta.attributes?.isFocusable === false &&
      cta.attributes?.isButton === false && !cta.attributes?.link;
    const signInValid = !!signIn && signIn.id ===
      `${syntheticUuid(pair.productId, "store-sign-in-component")}-001-en-GB` &&
      signIn.attributes?.link === `EMS_CATEGORY:${loginCategoryId(pair.productId)}` &&
      signIn.attributes?.isFocusable === true && signIn.attributes?.isButton === true;
    const unavailableValid = !!unavailable &&
      unavailable.attributes?.isFocusable === false &&
      unavailable.attributes?.isButton === false && !unavailable.attributes?.link;
    const awaitingValid = !!awaiting && awaiting.id ===
      `${syntheticUuid(pair.productId, "console-access-pending-component")}-001-en-GB` &&
      awaiting.attributes?.isFocusable === false &&
      awaiting.attributes?.isButton === false && !awaiting.attributes?.link;
    if (!confirmation ||
        Number(installValid) + Number(installInertValid) +
        Number(signInValid) + Number(unavailableValid) +
        Number(awaitingValid) !== 1 ||
        back?.attributes?.link !== `EMS_VIEW:${pair.viewId}`) {
      throw new TypeError("invalid KFC install review route");
    }
  }
  const usedCategories = new SimpleSet();
  const allowedViews = new SimpleSet(allViews.map(view => view.id));
  const accountCategories = new SimpleSet();
  for (const pair of map) {
    accountCategories.add(loginCategoryId(pair.productId));
    accountCategories.add(registerCategoryId(pair.productId));
  }
  function checkLinks(node) {
    if (Array.isArray(node.children) && !node.componentType) {
      node.children.forEach(checkLinks);
      return;
    }
    const attributes = node.attributes || {};
    if (node.componentType === "STRAND" || node.componentType === "GRID") {
      if (!categories.has(attributes.categoryId)) throw new TypeError("category slot lacks response pages");
      usedCategories.add(attributes.categoryId);
    }
    for (const target of [attributes.link, attributes.viewAllLink]) {
      if (!target) continue;
      const normalized = link(target);
      const id = normalized.split(":")[1];
      if (normalized.slice(0, 9) === "EMS_VIEW:" && !allowedViews.has(id)) {
        throw new TypeError(`creative link has no Store view: ${normalized}`);
      }
      if (normalized.slice(0, 13) === "EMS_CATEGORY:") {
        if (!categories.has(id) && !accountCategories.has(id))
          throw new TypeError("creative link has no KFC category");
        if (categories.has(id)) usedCategories.add(id);
      }
    }
  }
  allViews.slice(0, experience.views.length).forEach(view => view.children.forEach(checkLinks));
  utilityViews.forEach(view => view.children.forEach(checkLinks));
  if (usedCategories.size !== categories.size) throw new TypeError("unused KFC category responses");
  let arrangedNavItems = navItems;
  const layout = plan.nativeStoreLayout;
  if (layout?.version === 1 && Array.isArray(layout.tabs) &&
      Array.isArray(layout.sections)) {
    const arranged = [];
    for (const tabSetting of layout.tabs) {
      if (!tabSetting?.visible) continue;
      const sourceTab = find(navItems, tab => tab.slug === tabSetting.id);
      if (!sourceTab) continue;
      const items = [];
      for (const sectionSetting of layout.sections) {
        if (!sectionSetting?.visible ||
            sectionSetting.key.indexOf(`${tabSetting.id}/`) !== 0) continue;
        const slug = sectionSetting.key.slice(tabSetting.id.length + 1);
        const section = find(sourceTab.items, item => item.slug === slug);
        if (section) items.push(section);
      }
      if (items.length) arranged.push({ ...sourceTab,
        name: text(tabSetting.label, "tab label", 40), items });
    }
    if (arranged.length) arrangedNavItems = arranged;
  }
  return {
    ...experience,
    navTree: { ...experience.navTree, items: arrangedNavItems },
    views: allViews
  };
}

// These names describe only data present in the KFC projection. The source
// Store tabs and geometry stay untouched, but Sony commerce claims such as
// discounts, pre-orders, subscriptions, and free-to-play are not repeated.
const DRAFT_SECTION_NAMES = {
  "LATEST/LATESTNAVMUSTSEE": "KFC highlights",
  "LATEST/LATESTBILLBOARDAD": "Featured game",
  "LATEST/LATESTTOP10": "Featured games",
  "LATEST/LATESTNAVWHATSHOT": "Explore games",
  "LATEST/LATESTBYP": "More to explore",
  "LATEST/LATESTNAVFEATURED": "Selected games",
  "LATEST/LATESTCOLLAPLTV": "Browse KFC Store",
  "LATEST/LATESTUPSELLRECS": "More games",
  "LATEST/LATESTNAVNEW": "Game library",
  "LATEST/PRE-ORDERS": "PS5 packages",
  "LATEST/LATESTNAVEXPAND": "Add-ons",
  "LATEST/LATESTNAVTRENDING": "PS4 games",
  "LATEST/LATESTNAVLINKS": "Browse all",
  "CLLCTNS/CLLCTNSNAVFEAT": "KFC collections",
  "CLLCTNS/CLLCTNSNAVCURTDPS": "Game collections",
  "CLLCTNS/CLLCTNSNAVEDIT": "Spotlight",
  "CLLCTNS/CLLCTNSNAVSOON": "PS5 games",
  "CLLCTNS/CLLCTNSNAVFTP": "Explore games",
  "CLLCTNS/GAME_DEMO": "Additional content",
  "CLLCTNS/CLLCTNSNAVLINKS": "Browse all",
  "DEALS/DEALSNAVFEATURED": "Featured games",
  "DEALS/DEALSNAVTOP": "KFC picks",
  "DEALS/DEALSCOLLAPLTV": "More packages",
  "DEALS/DEALSNAVPLUS": "Game updates",
  "DEALS/ALL_DEALS": "All packages",
  "DEALS/DEALSNAVLINKS": "Browse all",
  "SUBSCRIPTIONS/SUBSPLUSINTRO": "KFC Store",
  "SUBSCRIPTIONS/UBISOFT+": "Play on PS5",
  "SUBSCRIPTIONS/GTA+": "PS4 library",
  "SUBSCRIPTIONS/SUBSEAINTRO": "Expand your library",
  "SUBSCRIPTIONS/SUBSGAMECAT": "PS5 games",
  "SUBSCRIPTIONS/SUBSMONTHLY": "Game add-ons",
  "SUBSCRIPTIONS/SUBSNAVLINKS": "Browse all",
  "BROWSE/BROWSEBYMOODGENRE": "Discover games",
  "BROWSE/BROWSE": "All packages"
};

const DRAFT_SHELVES = {
  "LATEST/LATESTNAVMUSTSEE": { pool: "base", title: "KFC highlights", limit: 12 },
  "LATEST/LATESTBILLBOARDAD": { pool: "base", title: "Featured game", offset: 12, limit: 1 },
  "LATEST/LATESTTOP10": { pool: "base", title: "Featured games", limit: 12 },
  "LATEST/LATESTNAVWHATSHOT": { pool: "base", title: "Explore games", offset: 12, limit: 24 },
  "LATEST/LATESTBYP": { pool: "ps5", title: "PS5 games" },
  "LATEST/LATESTNAVFEATURED": { pool: "base", title: "Selected games", offset: 36, limit: 12 },
  "LATEST/LATESTCOLLAPLTV": { pool: "all", title: "Browse KFC Store" },
  "LATEST/LATESTUPSELLRECS": { pool: "base", title: "More games to explore", offset: 48, limit: 12 },
  "LATEST/LATESTNAVNEW": { pool: "base", title: "Game library" },
  "LATEST/PRE-ORDERS": { pool: "ps5", title: "PS5 packages" },
  "LATEST/LATESTNAVEXPAND": { pool: "dlc", title: "Game add-ons" },
  "LATEST/LATESTNAVTRENDING": { pool: "ps4", title: "PS4 games" },
  "LATEST/LATESTNAVLINKS": { pool: "all", title: "Browse all" },
  "CLLCTNS/CLLCTNSNAVFEAT": { pool: "base", title: "KFC collections", offset: 12, limit: 12 },
  "CLLCTNS/CLLCTNSNAVCURTDPS": { pool: "base", title: "Game collections", offset: 24, limit: 24 },
  "CLLCTNS/CLLCTNSNAVEDIT": { pool: "base", title: "Spotlight", offset: 48, limit: 12 },
  "CLLCTNS/CLLCTNSNAVSOON": { pool: "ps5", title: "More PS5 games", offset: 12, limit: 12 },
  "CLLCTNS/CLLCTNSNAVFTP": { pool: "base", title: "Explore games", offset: 60, limit: 24 },
  "CLLCTNS/GAME_DEMO": { pool: "extras", title: "Additional content" },
  "CLLCTNS/CLLCTNSNAVLINKS": { pool: "all", title: "Browse all" },
  "DEALS/DEALSNAVFEATURED": { pool: "base", title: "Featured games", offset: 24, limit: 12 },
  "DEALS/DEALSNAVTOP": { pool: "base", title: "KFC picks", offset: 36, limit: 12 },
  "DEALS/DEALSCOLLAPLTV": { pool: "all", title: "More packages", offset: 24, limit: 24 },
  "DEALS/DEALSNAVPLUS": { pool: "update", title: "Game updates" },
  "DEALS/ALL_DEALS": { pool: "all", title: "All KFC packages" },
  "DEALS/DEALSNAVLINKS": { pool: "all", title: "Browse all" },
  "SUBSCRIPTIONS/SUBSPLUSINTRO": { pool: "base", title: "KFC Store", limit: 24 },
  "SUBSCRIPTIONS/UBISOFT+": { pool: "ps5", title: "PS5 packages" },
  "SUBSCRIPTIONS/GTA+": { pool: "ps4", title: "PS4 games" },
  "SUBSCRIPTIONS/SUBSEAINTRO": { pool: "base", title: "Expand your library", offset: 48, limit: 24 },
  "SUBSCRIPTIONS/SUBSGAMECAT": { pool: "ps5", title: "PS5 game library" },
  "SUBSCRIPTIONS/SUBSMONTHLY": { pool: "dlc", title: "Game add-ons" },
  "SUBSCRIPTIONS/SUBSNAVLINKS": { pool: "all", title: "Browse all" },
  "BROWSE/BROWSEBYMOODGENRE": { pool: "base", title: "Discover games", offset: 36, limit: 24 },
  "BROWSE/BROWSE": { pool: "all", title: "All KFC packages" }
};

function rotateTake(items, offset, limit) {
  const count = Math.min(items.length, limit || items.length);
  const start = (offset || 0) % items.length;
  const result = [];
  for (let i = 0; i < count; ++i) result.push(items[(start + i) % items.length]);
  return result;
}

function eligibleSectionProducts(products, configured) {
  const ids = configured?.excludedProductIds;
  if (ids === undefined || ids === null ||
      (Array.isArray(ids) && !ids.length)) return products;
  if (!Array.isArray(ids) || ids.length > 50 ||
      new SimpleSet(ids).size !== ids.length ||
      ids.some(id => !PRODUCT.test(id) ||
        !products.some(product => product.id === id) ||
        (configured?.pinnedProductIds || []).indexOf(id) !== -1 ||
        configured?.featuredProductId === id)) {
    throw new TypeError("invalid KFC section exclusions");
  }
  const excluded = new SimpleSet(ids);
  const eligible = products.filter(product => !excluded.has(product.id));
  if (!eligible.length) throw new TypeError("KFC section has no eligible products");
  return eligible;
}

function draftShelf(products, key, ordinal, configured) {
  const recipe = DRAFT_SHELVES[key] ||
    { pool: "base", title: "KFC games", offset: configured ? 0 : ordinal * 5, limit: 12 };
  const eligible = eligibleSectionProducts(products, configured);
  const base = eligible.filter(product => product.packageKind === "base");
  const pools = {
    all: eligible,
    base,
    ps5: base.filter(product => (product.targetPlatforms || []).indexOf("PS5") !== -1),
    ps4: base.filter(product => (product.targetPlatforms || []).indexOf("PS4") !== -1),
    dlc: eligible.filter(product => product.packageKind === "dlc"),
    update: eligible.filter(product => product.packageKind === "update"),
    extras: eligible.filter(product =>
      ["dlc", "update"].indexOf(product.packageKind) !== -1)
  };
  const customPool = configured?.pool && configured.pool !== "auto";
  let selected = pools[customPool ? configured.pool : recipe.pool];
  const noMatches = !selected?.length && (customPool || recipe.pool !== "base");
  let title = recipe.title;
  if (!selected || !selected.length) {
    // The original view still needs complete backing data even when its
    // navigation item is hidden. Do not present this fallback as a match.
    selected = base.length ? base : eligible;
    title = base.length ? "KFC games" : "KFC packages";
  }
  const byId = new SimpleMap(products.map(product => [product.id, product]));
  const pinned = (configured?.pinnedProductIds || []).map(id => byId.get(id)).filter(Boolean);
  if ((noMatches || !configured?.includeNew) && pinned.length) selected = pinned;
  else if (pinned.length) selected = pinned.concat(selected.filter(product =>
    !pinned.some(item => item.id === product.id)));
  return { title: configured?.title || title, empty: !!noMatches && !pinned.length,
    products: rotateTake(selected, pinned.length || customPool ? 0 : recipe.offset || 0,
      configured?.limit || (customPool ? null : recipe.limit)) };
}

const PROMO_SIZES = [
  { type: "PROMO_HERO", width: 1920, height: 1080 },
  { type: "PROMO_FEATURE", width: 772, height: 294 },
  { type: "PROMO_THUMBNAIL", width: 236, height: 133 },
  { type: "PROMO_PANEL", width: 1576, height: 600 },
  { type: "PROMO_BROWSE", width: 370, height: 209 }
];

function productImage(product, type) {
  return find(product.media?.images || [], item => item?.type === type &&
    typeof item.url === "string" && item.url.length > 0);
}

function exactArtwork(product, width, height) {
  const artwork = product.campaignArtwork;
  if (artwork?.version !== 2 || !artwork.bySize) return null;
  const url = artwork.bySize[`${width}x${height}`];
  return typeof url === "string" && url ? { url } : null;
}

function promoTypeForSlot(node) {
  const width = Number(node.width);
  const height = Number(node.height);
  if (!isFinite(width) || !isFinite(height) || width <= 0 || height <= 0) return null;
  const ratio = width / height;
  let best = null;
  let bestScore = Infinity;
  for (const size of PROMO_SIZES) {
    const ratioDifference = Math.abs(Math.log(ratio / (size.width / size.height)));
    if (ratioDifference > 0.3) continue;
    const score = Math.abs(Math.log(width / size.width)) +
      Math.abs(Math.log(height / size.height));
    if (score < bestScore) { best = size.type; bestScore = score; }
  }
  return best;
}

function draftGroupProducts(view, products, cursor, featured, curated) {
  const groups = view.extendedAttributes?.groups || {};
  const names = Object.keys(groups).filter(name => Array.isArray(groups[name])).sort();
  const promoted = products.filter(product =>
    product.campaignArtwork?.version === 2 || PROMO_SIZES.some(size =>
      !!productImage(product, size.type)));
  const pool = !curated && promoted.length ? promoted : products;
  const byGroup = {};
  const byZone = new SimpleMap();
  names.forEach((name, index) => {
    const product = featured && index === 0 ? featured :
      pool[(cursor + index) % pool.length];
    byGroup[name] = product;
    groups[name].forEach(zoneId => {
      if (byZone.has(zoneId)) throw new TypeError("Store carousel groups share a zone");
      byZone.set(zoneId, product);
    });
  });
  return function (node) {
    const preview = /^GROUP:(group[0-9]+)$/.exec(node.attributes?.previewLink || "");
    return preview && byGroup[preview[1]] || byZone.get(node.zoneId);
  };
}

const V2_ID = /^[a-z][a-z0-9-]{0,39}$/;
const V2_TYPES = ["hero", "banner", "shelf", "grid"];
const V2_WIDTHS = ["full", "half", "third"];
const V2_HEIGHTS = ["compact", "standard", "tall"];
const V2_ARTWORK = ["auto", "campaign", "hero", "cover"];
const V2_POOLS = ["auto", "all", "base", "ps5", "ps4", "update", "dlc", "extras"];
// The synthetic v2 views use new geometry that has not matched the captured
// native Store on console. Keep the stock Store composition until a separate
// console-verified renderer is available. A v2-only response still receives
// the default stock layout, so a server mismatch cannot break the Store view.
// A cold Store trial may explicitly opt into flexible geometry after its
// adapter has accepted the v2 projection. Ordinary and stock-slot Store
// paths retain their existing behavior.
function syntheticV2SceneEnabled() {
  return root?.__kfcStoreEnableV2VisualTrialV1 === true;
}

function v2ExactKeys(value, keys) {
  return !!value && typeof value === "object" && !Array.isArray(value) &&
    Object.keys(value).length === keys.length &&
    keys.every(key => Object.prototype.hasOwnProperty.call(value, key));
}

function v2Copy(value, max) {
  return typeof value === "string" && value.length <= max &&
    value === value.trim() && !/[\u0000-\u001f\u007f-\u009f]/.test(value);
}

function v2Utf8Bytes(value) {
  let count = 0;
  for (let index = 0; index < value.length; ++index) {
    const code = value.charCodeAt(index);
    if (code < 0x80) ++count;
    else if (code < 0x800) count += 2;
    else if (code >= 0xd800 && code <= 0xdbff &&
      index + 1 < value.length &&
      value.charCodeAt(index + 1) >= 0xdc00 &&
      value.charCodeAt(index + 1) <= 0xdfff) {
      count += 4;
      ++index;
    } else count += 3;
  }
  return count;
}

function validateV2Layout(layout, products) {
  if (!v2ExactKeys(layout, ["version", "tabs"]) ||
      layout.version !== 2 || !Array.isArray(layout.tabs) ||
      layout.tabs.length < 1 || layout.tabs.length > 12 ||
      v2Utf8Bytes(JSON.stringify(layout)) > 65536) {
    throw new TypeError("invalid native Store v2 layout");
  }
  const known = new SimpleSet(products.map(product => product.id));
  const tabIds = new SimpleSet();
  let totalSections = 0;
  let visibleTabs = 0;
  for (const tab of layout.tabs) {
    if (!v2ExactKeys(tab, ["id", "label", "visible", "sections"]) ||
        typeof tab.id !== "string" || !V2_ID.test(tab.id) ||
        tabIds.has(tab.id) || !v2Copy(tab.label, 40) || !tab.label ||
        typeof tab.visible !== "boolean" ||
        !Array.isArray(tab.sections) || tab.sections.length < 1 ||
        tab.sections.length > 20) {
      throw new TypeError("invalid native Store v2 tab");
    }
    tabIds.add(tab.id);
    if (tab.visible) ++visibleTabs;
    const sectionIds = new SimpleSet();
    let visibleSections = 0;
    totalSections += tab.sections.length;
    for (const section of tab.sections) {
      if (!v2ExactKeys(section, ["id", "type", "title", "headline",
            "summary", "visible", "layout", "featuredProductId",
            "artworkMode", "pool", "pinnedProductIds", "excludedProductIds",
            "includeNew", "limit"]) ||
          typeof section.id !== "string" || !V2_ID.test(section.id) ||
          sectionIds.has(section.id) ||
          V2_TYPES.indexOf(section.type) === -1 ||
          !v2Copy(section.title, 80) || !section.title ||
          !v2Copy(section.headline, 80) ||
          !v2Copy(section.summary, 280) ||
          typeof section.visible !== "boolean" ||
          !v2ExactKeys(section.layout, ["width", "height", "columns"]) ||
          V2_WIDTHS.indexOf(section.layout.width) === -1 ||
          V2_HEIGHTS.indexOf(section.layout.height) === -1 ||
          !integer(section.layout.columns) ||
          section.layout.columns < 2 || section.layout.columns > 6 ||
          V2_ARTWORK.indexOf(section.artworkMode) === -1 ||
          V2_POOLS.indexOf(section.pool) === -1 ||
          typeof section.includeNew !== "boolean" ||
          !(section.limit === null ||
            integer(section.limit) && section.limit >= 1 &&
              section.limit <= 100) ||
          typeof section.featuredProductId !== "string" ||
          (section.featuredProductId &&
            !known.has(section.featuredProductId)) ||
          !Array.isArray(section.pinnedProductIds) ||
          section.pinnedProductIds.length > 12 ||
          !Array.isArray(section.excludedProductIds) ||
          section.excludedProductIds.length > 50 ||
          new SimpleSet(section.pinnedProductIds).size !==
            section.pinnedProductIds.length ||
          new SimpleSet(section.excludedProductIds).size !==
            section.excludedProductIds.length ||
          section.pinnedProductIds.some(id => !known.has(id)) ||
          section.excludedProductIds.some(id => !known.has(id)) ||
          section.excludedProductIds.some(id =>
            id === section.featuredProductId ||
            section.pinnedProductIds.indexOf(id) !== -1) ||
          section.excludedProductIds.length >= products.length ||
          (tab.visible && section.visible && !section.includeNew &&
            !section.pinnedProductIds.length)) {
        throw new TypeError("invalid native Store v2 section");
      }
      sectionIds.add(section.id);
      if (section.visible) ++visibleSections;
    }
    if (tab.visible && !visibleSections)
      throw new TypeError("visible v2 tab has no visible sections");
  }
  if (!visibleTabs || totalSections > 96)
    throw new TypeError("native Store v2 layout exceeds its limits");
  return layout;
}

// V1 describes the published Store slots and product rules, but carries no
// panel geometry. On a cold profile, make a bounded visual approximation from
// those validated slots so the inline renderer can show artwork without an
// active v2 projection. This does not change the saved layout or enable any
// product action. A real v2 projection always takes precedence.
function v2VisualId(value, ordinal) {
  const slug = String(value).toLowerCase().replace(/[^a-z0-9-]/g, "-")
    .replace(/-+/g, "-").replace(/^-|-$/g, "");
  const base = /^[a-z]/.test(slug) ? slug : "slot-" + slug;
  return base.slice(0, 35) + "-" + ordinal;
}

function v1VisualType(tabId, sectionKey) {
  const slot = sectionKey.slice(tabId.length + 1);
  if (slot === "LATESTNAVMUSTSEE") return "hero";
  if (slot === tabId || /BYMOODGENRE/i.test(slot)) return "grid";
  return /NAV(?:WHATSHOT|FEATURED|FEAT|CURT|EDIT|FTP|TOP)|BILLBOARD|PROMO|SPOTLIGHT|CAMPAIGN/i
    .test(slot) ? "banner" : "shelf";
}

function deriveV2VisualLayoutFromV1(layout, products) {
  if (!v2ExactKeys(layout, ["version", "tabs", "sections"]) ||
      layout.version !== 1 || !Array.isArray(layout.tabs) ||
      !Array.isArray(layout.sections) || layout.tabs.length < 1 ||
      layout.tabs.length > 12 || layout.sections.length < 1 ||
      layout.sections.length > 96 ||
      v2Utf8Bytes(JSON.stringify(layout)) > 65536)
    throw new TypeError("invalid native Store v1 visual layout");
  const tabs = [];
  const sourceIds = new SimpleSet();
  const sectionKeys = new SimpleSet();
  for (let index = 0; index < layout.tabs.length; ++index) {
    const tab = layout.tabs[index];
    if (!v2ExactKeys(tab, ["id", "label", "visible"]) ||
        typeof tab.id !== "string" ||
        !/^[A-Za-z0-9][A-Za-z0-9_+.-]{0,39}$/.test(tab.id) ||
        sourceIds.has(tab.id) || !v2Copy(tab.label, 40) ||
        !tab.label || typeof tab.visible !== "boolean")
      throw new TypeError("invalid native Store v1 visual tab");
    sourceIds.add(tab.id);
    tabs.push({ id: v2VisualId(tab.id, index + 1), label: tab.label,
      visible: tab.visible, sections: [] });
  }
  for (let index = 0; index < layout.sections.length; ++index) {
    const section = layout.sections[index];
    const slash = section && typeof section.key === "string" ?
      section.key.indexOf("/") : -1;
    const tabId = slash > 0 ? section.key.slice(0, slash) : "";
    const sourceTab = find(layout.tabs, tab => tab.id === tabId);
    const tabIndex = sourceTab ? layout.tabs.indexOf(sourceTab) : -1;
    if (!v2ExactKeys(section, ["key", "title", "visible",
          "featuredProductId", "headline", "summary", "artworkMode",
          "pool", "pinnedProductIds", "excludedProductIds", "includeNew",
          "limit"]) || slash < 1 ||
        section.key.indexOf("/", slash + 1) !== -1 ||
        !/^[A-Za-z0-9][A-Za-z0-9_+.-]{0,39}$/.test(
          section.key.slice(slash + 1)) ||
        sectionKeys.has(section.key) || tabIndex < 0 ||
        !v2Copy(section.title, 80) || !section.title ||
        !v2Copy(section.headline, 80) || !v2Copy(section.summary, 280) ||
        typeof section.visible !== "boolean" ||
        !Array.isArray(section.pinnedProductIds) ||
        !Array.isArray(section.excludedProductIds) ||
        typeof section.includeNew !== "boolean")
      throw new TypeError("invalid native Store v1 visual section");
    sectionKeys.add(section.key);
    const type = v1VisualType(tabId, section.key);
    tabs[tabIndex].sections.push({
      id: v2VisualId(section.key.slice(slash + 1), index + 1),
      type,
      title: section.title, headline: section.headline,
      summary: section.summary, visible: section.visible,
      layout: { width: "full", height: type === "grid" ? "standard" :
        "compact", columns: 4 },
      featuredProductId: section.featuredProductId,
      artworkMode: section.artworkMode, pool: section.pool,
      pinnedProductIds: section.pinnedProductIds.slice(),
      excludedProductIds: section.excludedProductIds.slice(),
      includeNew: section.includeNew, limit: section.limit
    });
  }
  return validateV2Layout({ version: 2, tabs }, products);
}

function selectV2Products(section, products) {
  const eligible = products.filter(product =>
    section.excludedProductIds.indexOf(product.id) === -1);
  const base = eligible.filter(product => product.packageKind === "base");
  const pool = section.pool === "auto" ?
    (section.type === "grid" ? "all" : "base") : section.pool;
  const matches = pool === "all" ? eligible :
    pool === "base" ? base :
    pool === "extras" ? eligible.filter(product =>
      product.packageKind !== "base") :
    pool === "ps5" || pool === "ps4" ? base.filter(product =>
      (product.targetPlatforms || []).indexOf(pool.toUpperCase()) !== -1) :
    eligible.filter(product => product.packageKind === pool);
  const byId = new SimpleMap(products.map(product => [product.id, product]));
  const pinned = section.pinnedProductIds.map(id => byId.get(id));
  const selected = section.includeNew ? pinned.concat(matches.filter(product =>
    section.pinnedProductIds.indexOf(product.id) === -1)) : pinned;
  const limit = section.limit ||
    (section.type === "hero" || section.type === "banner" ? 1 : selected.length);
  const items = selected.slice(0, limit);
  if (!items.length) return null;
  const featured = byId.get(section.featuredProductId) || items[0];
  return { items, featured };
}

function packV2Rows(tabId, sections) {
  const rows = [];
  let entries = [];
  let used = 0;
  function finish() {
    if (!entries.length) return;
    const key = tabId + "/" + entries.map(item =>
      item.entry.setting.id).join("+");
    rows.push({ key, viewId: syntheticUuid(key, "v2-row-view"),
      title: entries.map(item => item.entry.setting.title).join(" / ")
        .slice(0, 100), entries });
    entries = [];
    used = 0;
  }
  for (const entry of sections) {
    const span = ({ full: 6, half: 3, third: 2 })[entry.setting.layout.width];
    if (used + span > 6) finish();
    entries.push({ entry, start: used, span });
    used += span;
    if (used === 6) finish();
  }
  finish();
  return rows;
}

function v1VisualSlots(source, derived, products) {
  if (JSON.stringify(deriveV2VisualLayoutFromV1(source, products)) !==
      JSON.stringify(derived))
    throw new TypeError("native Store v1 visual slots changed");
  const tabIds = new SimpleMap(source.tabs.map((tab, index) =>
    [tab.id, derived.tabs[index].id]));
  const slots = new SimpleMap();
  for (let index = 0; index < source.sections.length; ++index) {
    const section = source.sections[index];
    const slash = section.key.indexOf("/");
    const tabId = tabIds.get(section.key.slice(0, slash));
    const id = v2VisualId(section.key.slice(slash + 1), index + 1);
    slots.set(tabId + "/" + id, { key: section.key, section,
      ordinal: index });
  }
  return slots;
}

function selectV1VisualProducts(slot, products) {
  const section = slot.section;
  const recipe = DRAFT_SHELVES[slot.key] ||
    { pool: "base", offset: slot.ordinal * 5, limit: 12 };
  const eligible = eligibleSectionProducts(products, section);
  const base = eligible.filter(product => product.packageKind === "base");
  const pool = section.pool === "auto" ? recipe.pool : section.pool;
  const automatic = pool === "all" ? eligible :
    pool === "base" ? base :
    pool === "ps5" || pool === "ps4" ? base.filter(product =>
      (product.targetPlatforms || []).indexOf(pool.toUpperCase()) !== -1) :
    pool === "extras" ? eligible.filter(product =>
      product.packageKind === "update" || product.packageKind === "dlc") :
    eligible.filter(product => product.packageKind === pool);
  const byId = new SimpleMap(products.map(product => [product.id, product]));
  const pinned = section.pinnedProductIds.map(id => byId.get(id));
  const selected = section.includeNew ? pinned.concat(automatic.filter(product =>
    section.pinnedProductIds.indexOf(product.id) === -1)) : pinned;
  if (!selected.length) return null;
  const offset = pinned.length || section.pool !== "auto" ? 0 :
    recipe.offset || 0;
  const limit = section.limit === null && section.pool === "auto" ?
    recipe.limit : section.limit;
  const items = rotateTake(selected, offset, limit);
  return { items, featured: byId.get(section.featuredProductId) || items[0] };
}

function buildV2Plan(storeSafe) {
  const products = productsFromStoreSafe(storeSafe);
  const layout = validateV2Layout(storeSafe.nativeStoreLayoutV2, products);
  const v1Slots = storeSafe.nativeStoreLayout ?
    v1VisualSlots(storeSafe.nativeStoreLayout, layout, products) : null;
  const browseCategoryId = syntheticUuid("all", "v2-category");
  const definitions = [{ categoryId: browseCategoryId,
    title: "All KFC packages", productIds: products.map(product => product.id) }];
  const tabs = [];
  for (const tab of layout.tabs) {
    if (!tab.visible) continue;
    const sections = [];
    for (const section of tab.sections) {
      if (!section.visible) continue;
      const key = tab.id + "/" + section.id;
      const v1Slot = v1Slots?.get(key);
      if (v1Slots && !v1Slot)
        throw new TypeError("native Store v1 visual slot is missing");
      const selected = v1Slot ?
        selectV1VisualProducts(v1Slot, products) :
        selectV2Products(section, products);
      if (!selected) continue;
      const categoryId = syntheticUuid(key, "v2-category");
      definitions.push({ categoryId, title: section.title,
        productIds: selected.items.map(product => product.id) });
      sections.push({ setting: section, key, categoryId,
        viewId: syntheticUuid(key, "v2-section-view"),
        items: selected.items, featured: selected.featured,
        ...(v1Slot ? { visualV1Fallback: true,
          sourceKey: v1Slot.key } : {}) });
    }
    if (sections.length) tabs.push({ setting: tab, sections,
      rows: packV2Rows(tab.id, sections) });
  }
  if (!tabs.length) {
    // A completely filtered catalog still needs a usable landing page.
    const section = { id: "all", type: "grid", title: "All packages", visible: true,
      headline: "", summary: "", artworkMode: "auto", featuredProductId: "",
      layout: { width: "full", height: "standard", columns: 4 }, pool: "all",
      pinnedProductIds: [], excludedProductIds: [], includeNew: true, limit: null };
    return buildV2Plan({ ...storeSafe, nativeStoreLayoutV2: { version: 2, tabs: [
      { id: "browse", label: "Browse", visible: true, sections: [section] }
    ] } });
  }
  const browsePools = addBrowsePools(products, definitions, browseCategoryId);
  return { nativeStoreLayoutV2: layout, tabs, browseCategoryId, browsePools,
    categoryResponses: buildCategoryResponses(storeSafe, definitions) };
}

// Do not change the saved layout when a filtered shelf temporarily has
// nothing to show. The next catalog refresh re-evaluates the original rule.
function layoutWithMatches(layout, empty) {
  if (!layout || !empty.size) return layout;
  const sections = layout.sections.map(section => empty.has(section.key) ?
    { ...section, visible: false } : section);
  const tabs = layout.tabs.map(tab => ({ ...tab, visible: tab.visible &&
    sections.some(section => section.visible && section.key.indexOf(tab.id + "/") === 0) }));
  return tabs.some(tab => tab.visible) ? { ...layout, tabs, sections } : null;
}

function buildDraftPlan(experience, storeSafe) {
  const products = productsFromStoreSafe(storeSafe);
  if (!Array.isArray(experience?.navTree?.items) || !Array.isArray(experience.views)) {
    throw new TypeError("Store experience is unavailable for the draft plan");
  }
  const views = new SimpleMap(experience.views.map(view => [view.id, view]));
  const sections = {};
  const definitions = [];
  const baseProducts = products.filter(product => product.packageKind === "base");
  const creativeProducts = baseProducts.length ? baseProducts : products;
  const layout = storeSafe.nativeStoreLayout?.version === 1 &&
    Array.isArray(storeSafe.nativeStoreLayout.sections) ? storeSafe.nativeStoreLayout : null;
  const configuredSections = new SimpleMap(layout ? layout.sections.map(item =>
    [item.key, item]) : []);
  const empty = new SimpleSet();
  const byProductId = new SimpleMap(products.map(product => [product.id, product]));
  let cursor = 0;
  let shelfOrdinal = 0;
  for (const tab of experience.navTree.items) {
    for (const section of tab.items || []) {
      const key = `${tab.slug}/${section.slug}`;
      const target = /^EMS_VIEW:([0-9a-f-]{36})$/i.exec(section.links?.[0]?.link || "");
      const view = target && views.get(target[1]);
      if (!view || !Array.isArray(view.children)) throw new TypeError("draft section view is missing");
      const slots = { categories: [], media: [], texts: [] };
      const configured = configuredSections.get(key);
      const customShelf = configured && (configured.pool !== "auto" ||
        configured.pinnedProductIds?.length || !configured.includeNew || configured.limit);
      const sectionShelf = DRAFT_SHELVES[key] || customShelf ?
        draftShelf(products, key, shelfOrdinal, configured) : null;
      if (sectionShelf?.empty) empty.add(key);
      const sectionEligible = eligibleSectionProducts(products, configured);
      const sectionCreative = sectionShelf ? sectionShelf.products :
        creativeProducts.filter(product =>
          (configured?.excludedProductIds || []).indexOf(product.id) === -1);
      if (!sectionCreative.length) {
        // A section may exclude every base game while still having live DLC or
        // update products. Keep its creative slots populated from those.
        sectionCreative.push(...sectionEligible);
      }
      let sectionName = configured?.title || sectionShelf?.title ||
        DRAFT_SECTION_NAMES[key] || "KFC games";
      // With custom copy and automatic artwork, keep the lead card aligned
      // with the first game shown in the editor, including grouped carousels.
      const featured = byProductId.get(configured?.featuredProductId) ||
        (configured?.headline || configured?.summary ? sectionCreative[0] : null);
      // Admin picks use their own order, independent of earlier carousels
      // and of which games happen to have a complete campaign artwork set.
      const curated = !!(featured || customShelf || configured?.excludedProductIds?.length);
      const mediaPool = featured && curated ?
        [featured].concat(sectionCreative.filter(item => item.id !== featured.id)) :
        sectionCreative;
      let mediaCursor = 0;
      const groupedProduct = draftGroupProducts(view, mediaPool,
        curated ? 0 : cursor, featured, curated);
      function mediaProduct(node, position) {
        if (!curated && featured && node === first) return featured;
        const grouped = groupedProduct(node);
        if (grouped) return grouped;
        if (curated) return mediaPool[mediaCursor++ % mediaPool.length];
        const exact = sectionCreative.filter(product =>
          !!exactArtwork(product, node.width, node.height));
        if (exact.length) return exact[position % exact.length];
        const type = promoTypeForSlot(node);
        const promoted = type ? sectionCreative.filter(product =>
          !!productImage(product, type)) : [];
        const pool = promoted.length ? promoted : sectionCreative;
        return pool[position % pool.length];
      }
      function firstMedia(nodes) {
        for (const node of nodes) {
          if (node.componentType === "IMAGE" || node.componentType === "VIDEO") return node;
          if (Array.isArray(node.children)) {
            const nested = firstMedia(node.children);
            if (nested) return nested;
          }
        }
        return null;
      }
      const first = firstMedia(view.children);
      function hasBackgroundMedia(nodes) {
        for (const node of nodes) {
          if ((node.componentType === "IMAGE" || node.componentType === "VIDEO") &&
              !node.attributes?.isFocusable) return true;
          if (Array.isArray(node.children) && hasBackgroundMedia(node.children))
            return true;
        }
        return false;
      }
      // Un-grouped feature views are one composition: their background,
      // artwork and call to action describe the same game. Focusable image
      // cards inside that composition may still show other games. A grid
      // containing only focusable cards continues to use one game per card.
      const compositeProduct = (featured || first && hasBackgroundMedia(view.children) &&
        !Object.keys(view.extendedAttributes?.groups || {}).length ?
        featured || mediaProduct(first, cursor++) : null);
      let activeProduct = compositeProduct || (first ? (curated ?
        groupedProduct(first) || sectionCreative[0] : mediaProduct(first, cursor)) :
        sectionCreative[cursor % sectionCreative.length]);
      const pairedCards = new SimpleMap();
      function pairCardLabels(nodes) {
        const cards = nodes.filter(node =>
          (node.componentType === "IMAGE" || node.componentType === "VIDEO") &&
          node.attributes?.isFocusable);
        const background = nodes.some(node =>
          (node.componentType === "IMAGE" || node.componentType === "VIDEO") &&
          !node.attributes?.isFocusable);
        if (cards.length >= 2 && !background) {
          const labels = nodes.filter(node =>
            node.componentType === "SIMPLE-TEXT" && !node.attributes?.isFocusable);
          const matches = [];
          for (const label of labels) {
            const owner = find(cards, card =>
              Number(label.offsetX) >= Number(card.offsetX) &&
              Number(label.offsetX) + Number(label.width) <=
                Number(card.offsetX) + Number(card.width) &&
              Number(label.offsetY) >= Number(card.offsetY) &&
              Number(label.offsetY) + Number(label.height) <=
                Number(card.offsetY) + Number(card.height));
            if (owner) matches.push({ label, owner });
          }
          if (matches.length >= 2 &&
              new SimpleSet(matches.map(match => match.owner)).size === matches.length) {
            for (const card of cards) {
              const product = groupedProduct(card) || mediaProduct(card, cursor++);
              pairedCards.set(card, product);
            }
            for (const match of matches) {
              pairedCards.set(match.label, pairedCards.get(match.owner));
            }
          }
        }
        for (const node of nodes) {
          if (Array.isArray(node.children) && !node.componentType)
            pairCardLabels(node.children);
        }
      }
      pairCardLabels(view.children);
      function visit(node) {
        if (Array.isArray(node.children) && !node.componentType) {
          node.children.forEach(visit);
          return;
        }
        if (node.componentType === "STRAND" || node.componentType === "GRID") {
          const categoryId = syntheticUuid(`${key}:${slots.categories.length}`, "category");
          const shelf = sectionShelf || draftShelf(products, key, shelfOrdinal, configured);
          shelfOrdinal++;
          definitions.push({ categoryId, title: shelf.title,
            productIds: shelf.products.map(product => product.id) });
          slots.categories.push({ categoryId, title: shelf.title,
            totalNumProducts: shelf.products.length });
          sectionName = configured?.title || shelf.title;
          return;
        }
        const mediaNode = node.componentType === "IMAGE" || node.componentType === "VIDEO";
        const product = pairedCards.get(node) || groupedProduct(node) ||
          (compositeProduct && (!mediaNode || !node.attributes?.isFocusable) ?
            compositeProduct : mediaNode ? mediaProduct(node, cursor++) : activeProduct);
        activeProduct = product;
        const image = productImage(product, "GAMEHUB_COVER_ART") ||
          product.media?.images?.[0];
        const hero = productImage(product, "HERO_BANNER");
        if (mediaNode) {
          const exact = exactArtwork(product, node.width, node.height);
          const promoType = promoTypeForSlot(node);
          const promo = promoType ? productImage(product, promoType) : null;
          const wide = Number(node.width) > Number(node.height) * 1.4;
          const mode = configured?.artworkMode || "auto";
          const art = mode === "cover" ? image : mode === "hero" ?
            hero || exact || promo || image : mode === "campaign" ?
            exact || promo || hero || image :
            exact || promo || (wide && hero ? hero : image);
          if (!art?.url) throw new TypeError("draft KFC media slot lacks artwork");
          slots.media.push({ url: art.url, altText: product.name,
            ...(node.attributes?.isFocusable ?
              { link: `EMS_VIEW:${detailViewId(product.id)}` } : {}) });
          return;
        }
        if (node.componentType !== "SIMPLE-TEXT") {
          throw new TypeError("unsupported draft Store component");
        }
        const focusable = !!node.attributes?.isFocusable;
        const heading = Number(node.height) <= 40 && Number(node.width) >= 1000;
        const body = Number(node.height) >= 80 && Number(node.width) < 1000;
        // The Latest carousel's short CTA-sized text is informational. Its
        // headline already names the game, so use a one-line synopsis here.
        const latestHeroSummary = key === "LATEST/LATESTNAVMUSTSEE" &&
          !focusable && Number(node.offsetY) === 329 &&
          Number(node.width) === 772 && Number(node.height) === 64;
        // The native subscription banner has two adjacent buttons. Keep the
        // first on this game and send the second to the committed catalog.
        const browseAction = key.indexOf("SUBSCRIPTIONS/") === 0 &&
          focusable && Number(node.width) === 346 &&
          Number(node.height) === 72 && Number(node.offsetX) === 598;
        const featureText = compositeProduct && !pairedCards.has(node) &&
          product.id === compositeProduct.id;
        // Most campaign templates have a single heading. Subscriptions
        // have separate slots for the section label and featured headline.
        const headingText = key.indexOf("SUBSCRIPTIONS/") === 0 ? sectionName :
          configured?.headline || sectionName;
        const label = focusable ? "View package" : heading ? headingText :
          (body || latestHeroSummary) ? bodyForSlot(featureText &&
            configured?.summary || product.description || product.name,
            node.width, node.height) :
            featureText && configured?.headline || product.name;
        slots.texts.push({ text: browseAction ? "Browse packages" : label,
          ...(focusable ? { link: browseAction ?
            `EMS_CATEGORY:${syntheticUuid("BROWSE/BROWSE:0", "category")}` :
            `EMS_VIEW:${detailViewId(product.id)}` } : {}) });
      }
      view.children.forEach(visit);
      sections[key] = { sectionName: configured?.title || sectionName,
        ...(configured?.headline ? { headline: configured.headline } : {}), ...slots };
    }
  }
  const browseId = sections["BROWSE/BROWSE"]?.categories[0]?.categoryId;
  let visibleLayout = layoutWithMatches(layout, empty);
  if (layout && !visibleLayout && browseId) {
    // The final remaining filter has no matches. Restore one usable grid
    // without inheriting the hidden Browse slot's title, limit or filter.
    const browse = find(definitions, entry => entry.categoryId === browseId);
    browse.productIds = products.map(product => product.id);
    browse.title = "All packages";
    const slot = sections["BROWSE/BROWSE"];
    slot.sectionName = slot.categories[0].title = browse.title;
    slot.categories[0].totalNumProducts = products.length;
    visibleLayout = { ...layout,
      tabs: layout.tabs.map(tab => tab.id === "BROWSE" ?
        { ...tab, label: "Browse", visible: true } : { ...tab, visible: false }),
      sections: layout.sections.map(section => section.key === "BROWSE/BROWSE" ?
        { ...section, title: browse.title, visible: true } : { ...section, visible: false }) };
  }
  const browsePools = browseId ? addBrowsePools(products, definitions, browseId) : null;
  // These automatic PS5 rows are short rotating previews. Their View all
  // action opens the entire library. Keep a curated row's own selection.
  const ps5 = browsePools && find(browsePools, pool => pool.title === "PS5 packages");
  if (ps5) {
    for (const key of Object.keys(sections)) {
      const recipe = DRAFT_SHELVES[key];
      const row = configuredSections.get(key);
      if (recipe?.pool !== "ps5" || !recipe.limit || row &&
          (row.pool !== "auto" || row.limit || !row.includeNew ||
           row.pinnedProductIds?.length || row.excludedProductIds?.length)) continue;
      for (const category of sections[key].categories) category.viewAllCategoryId = ps5.categoryId;
    }
  }
  return { sections, categoryResponses: buildCategoryResponses(storeSafe, definitions),
    ...(browsePools ? { browsePools, utilityCategoryId: browsePools[0].categoryId } : {}),
    ...(visibleLayout ? { nativeStoreLayout: visibleLayout } : {}) };
}

function v2ArtworkSource(product, mode, width, height, card) {
  const cover = productImage(product, "GAMEHUB_COVER_ART") ||
    product.media?.images?.[0];
  const campaign = exactArtwork(product, width, height) ||
    productImage(product, "PROMO_PANEL") ||
    exactArtwork(product, 1576, 600);
  const tile = productImage(product, "PROMO_BROWSE") ||
    exactArtwork(product, 370, 209) ||
    productImage(product, "PROMO_THUMBNAIL");
  const hero = productImage(product, "HERO_BANNER");
  const choices = mode === "cover" ? [cover, tile, campaign, hero] :
    mode === "hero" ? [hero, campaign, tile, cover] :
    mode === "campaign" ? [campaign, hero, tile, cover] :
    card ? [tile, campaign, cover, hero] :
      [campaign, hero, tile, cover];
  const image = find(choices, item => !!item?.url);
  if (!image) throw new TypeError("native Store v2 package lacks artwork");
  return image;
}

function v2Artwork(product, mode, width, height, card) {
  return imageUrl(v2ArtworkSource(product, mode, width, height, card).url);
}

function v1VisualImageRatio(image, card) {
  const filename = /(?:^|[-_/])([1-9][0-9]{1,3})x([1-9][0-9]{1,3})(?=[.?#/]|$)/i
    .exec(image.url || "");
  if (filename) {
    const ratio = Number(filename[1]) / Number(filename[2]);
    if (ratio >= 0.35 && ratio <= 4) return ratio;
  }
  if (image.type === "GAMEHUB_COVER_ART" || image.type === "MASTER")
    return 1;
  if (image.type === "HERO_BANNER" || image.type === "PROMO_BROWSE" ||
      image.type === "PROMO_THUMBNAIL") return 16 / 9;
  if (image.type === "PROMO_PANEL") return 1576 / 600;
  return card ? 1 : 16 / 9;
}

function v1VisualContain(image, x, y, width, height, card) {
  const ratio = v1VisualImageRatio(image, card);
  let imageWidth = width;
  let imageHeight = Math.floor(width / ratio);
  if (imageHeight > height) {
    imageHeight = height;
    imageWidth = Math.floor(height * ratio);
  }
  imageWidth = Math.max(1, Math.min(width, imageWidth));
  imageHeight = Math.max(1, Math.min(height, imageHeight));
  return { x: x + Math.floor((width - imageWidth) / 2),
    y: y + Math.floor((height - imageHeight) / 2),
    width: imageWidth, height: imageHeight };
}

function v1VisualCardArt(product, mode, width, height) {
  if (mode !== "auto") return v2ArtworkSource(product, mode,
    width, height, true);
  const choices = [productImage(product, "PROMO_BROWSE"),
    exactArtwork(product, 370, 209),
    productImage(product, "PROMO_PANEL"),
    productImage(product, "HERO_BANNER"),
    productImage(product, "GAMEHUB_COVER_ART"),
    product.media?.images?.[0]];
  const target = width / height;
  let best = null;
  let score = Infinity;
  for (const image of choices) {
    if (!image?.url) continue;
    const next = Math.abs(Math.log(v1VisualImageRatio(image, true) / target));
    if (next < score) { best = image; score = next; }
  }
  if (!best) throw new TypeError("native Store v1 visual card lacks artwork");
  return best;
}

function v2Button(key, role, label, x, y, width, target) {
  const button = component(key, role, "SIMPLE-TEXT",
    x, y, 3, width, 72,
    { text: label, isFocusable: true, isButton: true,
      link: target, fontSize: "SizeXSmall" });
  button.telemetryData.interactLink = target;
  return button;
}

function v1VisualHeight(entry) {
  if (/BYMOODGENRE/i.test(entry.sourceKey)) return 1080;
  if (entry.setting.type === "hero") return 648;
  if (entry.setting.type === "grid") return 824;
  if (/BILLBOARD/i.test(entry.sourceKey)) return 418;
  if (entry.setting.type === "banner")
    return /NAVFEATURED/i.test(entry.sourceKey) ? 658 : 562;
  if (/NAVNEW|PRE-ORDERS/i.test(entry.sourceKey)) return 562;
  return 428;
}

function v1VisualSectionView(entry) {
  const section = entry.setting;
  const viewHeight = v1VisualHeight(entry);
  const key = "v2:" + entry.key;
  const x = 172;
  const width = 1576;
  const children = [component(key, "section-title", "SIMPLE-TEXT",
    x, 22, 2, width, 52,
    { text: section.title, isFocusable: false, isButton: false,
      fontSize: "SizeLarge" })];
  if (section.type === "hero" || section.type === "banner") {
    const featured = entry.featured;
    const artBox = { x: 850, y: 76, width: 898,
      height: viewHeight - 132 };
    const art = v2ArtworkSource(featured, section.artworkMode,
      artBox.width, artBox.height, false);
    const image = v1VisualContain(art, artBox.x, artBox.y,
      artBox.width, artBox.height, false);
    children.push(component(key, "campaign-art", "IMAGE",
      image.x, image.y, 1, image.width, image.height,
      { imageUrl: imageUrl(art.url), altText: featured.name,
        isFocusable: false }));
    const headlineY = viewHeight <= 418 ? 92 : 124;
    children.push(component(key, "campaign-headline", "SIMPLE-TEXT",
      x, headlineY, 2, 632, 76,
      { text: section.headline || featured.name,
        isFocusable: false, isButton: false, fontSize: "SizeLarge" }));
    const summary = section.summary || featured.description || featured.name;
    const summaryY = headlineY + 94;
    const summaryHeight = Math.min(100, viewHeight - summaryY - 112);
    children.push(component(key, "campaign-summary", "SIMPLE-TEXT",
      x, summaryY, 2, 632, summaryHeight,
      { text: bodyForSlot(summary, 632, summaryHeight),
        isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
    children.push(v2Button(key, "campaign-action", "View package",
      x, viewHeight - 92, 300,
      `EMS_VIEW:${detailViewId(featured.id)}`));
    children.push(v2Button(key, "campaign-browse", "Browse packages",
      x + 316, viewHeight - 92, 300,
      `EMS_CATEGORY:${entry.categoryId}`));
  } else {
    const columns = 4;
    const rows = section.type === "grid" ? 2 : 1;
    const gap = 16;
    const cardWidth = Math.floor((width - gap * (columns - 1)) / columns);
    const moodGrid = /BYMOODGENRE/i.test(entry.sourceKey);
    const imageHeight = moodGrid ? 320 :
      section.type === "grid" ? 190 : viewHeight > 428 ? 320 : 240;
    const pitch = moodGrid ? 430 : 306;
    entry.items.slice(0, columns * rows).forEach((product, index) => {
      const cardX = x + (index % columns) * (cardWidth + gap);
      const cardY = 92 + Math.floor(index / columns) * pitch;
      const target = `EMS_VIEW:${detailViewId(product.id)}`;
      const art = v1VisualCardArt(product, section.artworkMode,
        cardWidth, imageHeight);
      const image = v1VisualContain(art, cardX, cardY,
        cardWidth, imageHeight, true);
      const artwork = component(key, `card-${index}`, "IMAGE",
        image.x, image.y, 1, image.width, image.height,
        { imageUrl: imageUrl(art.url), altText: product.name,
          isFocusable: true, link: target });
      artwork.telemetryData.interactLink = target;
      children.push(artwork);
      children.push(component(key, `card-caption-${index}`, "SIMPLE-TEXT",
        cardX, cardY + imageHeight + 8, 2, cardWidth, 42,
        { text: bodyForSlot(product.name, cardWidth, 42),
          isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
    });
    if (section.type === "grid")
      children.push(v2Button(key, "browse-all", "Browse packages",
        x, viewHeight - 90, 346,
        `EMS_CATEGORY:${entry.categoryId}`));
  }
  if (children.length > 44 || children.some(child =>
    !integer(child.offsetX) || !integer(child.offsetY) ||
    child.offsetX < 172 || child.offsetY < 0 ||
    child.width < 1 || child.height < 1 ||
    child.offsetX + child.width > 1748 ||
    child.offsetY + child.height > viewHeight))
    throw new TypeError("native Store v1 visual section exceeds its geometry");
  return { id: entry.viewId, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(key, "v2-blueprint"),
    attributes: { width: 1920, height: viewHeight,
      offsetX: 0, offsetY: 0, offsetZ: 0,
      reportingName: "KFC " + section.title,
      fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 }, children,
    hasExperiment: false, telemetryData: { emsViewId: entry.viewId },
    criteriaGroups: { text: "" } };
}

function v2SectionView(entry) {
  if (entry.visualV1Fallback) return v1VisualSectionView(entry);
  const section = entry.setting;
  const width = ({ full: 1576, half: 772, third: 500 })[section.layout.width];
  const viewHeight = ({ compact: 640, standard: 820, tall: 1080 })[
    section.layout.height];
  const key = "v2:" + entry.key;
  const x = 172;
  const children = [component(key, "section-title", "SIMPLE-TEXT",
    x, 46, 2, width, 64,
    { text: section.title, isFocusable: false, isButton: false,
      fontSize: "SizeLarge" })];
  if (section.type === "hero" || section.type === "banner") {
    const featured = entry.featured;
    const imageX = x + Math.floor(width * 0.48);
    const imageWidth = width - (imageX - x);
    const imageHeight = viewHeight - 204;
    const artwork = v2ArtworkSource(featured, section.artworkMode,
      imageWidth, imageHeight, false);
    const image = entry.visualV1Fallback ?
      v1VisualContain(artwork, imageX, 122, imageWidth, imageHeight, false) :
      { x: imageX, y: 122, width: imageWidth, height: imageHeight };
    children.push(component(key, "campaign-art", "IMAGE",
      image.x, image.y, 1, image.width, image.height,
      { imageUrl: imageUrl(artwork.url),
        altText: featured.name, isFocusable: false }));
    children.push(component(key, "campaign-headline", "SIMPLE-TEXT",
      x, 154, 2, imageX - x - 18, 100,
      { text: section.headline || featured.name,
        isFocusable: false, isButton: false,
        fontSize: section.layout.width === "third" ?
          "SizeNormal" : "SizeLarge" }));
    const description = section.summary || featured.description ||
      featured.name;
    children.push(component(key, "campaign-summary", "SIMPLE-TEXT",
      x, 278, 2, imageX - x - 18, 144,
      { text: bodyForSlot(description, imageX - x - 18, 144),
        isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
    const buttonWidth = width >= 700 ? 300 : Math.min(300, width);
    children.push(v2Button(key, "campaign-action", "View package",
      x, viewHeight - 122, buttonWidth,
      `EMS_VIEW:${detailViewId(featured.id)}`));
    if (width >= 700) children.push(v2Button(key, "campaign-browse",
      "Browse packages", x + buttonWidth + 16, viewHeight - 122,
      Math.min(300, width - buttonWidth - 16),
      `EMS_CATEGORY:${entry.categoryId}`));
  } else {
    if (section.summary) children.push(component(key, "section-summary",
      "SIMPLE-TEXT", x, 119, 2, width, 40,
      { text: bodyForSlot(section.summary, width, 40),
        isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
    const columns = section.layout.columns;
    const rows = section.type === "shelf" ? 1 :
      ({ compact: 1, standard: 2, tall: 3 })[section.layout.height];
    const gap = 16;
    const cardWidth = Math.floor((width - gap * (columns - 1)) / columns);
    const imageHeight = entry.visualV1Fallback && rows === 1 ?
      Math.min(260, cardWidth) :
      Math.min(190, Math.floor(cardWidth * 0.7));
    const pitch = imageHeight + 70;
    const visible = entry.items.slice(0, columns * rows);
    visible.forEach((product, index) => {
      const cardX = x + (index % columns) * (cardWidth + gap);
      const cardY = 184 + Math.floor(index / columns) * pitch;
      const target = `EMS_VIEW:${detailViewId(product.id)}`;
      const art = v2ArtworkSource(product, section.artworkMode,
        cardWidth, imageHeight, true);
      const image = entry.visualV1Fallback ?
        v1VisualContain(art, cardX, cardY, cardWidth, imageHeight, true) :
        { x: cardX, y: cardY, width: cardWidth, height: imageHeight };
      const artwork = component(key, `card-${index}`, "IMAGE",
        image.x, image.y, 1, image.width, image.height,
        { imageUrl: imageUrl(art.url),
          altText: product.name, isFocusable: true, link: target });
      artwork.telemetryData.interactLink = target;
      children.push(artwork);
      children.push(component(key, `card-caption-${index}`, "SIMPLE-TEXT",
        cardX, cardY + imageHeight + 8, 2, cardWidth, 42,
        { text: cardWidth < 256 ?
            product.name.slice(0, Math.max(6, Math.floor(cardWidth / 12))) :
            bodyForSlot(product.name, cardWidth, 42),
          isFocusable: false, isButton: false, fontSize: "SizeXSmall" }));
    });
    children.push(v2Button(key, "browse-all", "Browse packages",
      x, viewHeight - 90, Math.min(346, width),
      `EMS_CATEGORY:${entry.categoryId}`));
  }
  if (children.length > 44 || children.some(child =>
    !integer(child.offsetX) || !integer(child.offsetY) ||
    child.offsetX < 0 || child.offsetY < 0 ||
    child.width < 1 || child.height < 1 ||
    child.offsetX + child.width > 1920 ||
    child.offsetY + child.height > viewHeight))
    throw new TypeError("native Store v2 section exceeds its geometry");
  return {
    id: entry.viewId, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(key, "v2-blueprint"),
    attributes: { width: 1920, height: viewHeight,
      offsetX: 0, offsetY: 0, offsetZ: 0,
      reportingName: "KFC " + section.title,
      fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 },
    children, hasExperiment: false,
    telemetryData: { emsViewId: entry.viewId },
    criteriaGroups: { text: "" }
  };
}

function v2RowView(row) {
  if (!Array.isArray(row?.entries) || !row.entries.length ||
      row.entries.length > 3) throw new TypeError("invalid native Store v2 row");
  const children = [];
  let viewHeight = 0;
  for (const item of row.entries) {
    const sectionView = v2SectionView(item.entry);
    const sectionWidth = ({ full: 1576, half: 772, third: 500 })[
      item.entry.setting.layout.width];
    const panelX = 172 + Math.floor(item.start * 1576 / 6);
    viewHeight = Math.max(viewHeight, sectionView.attributes.height);
    for (const child of sectionView.children) {
      if (child.offsetX < 172 ||
          child.offsetX + child.width > 172 + sectionWidth)
        throw new TypeError("native Store v2 component escapes its panel");
      children.push({ ...child, offsetX: child.offsetX + panelX - 172 });
    }
  }
  if (children.length > 128 || children.some(child =>
    child.offsetX < 0 || child.offsetY < 0 ||
    child.offsetX + child.width > 1920 ||
    child.offsetY + child.height > viewHeight))
    throw new TypeError("native Store v2 row exceeds its geometry");
  return { id: row.viewId, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(row.key, "v2-row-blueprint"),
    attributes: { width: 1920, height: viewHeight,
      offsetX: 0, offsetY: 0, offsetZ: 0,
      reportingName: "KFC " + row.title,
      fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 }, children,
    hasExperiment: false, telemetryData: { emsViewId: row.viewId },
    criteriaGroups: { text: "" } };
}

function overlayV2Experience(experience, plan, detailViews, storeSafe = null) {
  if (!experience?.navTree || !Array.isArray(experience.navTree.items) ||
      !Array.isArray(experience.views) ||
      !Array.isArray(plan?.tabs) || !plan.tabs.length ||
      !Array.isArray(plan.categoryResponses) ||
      !Array.isArray(detailViews?.views) ||
      !Array.isArray(detailViews.confirmationViews))
    throw new TypeError("invalid native Store v2 scene inputs");
  const navTabs = [];
  const views = [];
  for (const tab of plan.tabs) {
    const tabKey = "v2:" + tab.setting.id;
    const sections = [];
    for (const row of tab.rows) {
      views.push(v2RowView(row));
      sections.push({ id: syntheticUuid(row.key, "v2-nav-row"),
        name: row.title, type: "REGULAR",
        slug: "KFCV2_" + row.viewId.replace(/-/g, "_").toUpperCase(),
        links: [{ link: `EMS_VIEW:${row.viewId}`,
          criteriaGroups: { text: "" } }] });
    }
    navTabs.push({ id: syntheticUuid(tabKey, "v2-nav-tab"),
      name: tab.setting.label, type: "REGULAR",
      slug: "KFCV2_" + tab.setting.id.replace(/-/g, "_").toUpperCase(),
      items: sections });
  }
  const browseCategoryId = plan.browseCategoryId;
  views.push(...detailViews.views, ...detailViews.confirmationViews,
    ...buildUtilityViews(browseCategoryId, plan.categoryResponses, storeSafe, plan.browsePools),
    ...nativeActionFallbackViews(browseCategoryId));
  const ids = new SimpleSet(views.map(view => view.id));
  if (ids.size !== views.length || views.length > 2300)
    throw new TypeError("native Store v2 view IDs collide");
  const categories = new SimpleSet(plan.categoryResponses.map(item =>
    item.categoryId));
  for (const tab of plan.tabs) for (const row of tab.rows) {
    const view = find(views, item => item.id === row.viewId);
    if (!view || row.entries.some(item =>
        !categories.has(item.entry.categoryId))) throw new TypeError(
      "native Store v2 row lacks a view or category");
    for (const child of view.children) {
      const target = child.attributes?.link;
      if (!target) continue;
      const checked = link(target);
      if (checked.slice(0, 9) === "EMS_VIEW:" &&
          !ids.has(checked.slice(9))) throw new TypeError(
        "native Store v2 action lacks a detail view");
      if (checked.slice(0, 13) === "EMS_CATEGORY:" &&
          !categories.has(checked.slice(13))) throw new TypeError(
        "native Store v2 action lacks a category");
    }
  }
  return { ...experience,
    navTree: { ...experience.navTree, items: navTabs }, views };
}

function v2NavigationMatchesPlan(source, updated, plan) {
  if (!source?.navTree || !updated?.navTree ||
      source.navTree.id !== updated.navTree.id ||
      source.navTree.slug !== updated.navTree.slug ||
      source.navTree.type !== updated.navTree.type ||
      source.navTree.name !== updated.navTree.name ||
      !Array.isArray(updated.navTree.items) ||
      updated.navTree.items.length !== plan?.tabs?.length ||
      !Array.isArray(updated.views)) return false;
  const views = new SimpleMap(updated.views.map(view => [view.id, view]));
  if (views.size !== updated.views.length) return false;
  for (let i = 0; i < plan.tabs.length; ++i) {
    const expected = plan.tabs[i];
    const tab = updated.navTree.items[i];
    if (!tab || tab.id !== syntheticUuid("v2:" + expected.setting.id,
          "v2-nav-tab") ||
        tab.name !== expected.setting.label ||
        tab.slug !== "KFCV2_" +
          expected.setting.id.replace(/-/g, "_").toUpperCase() ||
        tab.type !== "REGULAR" || !Array.isArray(tab.items) ||
        tab.items.length !== expected.rows.length) return false;
    for (let j = 0; j < expected.rows.length; ++j) {
      const row = expected.rows[j];
      const section = tab.items[j];
      if (!section || section.id !== syntheticUuid(row.key,
            "v2-nav-row") ||
          section.name !== row.title ||
          section.slug !== "KFCV2_" +
            row.viewId.replace(/-/g, "_").toUpperCase() ||
          section.type !== "REGULAR" ||
          section.links?.length !== 1 ||
          section.links[0].link !== `EMS_VIEW:${row.viewId}` ||
          views.get(row.viewId)?.type !== "STORE_STANDARD_VIEW")
        return false;
    }
  }
  return true;
}

function committedBrowseCategoryId(plan) {
  if (!Array.isArray(plan?.categoryResponses) || !plan.categoryResponses.length)
    throw new TypeError("KFC Store has no committed category");
  const preferred = plan.browsePools?.[0]?.categoryId ||
    plan.sections?.["BROWSE/BROWSE"]?.categories?.[0]?.categoryId;
  if (preferred && plan.categoryResponses.some(item => item.categoryId === preferred))
    return preferred;
  return plan.categoryResponses[0].categoryId;
}

let installed = null;
let lastError = "";
let pendingLiveReplacement = null;

function install(storeSafe, plan, contentByProductId = {}) {
  if (installed) throw new Error("full Store overlay is already installed");
  if (!plan || !Array.isArray(plan.categoryResponses) ||
      !plan.sections || typeof plan.sections !== "object") {
    throw new TypeError("full Store plan requires categories and campaign sections");
  }
  // Rebuild category pages from the Store-safe products. A curated manifest
  // may order/select products, but cannot add private backend fields to a
  // Catalog response delivered to Store JS.
  const definitions = plan.categoryResponses.map(category => ({
    categoryId: category.categoryId, title: category.title,
    productIds: flatMap(category.pages, page => page.products.map(product => product.id))
  }));
  const safePlan = { ...plan, categoryResponses: buildCategoryResponses(storeSafe, definitions) };
  const detailViews = buildDetailViews(storeSafe, contentByProductId,
    committedBrowseCategoryId(safePlan));
  // Keep the validated copy needed to rebuild a requested detail when native
  // install status changes after the BGS experience was first assembled.
  const detailContent = {};
  for (const id of Object.keys(contentByProductId))
    detailContent[id] = { ...contentByProductId[id] };
  installed = { storeSafe, plan: safePlan, detailViews, detailContent,
    categoryViews: buildCategoryLandingViews(safePlan.categoryResponses),
    active: false, pending: null, mode: "curated" };
  lastError = "";
  return true;
}

function installDraft(storeSafe) {
  if (installed) throw new Error("full Store overlay is already installed");
  const detailViews = buildDetailViews(storeSafe);
  installed = { storeSafe, plan: null, detailViews, detailContent: {},
    categoryViews: [], active: false,
    pending: null, mode: syntheticV2SceneEnabled() &&
      (storeSafe?.nativeStoreLayoutV2 || storeSafe?.nativeStoreLayout) ?
      "draft_v2" : "draft" };
  lastError = "";
  return true;
}

function installDraftFromAdapter(categoryId) {
  try {
    const adapter = root?.__kfcStoreFetchAdapterV1;
    if (!adapter || typeof adapter.syntheticCategoryPage !== "function") return false;
    const page = adapter.syntheticCategoryPage(categoryId, 0, 1000);
    if (!page || !Array.isArray(page.products) ||
        page.products.length !== page.totalNumProducts) return false;
    const v2 = typeof adapter.nativeStoreLayoutV2 === "function" ?
      adapter.nativeStoreLayoutV2() : null;
    const v1 = typeof adapter.nativeStoreLayout === "function" ?
      adapter.nativeStoreLayout() : null;
    return installDraft({ categoryResponse: page, categoryPages: [page],
      ...(v1 ? { nativeStoreLayout: v1 } : {}),
      ...(v2 ? { nativeStoreLayoutV2: v2 } : {}) });
    } catch (error) {
    try {
      const diagnostics = root?.__kfcStoreDiagnosticsV1;
      if (diagnostics && typeof diagnostics.report === "function")
        diagnostics.report("install-draft-threw", error);
    } catch (_) {}
    throw error;
  }
}

// Missing-cache fallback: use catalog grids rather than inventing campaign
// geometry. The same v1 planner still applies ordering, filters and artwork.
// This creates a template only; the usual overlay/confirmation path commits it.
function localExperienceTemplate() {
  if (!installed || installed.active || installed.pending || installed.plan ||
      installed.mode !== "draft") return null;
  const adapter = root?.__kfcStoreFetchAdapterV1;
  const seed = adapter && typeof adapter.localExperience === "function" &&
    adapter.localExperience();
  if (!seed || !UUID.test(seed.id || "") || !seed.navTree) return null;
  const layout = installed.storeSafe.nativeStoreLayout;
  const tabs = layout?.version === 1 ? layout.tabs :
    [{id: "BROWSE", label: "Browse", visible: true}];
  const settings = layout?.version === 1 ? layout.sections :
    [{key: "BROWSE/BROWSE", title: "All packages", visible: true}];
  if (!Array.isArray(tabs) || !tabs.length || tabs.length > 5 ||
      !Array.isArray(settings) || !settings.length || settings.length > 35)
    throw new TypeError("invalid local Store layout slots");
  const views = [];
  const seen = new SimpleSet();
  const navTabs = tabs.map(tab => {
    if (typeof tab.id !== "string" || !/^[A-Z][A-Z0-9_]{0,19}$/.test(tab.id) ||
        seen.has(tab.id)) throw new TypeError("invalid local Store tab");
    seen.add(tab.id);
    const sections = settings.filter(section =>
      typeof section.key === "string" && section.key.indexOf(tab.id + "/") === 0);
    if (!sections.length) throw new TypeError("empty local Store tab");
    const items = sections.map(section => {
      const slug = section.key.slice(tab.id.length + 1);
      if (!/^[A-Z0-9_+-]{1,80}$/.test(slug) || seen.has(section.key))
        throw new TypeError("invalid local Store section");
      seen.add(section.key);
      const key = "local-layout:" + section.key;
      const viewId = syntheticUuid(key, "view");
      const grid = component(key, "catalog-grid", "GRID", 0, 0, 1, 1920, 824,
        {categoryId: installed.storeSafe.categoryResponse.categoryId,
          isExpandable: true, previewType: "NONE", facetList: [], sortOrderList: [],
          shouldDisplayFacets: false, shouldDisplaySorts: false});
      views.push({id: viewId, type: "STORE_REGULAR_GRID_VIEW", entityType: "VIEW",
        blueprintId: syntheticUuid(key, "blueprint"),
        attributes: {width: 1920, height: 824, offsetX: 0, offsetY: 0, offsetZ: 0,
          reportingName: "KFC local catalog", fixedExperience: false, fixedVC: false},
        extendedAttributes: {pixelDensity: 2, requiredZones: [grid.zoneId]},
        children: [grid], hasExperiment: false,
        telemetryData: {emsExperienceId: seed.id, emsViewId: viewId},
        criteriaGroups: {text: ""}});
      return {id: syntheticUuid(key, "section"), name: text(section.title, "section title", 100),
        type: "REGULAR", slug,
        links: [{link: `EMS_VIEW:${viewId}`, criteriaGroups: {text: ""}}]};
    });
    return {id: syntheticUuid("local-layout:" + tab.id, "tab"),
      name: text(tab.label, "tab label", 40), type: "REGULAR", slug: tab.id,
      alias: "kfc-local-" + tab.id.toLowerCase(), items};
  });
  if (views.length !== settings.length) throw new TypeError("unmapped local Store section");
  return {...seed, navTree: {...seed.navTree, items: navTabs}, views};
}

function prepareLocalExperience() {
  const template = localExperienceTemplate();
  if (!template) return null;
  const previous = {...installed};
  const previousError = lastError;
  installed.localFallback = true;
  return {template, rollback() { installed = previous; lastError = previousError; }};
}

function buildDraftOverlay(experience, storeSafe, preferV2) {
  let v2FallbackReason = storeSafe?.nativeStoreLayoutV2 &&
      !syntheticV2SceneEnabled() ?
    "synthetic v2 Store geometry is not console verified" : "";
  if (syntheticV2SceneEnabled() && preferV2 &&
      (storeSafe?.nativeStoreLayoutV2 || storeSafe?.nativeStoreLayout)) {
    try {
      const v2StoreSafe = storeSafe.nativeStoreLayoutV2 ? storeSafe :
        { ...storeSafe, nativeStoreLayoutV2: deriveV2VisualLayoutFromV1(
          storeSafe.nativeStoreLayout, productsFromStoreSafe(storeSafe)) };
      const plan = buildV2Plan(v2StoreSafe);
      const detailViews = buildDetailViews(storeSafe, {}, plan.browseCategoryId);
      const categoryViews = buildCategoryLandingViews(plan.categoryResponses);
      const cache = overlayV2Experience(experience, plan, detailViews, storeSafe);
      return { plan, detailViews, categoryViews, cache, mode: "draft_v2" };
    } catch (error) {
      // A v2 scene is optional until its native navigation is confirmed.
      // Build a complete v1 candidate from the stock experience instead.
      v2FallbackReason = String(error?.message || error).slice(0, 160);
    }
  }
  const plan = buildDraftPlan(experience, storeSafe);
  const detailViews = buildDetailViews(storeSafe, {},
    committedBrowseCategoryId(plan));
  const categoryViews = buildCategoryLandingViews(plan.categoryResponses);
  const cache = overlayFullExperience(experience, plan, detailViews, storeSafe);
  return { plan, detailViews, categoryViews, cache, mode: "draft",
    v2FallbackReason };
}

function overlayInstalledExperience(experience) {
  if (!installed) return null;
  try {
    let updated;
    if ((installed.mode === "draft" || installed.mode === "draft_v2") &&
        !installed.plan) {
      const draft = buildDraftOverlay(experience, installed.storeSafe,
        installed.mode === "draft_v2");
      installed.plan = draft.plan;
      installed.detailViews = draft.detailViews;
      installed.categoryViews = draft.categoryViews;
      installed.mode = draft.mode;
      installed.v2FallbackReason = draft.v2FallbackReason || "";
      updated = draft.cache;
    } else {
      updated = installed.mode === "draft_v2" ?
        overlayV2Experience(experience, installed.plan,
          installed.detailViews, installed.storeSafe) :
        overlayFullExperience(experience, installed.plan,
          installed.detailViews, installed.storeSafe);
    }
    // Keep the unmodified BGS experience. A later live projection must be
    // composed from this source, never from an already transformed cache.
    installed.stockExperience = experience;
    installed.active = false;
    installed.pending = updated;
    lastError = "";
    return updated;
  } catch (error) {
    installed.active = false;
    installed.pending = null;
    lastError = String(error?.message || error).slice(0, 160);
    return null;
  }
}

// Build and validate a complete replacement without changing the visible
// Store. The BGS coordinator commits it only after the fetch adapter has
// accepted the same fresh projection.
function prepareLiveReplacement(storeSafe) {
  if (!installed?.active ||
      (installed.mode !== "draft" && installed.mode !== "draft_v2") ||
      !installed.stockExperience) return null;
  const stockExperience = installed.stockExperience;
  const draft = buildDraftOverlay(stockExperience, storeSafe,
    installed.mode === "draft_v2" ||
      !!(storeSafe?.nativeStoreLayoutV2 || storeSafe?.nativeStoreLayout));
  const candidate = { storeSafe, plan: draft.plan,
    detailViews: draft.detailViews, detailContent: {},
    categoryViews: draft.categoryViews, stockExperience,
    active: false, pending: draft.cache, mode: draft.mode,
    localFallback: !!installed.localFallback,
    v2FallbackReason: draft.v2FallbackReason || "" };
  const token = { cache: draft.cache };
  pendingLiveReplacement = { base: installed, candidate,
    cache: draft.cache, token };
  return token;
}

function commitLiveReplacement(token) {
  const pending = pendingLiveReplacement;
  const navigationReady = pending && token === pending.token &&
    installed === pending.base &&
    confirmNavigationInExperience(pending.cache);
  pendingLiveReplacement = null;
  if (!navigationReady) return null;
  const previous = installed;
  installed = pending.candidate;
  if (!confirmViewsInExperience(pending.cache)) {
    installed = previous;
    return null;
  }
  return () => {
    if (installed !== pending.candidate) return false;
    installed = previous;
    return true;
  };
}

// The Store's navigation renderer consumes stock IDs, slugs and view links.
// A published v1 layout may change only the visible labels, order and subset.
function navigationMatchesPlan(source, updated, plan) {
  if (!source?.navTree || !updated?.navTree ||
      !Array.isArray(source.navTree.items) ||
      !Array.isArray(updated.navTree.items) || !plan?.sections ||
      source.navTree.id !== updated.navTree.id ||
      source.navTree.slug !== updated.navTree.slug ||
      source.navTree.type !== updated.navTree.type ||
      source.navTree.name !== updated.navTree.name) return false;
  const sourceTabs = source.navTree.items;
  const sourceBySlug = new SimpleMap();
  const sourceSections = new SimpleMap();
  const tabIds = new SimpleSet();
  const sectionIds = new SimpleSet();
  for (const tab of sourceTabs) {
    if (!tab?.slug || sourceBySlug.has(tab.slug) ||
        (tab.id && tabIds.has(tab.id)) || !Array.isArray(tab.items))
      return false;
    sourceBySlug.set(tab.slug, tab);
    if (tab.id) tabIds.add(tab.id);
    for (const section of tab.items) {
      const key = `${tab.slug}/${section?.slug || ""}`;
      if (!section?.slug || (section.id && sectionIds.has(section.id)) ||
          sourceSections.has(key) || !Array.isArray(section.links) ||
          section.links.length !== 1 ||
          !/^EMS_VIEW:[0-9a-f-]{36}$/i.test(section.links[0]?.link || ""))
        return false;
      sourceSections.set(key, section);
      if (section.id) sectionIds.add(section.id);
    }
  }
  const layout = plan.nativeStoreLayout;
  let tabSettings;
  let sectionSettings;
  if (layout) {
    if (layout.version !== 1 || !Array.isArray(layout.tabs) ||
        !Array.isArray(layout.sections) ||
        layout.tabs.length !== sourceTabs.length ||
        layout.sections.length !== sourceSections.size) return false;
    tabSettings = layout.tabs;
    sectionSettings = layout.sections;
  } else {
    tabSettings = sourceTabs.map(tab =>
      ({ id: tab.slug, label: tab.name, visible: true }));
    sectionSettings = sourceTabs.reduce((items, tab) =>
      items.concat(tab.items.map(section =>
        ({ key: `${tab.slug}/${section.slug}`, visible: true }))), []);
  }
  const seenTabs = new SimpleSet();
  const seenSections = new SimpleSet();
  const visibleTabs = [];
  for (const setting of tabSettings) {
    const tab = sourceBySlug.get(setting?.id);
    if (!tab || seenTabs.has(setting.id) ||
        typeof setting.visible !== "boolean" ||
        typeof setting.label !== "string" || !setting.label ||
        setting.label !== setting.label.trim() || setting.label.length > 40 ||
        /[\u0000-\u001f\u007f-\u009f]/.test(setting.label)) return false;
    seenTabs.add(setting.id);
    if (setting.visible) visibleTabs.push({ tab, label: setting.label,
      sections: [] });
  }
  if (!visibleTabs.length) return false;
  for (const setting of sectionSettings) {
    const section = sourceSections.get(setting?.key);
    if (!section || seenSections.has(setting.key) ||
        typeof setting.visible !== "boolean") return false;
    seenSections.add(setting.key);
    if (!setting.visible) continue;
    const slash = setting.key.indexOf("/");
    const owner = setting.key.slice(0, slash);
    const visibleTab = find(visibleTabs, item => item.tab.slug === owner);
    if (visibleTab) visibleTab.sections.push({ section, key: setting.key });
  }
  if (seenTabs.size !== sourceBySlug.size ||
      seenSections.size !== sourceSections.size ||
      visibleTabs.some(item => !item.sections.length) ||
      visibleTabs.length !== updated.navTree.items.length) return false;
  for (let i = 0; i < visibleTabs.length; ++i) {
    const expected = visibleTabs[i];
    const actual = updated.navTree.items[i];
    if (!actual || actual.id !== expected.tab.id ||
        actual.slug !== expected.tab.slug ||
        actual.type !== expected.tab.type ||
        actual.alias !== expected.tab.alias ||
        actual.name !== expected.label || !Array.isArray(actual.items) ||
        actual.items.length !== expected.sections.length) return false;
    for (let j = 0; j < expected.sections.length; ++j) {
      const original = expected.sections[j].section;
      const key = expected.sections[j].key;
      const section = actual.items[j];
      const name = plan.sections[key]?.sectionName || original.name;
      if (!section || section.id !== original.id ||
          section.slug !== original.slug || section.type !== original.type ||
          section.name !== name || !Array.isArray(section.links) ||
          section.links.length !== 1 ||
          section.links[0]?.link !== original.links[0].link) return false;
    }
  }
  return true;
}

function confirmNavigationInExperience(updatedCache) {
  if (pendingLiveReplacement &&
      pendingLiveReplacement.cache === updatedCache) {
    const candidate = pendingLiveReplacement.candidate;
    return candidate.mode === "draft_v2" ?
      v2NavigationMatchesPlan(candidate.stockExperience, updatedCache,
        candidate.plan) :
      navigationMatchesPlan(candidate.stockExperience, updatedCache,
        candidate.plan);
  }
  return !!installed && updatedCache === installed.pending &&
    (installed.mode === "draft_v2" ?
      v2NavigationMatchesPlan(installed.stockExperience, updatedCache,
        installed.plan) :
      navigationMatchesPlan(installed.stockExperience, updatedCache,
        installed.plan));
}

function confirmViewsInExperience(updatedCache) {
  if (!installed || updatedCache !== installed.pending ||
      !Array.isArray(updatedCache?.views) ||
      !confirmNavigationInExperience(updatedCache)) return false;
  const views = new SimpleMap(updatedCache.views.map(view => [view.id, view]));
  if (views.size !== updatedCache.views.length) return false;
  const detailReady = installed.detailViews.detailViewMap.every(pair =>
    views.get(pair.viewId)?.type === "STORE_STANDARD_VIEW");
  const confirmationReady = installed.detailViews.detailViewMap.every(pair =>
    views.get(confirmationViewId(pair.productId))?.type === "STORE_STANDARD_VIEW");
  const categoryIds = new SimpleSet(installed.plan.categoryResponses.map(item => item.categoryId));
  const detailBrowseReady = installed.detailViews.views.every(view => {
    const browse = find(view.children, child => child.name === "KFC browse-packages");
    if (!browse) {
      const cta = find(view.children, child =>
        child.name === "KFC install-cta");
      return !!cta && cta.attributes?.isFocusable === false &&
        !cta.attributes?.link &&
        ["Starting install", "Checking install status", "Adding to queue",
          "Checking queue status"].indexOf(cta.attributes?.text) !== -1;
    }
    const target = /^EMS_CATEGORY:([0-9a-f-]{36})$/i.exec(
      browse?.attributes?.link || "");
    return !!target && categoryIds.has(target[1]);
  });
  const utilityReady = values(utilityViewIds()).every(id =>
    views.get(id)?.type === "STORE_STANDARD_VIEW");
  const sectionReady = installed.mode !== "draft_v2" ||
    installed.plan.tabs.every(tab => tab.rows.every(row => {
      const section = views.get(row.viewId);
      if (section?.type !== "STORE_STANDARD_VIEW" ||
          !Array.isArray(section.children)) return false;
      const targets = section.children.map(child => child.attributes?.link)
        .filter(Boolean);
      return targets.length > 0 && targets.every(target => {
        const checked = link(target);
        return checked.slice(0, 9) === "EMS_VIEW:" ?
          views.has(checked.slice(9)) :
          checked.slice(0, 13) === "EMS_CATEGORY:" &&
            categoryIds.has(checked.slice(13));
      });
    }));
  if (!detailReady || !confirmationReady || !detailBrowseReady ||
      !utilityReady || !sectionReady) return false;
  installed.active = true;
  installed.experienceId = updatedCache.id;
  installed.localViews = installed.localFallback ? updatedCache.views.filter(
    view => view.type === "STORE_REGULAR_GRID_VIEW") : [];
  installed.pending = null;
  return true;
}

function hasCommittedUtilityViews() {
  return !!installed?.active;
}

function noSearchResultsView(viewId, display, browseCategoryId) {
  const browse = `EMS_CATEGORY:${browseCategoryId}`;
  const button = component(viewId, "browse", "SIMPLE-TEXT", 172, 380, 1, 640, 76,
    { text: "Browse packages", isFocusable: true, isButton: true,
      link: browse, fontSize: "SizeNormal" });
  button.telemetryData.interactLink = browse;
  return {
    id: viewId, type: "STORE_STANDARD_VIEW", entityType: "VIEW",
    blueprintId: syntheticUuid(viewId, "search-empty-blueprint"),
    attributes: { width: 1920, height: 1080, offsetX: 0, offsetY: 0,
      offsetZ: 0, reportingName: "KFC search results",
      fixedExperience: false, fixedVC: false },
    extendedAttributes: { pixelDensity: 2 },
    children: [
      component(viewId, "heading", "SIMPLE-TEXT", 172, 100, 1, 1576, 84,
        { text: `Results for ${display}`, isFocusable: false,
          isButton: false, fontSize: "SizeLarge" }),
      component(viewId, "empty", "SIMPLE-TEXT", 172, 220, 1, 1576, 84,
        { text: "No packages found.", isFocusable: false,
          isButton: false, fontSize: "SizeNormal" }),
      button
    ],
    hasExperiment: false, telemetryData: { emsViewId: viewId },
    criteriaGroups: { text: "" }
  };
}

function expiredSearchResultsView(viewId, browseCategoryId) {
  const view = noSearchResultsView(viewId, "previous search", browseCategoryId);
  view.attributes.reportingName = "KFC expired search results";
  view.children[0].attributes.text = "Search results expired";
  view.children[1].attributes.text = "Search again to see current packages.";
  return view;
}

// This API runs on the Store JavaScript thread after native Search supplies
// actual text. It never sends the query to Sony or requires the KFC app.
function submitSearchQuery(query) {
  if (!installed?.active || !installed.storeSafe || !installed.plan) return null;
  const normalized = normalizeSearchQuery(query);
  if (!normalized.needle) {
    installed.search = null;
    return { viewId: utilityViewIds().search, total: 0 };
  }
  const matches = matchProducts(installed.storeSafe, query);
  const browseCategoryId = committedBrowseCategoryId(installed.plan);
  const categoryId = syntheticUuid(normalized.needle, "search-category");
  const title = text(`Results for ${normalized.display}`, "search title", 100);
  let category = null;
  let view;
  if (matches.length) {
    category = buildCategoryResponses(installed.storeSafe, [{
      categoryId, title, productIds: matches.map(product => product.id)
    }])[0];
    view = categoryLandingView(category);
    view.id = searchResultViewId(normalized.needle);
    view.telemetryData.emsViewId = view.id;
  } else {
    view = noSearchResultsView(
      searchResultViewId(normalized.needle),
      normalized.display, browseCategoryId);
  }
  installed.search = { category, view };
  return { viewId: view.id, total: matches.length };
}

// A Store browse deep link can request a view by ID rather than consulting
// the BGS source's in-memory cache. Serve only views committed to that exact
// experience; unrelated Store views continue through the original client.
function syntheticView(experienceId, viewId) {
  if (!installed?.active || experienceId !== installed.experienceId ||
      !UUID.test(viewId || "")) return null;
  const localView = find(installed.localViews || [], view => view.id === viewId);
  if (localView) return localView;
  if (installed.search?.view.id === viewId) return installed.search.view;
  if (isSearchResultViewId(viewId))
    return expiredSearchResultsView(viewId,
      committedBrowseCategoryId(installed.plan));
  // EMS can request a synthetic view again after its initial BGS cache was
  // composed. Rebuild that one view from the current sanitized native state;
  // otherwise a newly ready or completed install retains a stale CTA label.
  const detailPair = find(installed.detailViews.detailViewMap,
    pair => pair.viewId === viewId || confirmationViewId(pair.productId) === viewId);
  if (detailPair) {
    const product = find(productsFromStoreSafe(installed.storeSafe),
      item => item.id === detailPair.productId);
    if (!product) return null;
    return viewId === detailPair.viewId ?
      detailView(product, committedBrowseCategoryId(installed.plan),
        installed.detailContent[product.id] || {}) :
      confirmationView(product, committedBrowseCategoryId(installed.plan));
  }
  const category = find(installed.categoryViews || [],
    pair => pair.view.id === viewId);
  if (category) return category.view;
  const signInPage = find(installed.detailViews.detailViewMap,
    pair => loginPageViewId(pair.productId) === viewId);
  if (signInPage) return nativeSignInFormView(signInPage.productId, false,
    installed.plan.utilityCategoryId ||
    installed.plan.categoryResponses[0].categoryId);
  const signInAction = find(installed.detailViews.detailViewMap,
    pair => loginActionViewId(pair.productId) === viewId);
  if (signInAction) return nativeSignInFormView(signInAction.productId, true,
    installed.plan.utilityCategoryId ||
    installed.plan.categoryResponses[0].categoryId);
  for (const kind of ["register", "sign_out"]) {
    const accountPage = find(installed.detailViews.detailViewMap,
      pair => (kind === "register" ? registerPageViewId(pair.productId) :
        signOutPageViewId(pair.productId)) === viewId);
    const accountAction = find(installed.detailViews.detailViewMap,
      pair => (kind === "register" ? registerActionViewId(pair.productId) :
        signOutActionViewId(pair.productId)) === viewId);
    if (accountPage || accountAction)
      return nativeAccountFormView((accountPage || accountAction).productId,
        kind, !!accountAction, installed.plan.utilityCategoryId ||
          installed.plan.categoryResponses[0].categoryId);
  }
  return find(buildUtilityViews(installed.plan.utilityCategoryId ||
    installed.plan.categoryResponses[0].categoryId,
    installed.plan.categoryResponses, installed.storeSafe, installed.plan.browsePools),
  view => view.id === viewId) ||
    find(nativeActionFallbackViews(installed.plan.utilityCategoryId ||
      installed.plan.categoryResponses[0].categoryId),
    view => view.id === viewId) || null;
}

// Account status changes after the experience was cached. Rebuild the
// committed product and account utility views without disturbing the catalog.
function refreshAccountViewsInExperience(experience) {
  if (!installed?.active || !experience ||
      experience.id !== installed.experienceId ||
      !Array.isArray(experience.views)) return null;
  const replacements = new SimpleMap();
  for (const pair of installed.detailViews.detailViewMap) {
    for (const id of [pair.viewId, confirmationViewId(pair.productId)]) {
      const view = syntheticView(experience.id, id);
      if (!view || view.id !== id || view.type !== "STORE_STANDARD_VIEW" ||
          replacements.has(id)) return null;
      replacements.set(id, view);
    }
  }
  for (const id of [utilityViewIds().wishlist, utilityViewIds().cart]) {
    if (!experience.views.some(view => view?.id === id)) continue;
    const view = syntheticView(experience.id, id);
    if (!view || view.id !== id || view.type !== "STORE_STANDARD_VIEW" ||
        replacements.has(id)) return null;
    replacements.set(id, view);
  }
  const seen = new SimpleSet();
  const views = experience.views.map(view => {
    if (!view || !replacements.has(view.id)) return view;
    if (seen.has(view.id)) return null;
    seen.add(view.id);
    return replacements.get(view.id);
  });
  if (seen.size !== replacements.size || views.some(view => !view)) return null;
  return { ...experience, views };
}

// Queue progress can change every few seconds during a transfer. Only Cart
// reads the public queue snapshot; rebuilding every product detail here makes
// ordinary Store navigation compete with an unrelated download.
function refreshQueueViewInExperience(experience) {
  if (!installed?.active || !experience ||
      experience.id !== installed.experienceId ||
      !Array.isArray(experience.views)) return null;
  const cartId = utilityViewIds().cart;
  const cart = syntheticView(experience.id, cartId);
  if (!cart || cart.id !== cartId || cart.type !== "STORE_STANDARD_VIEW")
    return null;
  let count = 0;
  const views = experience.views.map(view => {
    if (view?.id !== cartId) return view;
    ++count;
    return cart;
  });
  return count === 1 ? { ...experience, views } : null;
}

// Rebuild the active install's views and Cart. A progress tick must not
// regenerate every game detail or disturb the Store's tab/shelf layout.
function refreshInstallViewsInExperience(experience, productId) {
  if (!installed?.active || !PRODUCT.test(productId || "") ||
      !experience || experience.id !== installed.experienceId ||
      !Array.isArray(experience.views) ||
      !installed.detailViews.detailViewMap.some(pair =>
        pair.productId === productId)) return null;
  const detailId = detailViewId(productId);
  const progressId = confirmationViewId(productId);
  const detail = syntheticView(experience.id, detailId);
  const progress = syntheticView(experience.id, progressId);
  if (!detail || !progress) return null;
  const cartId = utilityViewIds().cart;
  const hasCart = experience.views.some(view => view?.id === cartId);
  const cart = hasCart ? syntheticView(experience.id, cartId) : null;
  if (hasCart && !cart) return null;
  let detailCount = 0;
  let progressCount = 0;
  let cartCount = 0;
  const views = experience.views.map(view => {
    if (view?.id === detailId) { ++detailCount; return detail; }
    if (view?.id === progressId) { ++progressCount; return progress; }
    if (view?.id === cartId) { ++cartCount; return cart; }
    return view;
  });
  return detailCount === 1 && progressCount === 1 &&
    cartCount === (hasCart ? 1 : 0) ?
    { ...experience, views } : null;
}

function categoryDefaultView(experienceId, categoryId) {
  if (!installed?.active || experienceId !== installed.experienceId ||
      !UUID.test(categoryId || "")) return null;
  const signInPage = loginCategoryProduct(categoryId, false);
  const signInAction = loginCategoryProduct(categoryId, true);
  if (signInPage || signInAction)
    return nativeSignInFormView(signInPage || signInAction, !!signInAction,
      installed.plan.utilityCategoryId ||
      installed.plan.categoryResponses[0].categoryId);
  for (const kind of ["register", "sign_out"]) {
    const page = accountCategoryProduct(categoryId, kind, false);
    const action = accountCategoryProduct(categoryId, kind, true);
    if (page || action) return nativeAccountFormView(page || action, kind,
      !!action, installed.plan.utilityCategoryId ||
        installed.plan.categoryResponses[0].categoryId);
  }
  if (installed.search?.category?.categoryId === categoryId)
    return installed.search.view;
  const match = find(installed.categoryViews || [],
    pair => pair.categoryId === categoryId);
  return match?.view || null;
}

function loginCategoryProduct(categoryId, actionPage) {
  if (!installed?.active || !UUID.test(categoryId || "")) return null;
  const ids = actionPage ? [loginActionCategoryId,
    loginPasswordCategoryId, loginSubmitCategoryId] : [loginCategoryId];
  const pair = find(installed.detailViews.detailViewMap,
    item => ids.some(makeId => makeId(item.productId) === categoryId));
  return pair?.productId || null;
}

function accountFormViewForDetail(detailId, mode) {
  if (!installed?.active || !UUID.test(detailId || "") ||
      (mode !== "sign_in" && mode !== "register")) return null;
  const pair = find(installed.detailViews.detailViewMap,
    item => item.viewId === detailId);
  if (!pair) return null;
  return mode === "register" ? registerPageViewId(pair.productId) :
    loginPageViewId(pair.productId);
}

function loginCategoryDetailView(categoryId) {
  const productId = loginCategoryProduct(categoryId, false);
  return productId ? detailViewId(productId) : null;
}

function loginActionCategoryDetailView(categoryId) {
  const productId = loginCategoryProduct(categoryId, true);
  return productId ? detailViewId(productId) : null;
}

function accountCategoryProduct(categoryId, kind, actionPage) {
  if (!installed?.active || !UUID.test(categoryId || "")) return null;
  const ids = kind === "register" ?
    (actionPage ? [registerActionCategoryId, registerPasswordCategoryId,
      registerConfirmCategoryId, registerSubmitCategoryId] :
      [registerCategoryId]) :
    [actionPage ? signOutActionCategoryId : signOutCategoryId];
  const pair = find(installed.detailViews.detailViewMap,
    item => ids.some(makeId => makeId(item.productId) === categoryId));
  return pair?.productId || null;
}

function accountActionCategoryDetailView(categoryId) {
  for (const kind of ["register", "sign_out"]) {
    const productId = accountCategoryProduct(categoryId, kind, true);
    if (productId) return detailViewId(productId);
  }
  return loginActionCategoryDetailView(categoryId);
}

function accountActionCategoryKind(categoryId) {
  const productId = accountCategoryProduct(categoryId, "register", true);
  if (productId) {
    if (registerActionCategoryId(productId) === categoryId)
      return "register_account";
    if (registerPasswordCategoryId(productId) === categoryId)
      return "register_password";
    if (registerConfirmCategoryId(productId) === categoryId)
      return "register_confirm";
    if (registerSubmitCategoryId(productId) === categoryId)
      return "register_submit";
  }
  if (accountCategoryProduct(categoryId, "sign_out", true)) return "sign_out";
  const loginProductId = loginCategoryProduct(categoryId, true);
  if (!loginProductId) return null;
  if (loginActionCategoryId(loginProductId) === categoryId) return "sign_in";
  if (loginPasswordCategoryId(loginProductId) === categoryId)
    return "sign_in_password";
  if (loginSubmitCategoryId(loginProductId) === categoryId)
    return "sign_in_submit";
  return null;
}

function isAccountCategory(categoryId) {
  return !!(loginCategoryDetailView(categoryId) ||
    loginActionCategoryDetailView(categoryId) ||
    ["register", "sign_out"].some(kind =>
      accountCategoryProduct(categoryId, kind, false) ||
      accountCategoryProduct(categoryId, kind, true)));
}

function categoryPage(categoryId, offset, limit) {
  if (!installed?.active || !UUID.test(categoryId || "") ||
      !integer(offset) || offset < 0 || !integer(limit) ||
      limit < 1 || limit > 1000) return null;
  if (isAccountCategory(categoryId)) {
    const template = installed.plan.categoryResponses[0].pages[0];
    return { ...template, categoryId, reportingName: "KFC sign in",
      localizedName: "Sign in to KFC Store", offset, limit,
      totalNumProducts: 0, numProducts: 0, products: [] };
  }
  const category = installed.search?.category?.categoryId === categoryId ?
    installed.search.category :
    find(installed.plan.categoryResponses, item => item.categoryId === categoryId);
  if (!category) return null;
  const products = flatMap(category.pages, page => page.products);
  return { ...category.pages[0], limit, offset,
    numProducts: Math.max(0, Math.min(limit, products.length - offset)),
    products: products.slice(offset, offset + limit) };
}

function isSyntheticCategory(categoryId) {
  return !!(isAccountCategory(categoryId) ||
    installed?.search?.category?.categoryId === categoryId ||
    installed?.plan?.categoryResponses.some(item => item.categoryId === categoryId));
}

function status() {
  return { installed: !!installed, active: !!installed?.active,
    localFallback: !!installed?.localFallback,
    pending: !!installed?.pending,
    mode: installed?.mode || "",
    categories: installed?.plan?.categoryResponses.length || 0,
    detailViews: installed?.detailViews.views.length || 0,
    confirmationViews: installed?.detailViews.confirmationViews.length || 0,
    utilityViews: installed?.active ? 3 : 0, lastError,
    v2FallbackReason: installed?.v2FallbackReason || "" };
}

function uninstall() {
  installed = null;
  lastError = "";
  pendingLiveReplacement = null;
  transferRateSamples = { productId: "", total: 0, points: [] };
}

const api = {
  syntheticUuid, detailViewId, loginCategoryId, loginActionCategoryId,
  loginPasswordCategoryId, loginSubmitCategoryId, loginPageViewId,
  loginActionViewId, registerCategoryId, registerActionCategoryId,
  registerPasswordCategoryId, registerConfirmCategoryId,
  registerSubmitCategoryId, registerPageViewId, registerActionViewId,
  signOutCategoryId, signOutActionCategoryId, signOutPageViewId,
  signOutActionViewId, confirmationViewId,
  buildDetailViews, buildCategoryResponses,
  buildCategoryLandingViews,
  buildDraftPlan, validateV2Layout, deriveV2VisualLayoutFromV1,
  buildV2Plan, overlayV2Experience,
  utilityViewIds, buildUtilityViews,
  rewriteSyntheticProductAction,
  overlayFullExperience, productsFromStoreSafe,
  matchProducts, submitSearchQuery,
  prepareLiveReplacement, commitLiveReplacement,
  install, installDraft, installDraftFromAdapter,
  overlayExperience: overlayInstalledExperience, prepareLocalExperience, categoryPage, isSyntheticCategory,
  syntheticView, refreshAccountViewsInExperience,
  refreshQueueViewInExperience,
  refreshInstallViewsInExperience,
  categoryDefaultView, loginCategoryDetailView,
  loginActionCategoryDetailView, accountFormViewForDetail,
  accountActionCategoryDetailView,
  accountActionCategoryKind,
  status, uninstall,
  confirmNavigationInExperience, confirmViewsInExperience, hasCommittedUtilityViews
};
api.__kfcFullOverlayRuntimeV1 = true;
if (typeof module !== "undefined" && module.exports) module.exports = api;
if (root) root.KfcFullOverlay = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
