"use strict";

const setupKey = location.pathname.split("/")[2] || "";
const $ = id => document.getElementById(id);
let setupInfo;
let pickerTarget;
let pickerPath = "";
let pickerParent = "";
let pickerRequest = 0;
let previousPort = "4178";

async function request(route, payload) {
  const response = await fetch(route, {
    method: payload === undefined ? "GET" : "POST",
    headers: { "X-Setup-Key": setupKey,
      ...(payload === undefined ? {} : { "Content-Type": "application/json" }) },
    body: payload === undefined ? undefined : JSON.stringify(payload)
  });
  const data = await response.json().catch(() => ({}));
  if (!response.ok) throw new Error(data.error || "The server could not finish this step.");
  return data;
}

function showError(message) {
  $("error").textContent = message;
  $("error").hidden = !message;
}

function addFolder(value = "") {
  const row = document.createElement("div");
  row.className = "folder-row";
  const label = document.createElement("label");
  label.textContent = "Package folder";
  const line = document.createElement("div");
  line.className = "folder-actions";
  const input = document.createElement("input");
  input.type = "text";
  input.placeholder = "Choose a folder or paste its path";
  input.value = value;
  input.required = true;
  input.setAttribute("aria-label", "Package folder path");
  const status = document.createElement("small");
  status.className = "folder-status";
  const browse = document.createElement("button");
  browse.type = "button"; browse.className = "secondary"; browse.textContent = "Browse";
  browse.addEventListener("click", () => openPicker(input));
  const check = document.createElement("button");
  check.type = "button"; check.className = "secondary"; check.textContent = "Check";
  check.addEventListener("click", () => checkFolder(input, status, true));
  const remove = document.createElement("button");
  remove.type = "button"; remove.className = "secondary"; remove.textContent = "Remove";
  remove.addEventListener("click", () => row.remove());
  line.append(input, browse, check, remove);
  row.append(label, line, status);
  $("packageFolders").append(row);
  return input;
}

async function checkFolder(input, status, scanPackages = false) {
  status.className = status.className.replace(/\s(?:good|bad)/g, "");
  status.textContent = "Checking folder…";
  try {
    const result = await request("/api/setup/check-directory",
      { path: input.value, scanPackages });
    const empty = scanPackages && result.readable && result.pkgFilesTotal === 0;
    status.classList.add(result.readable && !empty ? "good" : "bad");
    status.textContent = !result.readable ? result.message : scanPackages ?
      empty ? "No PKGs found in this folder or its subfolders. Choose a folder that contains your games." :
        `Found ${result.pkgFilesTotal}${result.pkgFilesTruncated ? "+" : ""} PKG files in this folder and its subfolders.` +
        (result.unreadableDirectories ? ` ${result.unreadableDirectories} subfolders could not be read.` : "") :
      "Folder is readable.";
    if (result.readable) input.value = result.path;
    return result.readable;
  } catch (cause) {
    status.classList.add("bad");
    status.textContent = cause.message;
    return false;
  }
}

async function showFolder(input) {
  const error = $("folderError");
  const requestId = ++pickerRequest;
  pickerPath = "";
  $("selectFolder").disabled = true;
  error.hidden = true;
  $("folderList").replaceChildren();
  try {
    const result = await request("/api/setup/list-directories", { path: input });
    if (requestId !== pickerRequest) return;
    pickerPath = result.path;
    pickerParent = result.parent;
    $("folderPath").value = result.path;
    const list = $("folderList");
    if (!result.entries.length) {
      const empty = document.createElement("p");
      empty.className = "hint"; empty.textContent = "No subfolders here. You can select this folder.";
      list.append(empty);
    }
    for (const name of result.entries) {
      const button = document.createElement("button");
      button.type = "button"; button.textContent = "📁  " + name;
      button.addEventListener("click", () => showFolder(
        pickerPath.replace(/[\\/]$/, "") +
        (pickerPath.includes("\\") ? "\\" : "/") + name));
      list.append(button);
    }
    $("selectFolder").disabled = false;
  } catch (cause) {
    if (requestId !== pickerRequest) return;
    error.textContent = cause.message || "Could not open this folder.";
    error.hidden = false;
  }
}

function openPicker(target) {
  pickerTarget = target;
  $("folderDialog").showModal();
  void showFolder(target.value || setupInfo.homeDirectory);
}

$("addFolder").addEventListener("click", () => addFolder());
$("port").addEventListener("change", () => {
  try {
    const address = new URL($("publicOrigin").value);
    if (address.port === previousPort) {
      address.port = $("port").value;
      $("publicOrigin").value = address.origin;
    }
  } catch { /* The user can finish entering the address. */ }
  previousPort = $("port").value;
});
$("browseArtwork").addEventListener("click", () => openPicker($("artworkDirectory")));
$("checkArtwork").addEventListener("click", () => {
  if ($("artworkDirectory").value) void checkFolder($("artworkDirectory"), $("artworkStatus"));
});
$("closeDialog").addEventListener("click", () => $("folderDialog").close());
$("folderPath").addEventListener("input", () => {
  // Do not let a response from the previous folder replace a path being typed.
  pickerRequest++;
  pickerPath = "";
  $("selectFolder").disabled = true;
});
$("goFolder").addEventListener("click", () => void showFolder($("folderPath").value));
$("folderPath").addEventListener("keydown", event => {
  if (event.key === "Enter") { event.preventDefault(); void showFolder(event.currentTarget.value); }
});
$("upFolder").addEventListener("click", () => {
  void showFolder(pickerParent || pickerPath);
});
$("selectFolder").addEventListener("click", () => {
  if (!pickerTarget || !pickerPath) return;
  pickerTarget.value = pickerPath;
  $("folderDialog").close();
  const status = pickerTarget.id === "artworkDirectory" ? $("artworkStatus") :
    pickerTarget.closest(".folder-row").querySelector(".folder-status");
  void checkFolder(pickerTarget, status, pickerTarget.id !== "artworkDirectory");
});

$("setupForm").addEventListener("submit", async event => {
  event.preventDefault();
  showError("");
  const button = $("finish");
  const folders = [...document.querySelectorAll(".folder-row input")];
  if (!$("password").value || $("password").value !== $("confirmPassword").value)
    return showError("The two admin passwords must match.");
  if (!folders.length) return showError("Choose at least one package folder.");
  button.disabled = true;
  button.textContent = "Checking and creating your Store…";
  try {
    const result = await request("/api/setup/complete", {
      password: $("password").value,
      confirmPassword: $("confirmPassword").value,
      packageDirectories: folders.map(input => input.value.trim()),
      artworkDirectory: $("artworkDirectory").value.trim(),
      publicOrigin: $("publicOrigin").value.trim(),
      port: Number($("port").value),
      defaultSpeedLimitMbps: Number($("speed").value),
      autoApproveConsoles: $("autoApprove").checked
    });
    $("setupForm").hidden = true;
    $("complete").hidden = false;
    $("finalOrigin").textContent = result.publicOrigin;
    $("adminLink").href = result.adminUrl;
    setTimeout(() => location.assign(result.adminUrl), 2200);
  } catch (cause) {
    showError(cause.message);
    button.disabled = false;
    button.textContent = "Create my Store";
  }
});

async function init() {
  try {
    setupInfo = await request("/api/setup/status");
    const settings = setupInfo.settings;
    $("port").value = settings.port;
    previousPort = String(settings.port);
    $("publicOrigin").value = settings.publicOrigin;
    $("speed").value = settings.defaultSpeedLimitMbps;
    $("autoApprove").checked = settings.autoApproveConsoles;
    $("artworkDirectory").value = settings.artworkDirectory;
    for (const dir of settings.packageDirectories.length ?
      settings.packageDirectories : [""]) addFolder(dir);
    for (const entry of setupInfo.addresses) {
      const button = document.createElement("button");
      button.type = "button"; button.className = "secondary";
      button.textContent = `Use ${entry.address} (${entry.name})`;
      button.addEventListener("click", () =>
        $("publicOrigin").value = `http://${entry.address}:${$("port").value}`);
      $("addresses").append(button);
    }
    for (const drive of setupInfo.roots || []) {
      const button = document.createElement("button");
      button.type = "button"; button.className = "secondary";
      button.textContent = drive;
      button.addEventListener("click", () => void showFolder(drive));
      $("drives").append(button);
    }
  } catch (cause) { showError(cause.message); }
}
void init();
