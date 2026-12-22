"use strict";

(() => {
  const $ = id => document.getElementById(id);
  let token = "";
  let revision = 0;
  let draftRevision = 0;
  let draftSaved = true;
  let layout = null;
  let products = [];
  let idCounter = 0;
  let scanAvailable = false;
  let scanBusy = false;
  let catalogSnapshot = null;
  let detectedCatalog = null;
  let catalogRevision = 0;
  let artworkRoots = [];
  let consoles = [];
  let groups = [];
  let groupDrafts = [];
  let groupRevision = 0;

  function node(tag, className, text) {
    const item = document.createElement(tag);
    if (className) item.className = className;
    if (text !== undefined) item.textContent = text;
    return item;
  }
  function button(label, action, className = "") {
    const item = node("button", className, label);
    item.type = "button";
    item.addEventListener("click", action);
    return item;
  }
  function status(message, failure = false) {
    $("status").textContent = message;
    $("status").classList.toggle("error", failure);
  }
  async function api(route, method = "GET", payload) {
    const response = await fetch(route, { method,
      headers: { Authorization: `Bearer ${token}`,
        ...(payload === undefined ? {} : { "Content-Type": "application/json" }) },
      ...(payload === undefined ? {} : { body: JSON.stringify(payload) }) });
    let data;
    try { data = await response.json(); }
    catch { throw new Error(`Server returned HTTP ${response.status}`); }
    if (!response.ok) throw new Error(data.error || `HTTP ${response.status}`);
    return data;
  }
  function scanMetric(label, value) {
    const item = node("div", "scan-metric");
    item.append(node("strong", "", String(value)), node("span", "", label));
    return item;
  }
  function scanTime(value) {
    if (!value) return "Not run yet";
    const date = new Date(value);
    return Number.isNaN(date.getTime()) ? "Unknown" : date.toLocaleString();
  }
  function renderScanStats(data) {
    const metrics = $("scan-metrics");
    metrics.replaceChildren(
      scanMetric("Scan status", data.status || "Unknown"),
      scanMetric("Indexed", data.indexed ?? 0),
      scanMetric("Pending", data.pending ?? 0),
      scanMetric("Skipped", data.skipped ?? 0),
      scanMetric("Errors", data.errors ?? 0),
      scanMetric("Catalog revision", data.catalogRevision ?? "—"),
      scanMetric("Last run", scanTime(data.finishedAt || data.startedAt))
    );
  }
  function packageEditor(game, pkg, editButton) {
    const editor = node("form", "package-editor");
    editor.hidden = true;
    const type = node("select");
    for (const kind of ["base", "update", "dlc"]) {
      const option = node("option", "", kind === "dlc" ? "Add-on" :
        kind[0].toUpperCase() + kind.slice(1));
      option.value = kind;
      type.append(option);
    }
    type.value = pkg.type;
    const title = node("input");
    title.type = "text";
    title.maxLength = 160;
    title.value = pkg.title || "";
    const gameId = node("input");
    gameId.type = "text";
    gameId.maxLength = 80;
    gameId.value = game.id;
    const labeled = (label, input) => {
      const wrapper = node("label", "package-field");
      wrapper.append(node("span", "", label), input);
      return wrapper;
    };
    const actions = node("div", "package-actions");
    const save = node("button", "primary", "Save package");
    save.type = "submit";
    const cancel = button("Cancel", () => {
      editor.hidden = true;
      editButton.hidden = false;
    }, "secondary");
    actions.append(save, cancel);
    const message = node("p", "package-error");
    message.setAttribute("role", "alert");
    editor.append(labeled("Package type", type),
      labeled("Package title", title),
      labeled("Group under game ID", gameId), actions, message);
    editor.addEventListener("submit", async event => {
      event.preventDefault();
      const patch = {};
      if (type.value !== pkg.type) patch.type = type.value;
      if (title.value.trim() !== pkg.title) patch.title = title.value.trim();
      if (gameId.value.trim() !== game.id) patch.gameId = gameId.value.trim();
      if (!Object.keys(patch).length) {
        editor.hidden = true;
        editButton.hidden = false;
        return;
      }
      save.disabled = true;
      message.textContent = "Saving package…";
      try {
        await api(`/api/admin/packages/${encodeURIComponent(pkg.id)}`, "PATCH", patch);
        await loadDiscovery();
        try {
          const latest = await api("/api/admin/native-store/layout-v2/active");
          products = latest.products;
          render();
        } catch { /* The package edit is saved even if the layout cannot refresh. */ }
        $("discovery-message").textContent = "Package updated. The next Store catalog refresh will include the change.";
      } catch (cause) {
        message.textContent = cause.message;
      } finally { save.disabled = false; }
    });
    return editor;
  }
  function gameEditor(game, editButton) {
    const editor = node("form", "package-editor game-editor");
    editor.hidden = true;
    const field = (label, input) => {
      const wrapper = node("label", "package-field");
      wrapper.append(node("span", "", label), input);
      return wrapper;
    };
    const title = node("input");
    title.type = "text";
    title.required = true;
    title.maxLength = 200;
    title.value = game.title || "";
    const description = node("textarea");
    description.maxLength = 5000;
    description.value = game.description || "";
    const genres = node("input");
    genres.type = "text";
    genres.maxLength = 1600;
    genres.value = Array.isArray(game.genres) ? game.genres.join(", ") : "";
    const hidden = node("input");
    hidden.type = "checkbox";
    hidden.checked = game.hidden === true;
    const imageField = (kind, current) => {
      const wrapper = node("div", "image-editor");
      const directory = node("select");
      for (const root of artworkRoots) {
        const option = node("option", "", root);
        option.value = root;
        directory.append(option);
      }
      if (current?.directory && !artworkRoots.includes(current.directory)) {
        const option = node("option", "", current.directory);
        option.value = current.directory;
        directory.append(option);
      }
      directory.value = current?.directory ||
        (artworkRoots.includes("metadata") ? "metadata" : artworkRoots[0] || "");
      const file = node("input");
      file.type = "text";
      file.maxLength = 1024;
      file.placeholder = `Optional ${kind} image file`;
      file.value = current?.file || current?.path || "";
      wrapper.append(field(`${kind[0].toUpperCase() + kind.slice(1)} artwork folder`, directory),
        field(`${kind[0].toUpperCase() + kind.slice(1)} image file`, file));
      return { wrapper, directory, file };
    };
    const cover = imageField("cover", game.cover);
    const hero = imageField("hero", game.hero);
    const visibility = node("label", "package-field inline");
    visibility.append(hidden, node("span", "", "Hide this game from the Store"));
    const actions = node("div", "package-actions");
    const save = node("button", "primary", "Save game");
    save.type = "submit";
    const reset = button("Use detected details", () => {
      const detected = detectedCatalog?.games?.find(item => item.id === game.id);
      if (!detected) return;
      title.value = detected.title || "";
      description.value = detected.description || "";
      genres.value = Array.isArray(detected.genres) ? detected.genres.join(", ") : "";
      hidden.checked = detected.hidden === true;
      for (const [kind, inputs] of [["cover", cover], ["hero", hero]]) {
        inputs.directory.value = detected[kind]?.directory ||
          (artworkRoots.includes("metadata") ? "metadata" : artworkRoots[0] || "");
        inputs.file.value = detected[kind]?.file || detected[kind]?.path || "";
      }
    }, "secondary");
    reset.disabled = !detectedCatalog;
    const cancel = button("Cancel", () => {
      editor.hidden = true;
      editButton.hidden = false;
    }, "secondary");
    actions.append(save, reset, cancel);
    const message = node("p", "package-error");
    message.setAttribute("role", "alert");
    editor.append(field("Game title", title), field("Description", description),
      field("Genres (comma separated)", genres), cover.wrapper, hero.wrapper,
      visibility, actions, message);
    editor.addEventListener("submit", async event => {
      event.preventDefault();
      if (!catalogSnapshot) return;
      const edited = JSON.parse(JSON.stringify(catalogSnapshot));
      const target = edited.games.find(item => item.id === game.id);
      if (!target) { message.textContent = "This game changed. Refresh the catalog."; return; }
      const detected = detectedCatalog?.games?.find(item => item.id === game.id);
      const assign = (key, value) => {
        const baseline = detected?.[key];
        if (detected && (JSON.stringify(value) === JSON.stringify(baseline) ||
            (value === null || value === false || value === "" ||
             Array.isArray(value) && !value.length) && baseline === undefined))
          delete target[key];
        else target[key] = value;
      };
      const genreList = genres.value.split(",").map(value => value.trim()).filter(Boolean);
      if (genreList.length > 20 || genreList.some(value => value.length > 80)) {
        message.textContent = "Use at most 20 genres, each under 80 characters.";
        return;
      }
      assign("title", title.value.trim());
      assign("description", description.value.trim().replace(/\s+/g, " "));
      assign("genres", genreList);
      assign("hidden", hidden.checked);
      for (const [kind, inputs] of [["cover", cover], ["hero", hero]]) {
        const file = inputs.file.value.trim();
        assign(kind, file ? { directory: inputs.directory.value, file } : null);
      }
      save.disabled = true;
      message.textContent = "Saving game…";
      try {
        await api("/api/admin/catalog", "PUT", { revision: catalogRevision, catalog: edited });
        await loadDiscovery();
        try {
          const latest = await api("/api/admin/native-store/layout-v2/active");
          products = latest.products;
          render();
        } catch { /* The game edit is saved even if the layout cannot refresh. */ }
        $("discovery-message").textContent = "Game updated. The next Store catalog refresh will include the change.";
      } catch (cause) {
        message.textContent = cause.message;
      } finally { save.disabled = false; }
    });
    return editor;
  }
  function renderDiscoveredCatalog(data) {
    catalogSnapshot = data.catalog;
    detectedCatalog = data.detected;
    catalogRevision = data.revision;
    artworkRoots = Array.isArray(data.artworkRoots) ? data.artworkRoots : [];
    const games = Array.isArray(data.catalog?.games) ? data.catalog.games : [];
    const packageCount = games.reduce((total, game) =>
      total + (Array.isArray(game.packages) ? game.packages.length : 0), 0);
    $("catalog-count").textContent = `${games.length} games · ${packageCount} packages`;
    const root = $("discovered-games");
    const openGames = new Set([...root.querySelectorAll("details[open]")]
      .map(item => item.dataset.gameId));
    root.replaceChildren();
    if (!games.length) {
      root.append(node("p", "empty-catalog", "No packages are indexed yet. Add PKGs to a configured folder and rescan after the files finish copying."));
      return;
    }
    for (const game of games) {
      const item = node("details", "discovered-game");
      item.dataset.gameId = game.id;
      item.open = openGames.has(game.id);
      const summary = node("summary");
      const count = Array.isArray(game.packages) ? game.packages.length : 0;
      summary.append(node("strong", "", `${game.title || game.id || "Untitled game"}${game.hidden ? " (hidden)" : ""}`),
        node("span", "", `${game.platform || "Unknown"} · ${game.id || ""} · ${count} ${count === 1 ? "package" : "packages"}`));
      item.append(summary);
      const editGame = button("Edit game details", () => {
        gameForm.hidden = false;
        editGame.hidden = true;
      }, "secondary edit-game");
      const gameForm = gameEditor(game, editGame);
      item.append(editGame, gameForm);
      const list = node("ul", "discovered-packages");
      for (const pkg of game.packages || []) {
        const row = node("li");
        const filename = pkg.file?.path || pkg.file?.file || "";
        const info = node("div", "package-info");
        info.append(node("strong", "", pkg.title || filename || "Package"),
          node("span", "", [pkg.type || "package", pkg.version || "",
            filename].filter(Boolean).join(" · ")));
        row.append(info);
        if (scanAvailable) {
          const edit = button("Edit", () => {
            editor.hidden = false;
            edit.hidden = true;
          }, "secondary");
          edit.classList.add("edit-package");
          const editor = packageEditor(game, pkg, edit);
          row.append(edit, editor);
        }
        list.append(row);
      }
      item.append(list);
      root.append(item);
    }
  }
  async function loadDiscovery() {
    $("discovery-message").textContent = "Checking package folders and catalog…";
    const [scan, catalog] = await Promise.allSettled([
      api("/api/admin/scan"), api("/api/admin/catalog")
    ]);
    scanAvailable = scan.status === "fulfilled";
    $("rescan").disabled = !scanAvailable || scanBusy;
    if (scanAvailable) renderScanStats(scan.value);
    else $("scan-metrics").replaceChildren();
    if (catalog.status === "fulfilled") renderDiscoveredCatalog(catalog.value);
    else {
      $("catalog-count").textContent = "";
      $("discovered-games").replaceChildren();
    }
    const issues = [];
    if (!scanAvailable) issues.push(`Scan status: ${scan.reason.message}`);
    if (catalog.status !== "fulfilled")
      issues.push(`Catalog: ${catalog.reason.message}`);
    $("discovery-message").textContent = issues.length ? issues.join(" ") :
      (scan.value.error || (scan.value.pending ?
        "Some packages are still settling. Rescan after copying finishes." :
        "Catalog is ready. Open a game to see its packages."));
  }
  async function rescan() {
    if (!scanAvailable || scanBusy) return;
    scanBusy = true;
    $("rescan").disabled = true;
    $("discovery-message").textContent = "Scanning package folders…";
    try {
      await api("/api/admin/scan", "POST", {});
      await loadDiscovery();
      try {
        const latest = await api("/api/admin/native-store/layout-v2/active");
        products = latest.products;
        render();
      } catch { /* The scan is complete even if layout choices cannot refresh. */ }
    } catch (cause) {
      $("discovery-message").textContent = cause.message;
    } finally {
      scanBusy = false;
      $("rescan").disabled = !scanAvailable;
    }
  }
  const ACCESS_PERMISSIONS = [
    ["catalog.read", "Browse catalog"],
    ["package.download", "Download packages"]
  ];
  function accessCheck(label, checked) {
    const wrapper = node("label", "access-check");
    const input = node("input");
    input.type = "checkbox";
    input.checked = checked;
    wrapper.append(input, node("span", "", label));
    return { wrapper, input };
  }
  function renderConsoles() {
    const root = $("consoles");
    root.replaceChildren();
    $("console-count").textContent = `${consoles.length} ${consoles.length === 1 ? "console" : "consoles"}`;
    if (!consoles.length) {
      root.append(node("p", "empty-catalog", "No consoles have connected to this Store yet."));
      return;
    }
    for (const console of consoles) {
      const card = node("article", "access-card");
      const heading = node("div", "access-card-heading");
      heading.append(node("code", "", console.consoleId),
        node("span", "access-state", console.revoked ? "Revoked" :
          console.approved ? "Approved" : "Awaiting approval"));
      card.append(heading);
      if (console.revoked) {
        root.append(card);
        continue;
      }
      const form = node("form", "console-form");
      const approved = accessCheck("Approved", !!console.approved);
      const speed = node("input");
      speed.type = "number";
      speed.min = "1";
      speed.max = "10000";
      speed.required = true;
      speed.value = console.speedLimitMbps;
      const speedLabel = node("label", "access-field");
      speedLabel.append(node("span", "", "Download speed (Mb/s)"), speed);
      const settings = node("div", "console-settings");
      settings.append(approved.wrapper, speedLabel);
      const permissions = node("fieldset", "access-fieldset");
      permissions.append(node("legend", "", "Direct permissions"));
      const permissionInputs = ACCESS_PERMISSIONS.map(([id, label]) => {
        const check = accessCheck(label, (console.permissions || []).includes(id));
        permissions.append(check.wrapper);
        return { id, input: check.input };
      });
      const memberships = node("fieldset", "access-fieldset");
      memberships.append(node("legend", "", "Groups"));
      const groupInputs = groups.map(group => {
        const check = accessCheck(group.name,
          (console.groups || []).includes(group.id));
        memberships.append(check.wrapper);
        return { id: group.id, input: check.input };
      });
      if (!groups.length) memberships.append(node("p", "", "No groups saved yet."));
      const save = node("button", "primary", "Save console");
      save.type = "submit";
      form.append(settings, permissions, memberships, save);
      form.addEventListener("submit", async event => {
        event.preventDefault();
        save.disabled = true;
        $("access-message").textContent = "Saving console access…";
        try {
          await api(`/api/admin/consoles/${encodeURIComponent(console.consoleId)}`,
            "PATCH", {
              approved: approved.input.checked,
              speedLimitMbps: Number(speed.value),
              permissions: permissionInputs.filter(item => item.input.checked)
                .map(item => item.id),
              groups: groupInputs.filter(item => item.input.checked)
                .map(item => item.id)
            });
          const data = await api("/api/admin/consoles");
          consoles = data.items;
          renderConsoles();
          $("access-message").textContent = "Console access saved.";
        } catch (cause) {
          $("access-message").textContent = cause.message;
        } finally { save.disabled = false; }
      });
      card.append(form);
      root.append(card);
    }
  }
  function renderGroups() {
    const root = $("groups");
    root.replaceChildren();
    if (!groupDrafts.length)
      root.append(node("p", "empty-catalog", "No groups yet. Add one to share permissions across consoles."));
    for (const group of groupDrafts) {
      const card = node("div", "access-card");
      const name = node("input");
      name.type = "text";
      name.maxLength = 80;
      name.required = true;
      name.value = group.name;
      name.addEventListener("input", () => {
        group.name = name.value;
        $("groups-message").textContent = "Unsaved group changes.";
      });
      const label = node("label", "access-field");
      label.append(node("span", "", `Group ${group.id}`), name);
      card.append(label);
      for (const [id, title] of ACCESS_PERMISSIONS) {
        const check = accessCheck(title, group.permissions.includes(id));
        check.input.addEventListener("change", () => {
          group.permissions = group.permissions.filter(permission => permission !== id);
          if (check.input.checked) group.permissions.push(id);
          $("groups-message").textContent = "Unsaved group changes.";
        });
        card.append(check.wrapper);
      }
      root.append(card);
    }
  }
  async function loadAccess() {
    $("access-message").textContent = "Loading console access…";
    const [consoleResult, groupResult] = await Promise.allSettled([
      api("/api/admin/consoles"), api("/api/admin/groups")
    ]);
    if (groupResult.status === "fulfilled") {
      groupRevision = groupResult.value.revision;
      groups = groupResult.value.items;
      groupDrafts = structuredClone(groups);
      renderGroups();
    }
    if (consoleResult.status === "fulfilled") {
      consoles = consoleResult.value.items;
      renderConsoles();
    }
    const issues = [];
    if (consoleResult.status !== "fulfilled") issues.push(consoleResult.reason.message);
    if (groupResult.status !== "fulfilled") issues.push(groupResult.reason.message);
    $("access-message").textContent = issues.length ? issues.join(" ") :
      "Choose a console to change its access and download speed.";
  }
  function addGroup() {
    if (groupDrafts.length >= 100) return $("groups-message").textContent =
      "The server supports at most 100 groups.";
    groupDrafts.push({ id: uniqueId("group", groupDrafts),
      name: "New group", permissions: [] });
    renderGroups();
    $("groups-message").textContent = "Unsaved group changes. Save groups to make them available to consoles.";
  }
  async function saveGroups() {
    const save = $("save-groups");
    save.disabled = true;
    $("groups-message").textContent = "Saving groups…";
    try {
      const data = await api("/api/admin/groups", "PUT", {
        revision: groupRevision, items: groupDrafts
      });
      groupRevision = data.revision;
      groups = data.items;
      groupDrafts = structuredClone(groups);
      renderGroups();
      renderConsoles();
      $("groups-message").textContent = "Groups saved.";
    } catch (cause) {
      $("groups-message").textContent = cause.message;
    } finally { save.disabled = false; }
  }
  function dirty() {
    draftSaved = false;
    status("Unsaved changes. Preview, then save the draft before publishing.");
  }
  function move(items, index, offset) {
    const target = index + offset;
    if (target < 0 || target >= items.length) return;
    [items[index], items[target]] = [items[target], items[index]];
    dirty(); render();
  }
  function uniqueId(prefix, existing) {
    let candidate;
    do { candidate = `${prefix}-${Date.now().toString(36)}-${++idCounter}`; }
    while (existing.some(item => item.id === candidate));
    return candidate;
  }
  function addTab() {
    if (layout.tabs.length >= 12) return status("The Store supports at most 12 tabs.", true);
    layout.tabs.push({ id: uniqueId("tab", layout.tabs), label: "New tab",
      visible: true, sections: [{ id: "section-1", type: "grid", title: "All games",
        headline: "", summary: "", visible: true,
        layout: { width: "full", height: "standard", columns: 4 },
        featuredProductId: "", artworkMode: "auto", pool: "all",
        pinnedProductIds: [], excludedProductIds: [], includeNew: true, limit: null }] });
    dirty(); render();
  }
  function addSection(tab) {
    if (tab.sections.length >= 20) return status("A tab supports at most 20 sections.", true);
    tab.sections.push({ id: uniqueId("section", tab.sections), type: "shelf",
      title: "New shelf", headline: "", summary: "", visible: true,
      layout: { width: "full", height: "standard", columns: 4 },
      featuredProductId: "", artworkMode: "auto", pool: "base",
      pinnedProductIds: [], excludedProductIds: [], includeNew: true, limit: null });
    dirty(); render();
  }
  function textInput(value, change, placeholder = "") {
    const input = node("input"); input.type = "text";
    input.value = value; input.placeholder = placeholder;
    input.addEventListener("input", () => { change(input.value); dirty(); });
    return input;
  }
  function checkInput(value, change) {
    const input = node("input"); input.type = "checkbox"; input.checked = value;
    input.addEventListener("change", () => { change(input.checked); dirty(); });
    return input;
  }
  function selectInput(options, value, change) {
    const input = node("select");
    for (const [id, label] of options) {
      const option = node("option", "", label);
      option.value = id; option.selected = value === id; input.append(option);
    }
    input.addEventListener("change", () => { change(input.value); dirty(); });
    return input;
  }
  function field(label, input, hint) {
    const wrap = node("div", "field");
    wrap.append(node("label", "", label), input);
    if (hint) wrap.append(node("small", "", hint));
    return wrap;
  }
  function productOptions(includeBlank = false) {
    return [...(includeBlank ? [["", "Automatic"]] : []),
      ...products.map(product => [product.id, product.name])];
  }
  function multiProducts(ids, change) {
    const input = node("select"); input.multiple = true; input.size = 6;
    const selected = new Set(ids);
    for (const [id, label] of productOptions()) {
      const option = node("option", "", label);
      option.value = id; option.selected = selected.has(id); input.append(option);
    }
    input.addEventListener("change", () => {
      change([...input.selectedOptions].map(item => item.value)); dirty();
    });
    return input;
  }
  function sectionCard(tab, section, index) {
    const card = node("article", "section-card");
    const header = node("div", "section-header");
    const title = textInput(section.title, value => { section.title = value; }, "Shelf title");
    title.setAttribute("aria-label", "Section title");
    const visible = node("label", "inline", "Visible");
    visible.append(checkInput(section.visible, value => { section.visible = value; }));
    const movement = node("div", "move-buttons");
    movement.append(button("↑", () => move(tab.sections, index, -1)),
      button("↓", () => move(tab.sections, index, 1)),
      button("Remove", () => {
        if (tab.sections.length <= 1) return status("A tab needs at least one section.", true);
        tab.sections.splice(index, 1); dirty(); render();
      }, "danger"));
    header.append(title, visible, movement);
    const details = node("details");
    details.append(node("summary", "", "Section options"));
    const fields = node("div", "section-fields");
    fields.append(
      field("Type", selectInput([["hero", "Hero"], ["banner", "Banner"],
        ["shelf", "Shelf"], ["grid", "Grid"]], section.type,
        value => { section.type = value; })),
      field("Product pool", selectInput([["auto", "Automatic"], ["all", "All packages"],
        ["base", "Base games"], ["ps5", "PS5 games"], ["ps4", "PS4 games"],
        ["update", "Updates"], ["dlc", "Add-ons"], ["extras", "Updates and add-ons"]],
        section.pool, value => { section.pool = value; })),
      field("Featured game", selectInput(productOptions(true), section.featuredProductId,
        value => { section.featuredProductId = value; })),
      field("Pinned games", multiProducts(section.pinnedProductIds,
        value => { section.pinnedProductIds = value; }),
        "Use Ctrl or Command to select multiple games."),
      field("Excluded games", multiProducts(section.excludedProductIds,
        value => { section.excludedProductIds = value; }),
        "These games will not appear in this section."),
      field("Artwork", selectInput([["auto", "Automatic"], ["campaign", "Campaign"],
        ["hero", "Hero"], ["cover", "Cover"]], section.artworkMode,
        value => { section.artworkMode = value; })),
      field("Width", selectInput([["full", "Full"], ["half", "Half"],
        ["third", "Third"]], section.layout.width,
        value => { section.layout.width = value; })),
      field("Height", selectInput([["compact", "Compact"], ["standard", "Standard"],
        ["tall", "Tall"]], section.layout.height,
        value => { section.layout.height = value; }))
    );
    const columns = node("input"); columns.type = "number";
    columns.min = "2"; columns.max = "6"; columns.value = section.layout.columns;
    columns.addEventListener("change", () => {
      section.layout.columns = Number(columns.value); dirty();
    });
    const limit = node("input"); limit.type = "number";
    limit.min = "1"; limit.max = "100"; limit.placeholder = "Automatic";
    limit.value = section.limit ?? "";
    limit.addEventListener("change", () => {
      section.limit = limit.value ? Number(limit.value) : null; dirty();
    });
    const includeNew = node("div", "inline");
    includeNew.append(checkInput(section.includeNew,
      value => { section.includeNew = value; }), node("span", "", "Add new games automatically"));
    fields.append(field("Grid columns", columns), field("Game limit", limit),
      field("Automatic games", includeNew),
      field("Banner headline", textInput(section.headline,
        value => { section.headline = value; })),
      field("Description", textInput(section.summary,
        value => { section.summary = value; })));
    details.append(fields);
    card.append(header, details);
    return card;
  }
  function render() {
    $("revision").textContent = `Published revision ${revision} · Draft ${draftRevision} · ${products.length} products`;
    const root = $("tabs"); root.replaceChildren();
    layout.tabs.forEach((tab, index) => {
      const card = node("article", "tab-card");
      const header = node("div", "tab-header");
      const label = node("div", "label-wrap");
      label.append(node("strong", "", "Tab"), textInput(tab.label,
        value => { tab.label = value; }));
      const visible = node("label", "inline", "Visible");
      visible.append(checkInput(tab.visible, value => { tab.visible = value; }));
      const movement = node("div", "move-buttons");
      movement.append(button("↑", () => move(layout.tabs, index, -1)),
        button("↓", () => move(layout.tabs, index, 1)),
        button("Remove tab", () => {
          if (layout.tabs.length <= 1) return status("Keep at least one tab.", true);
          layout.tabs.splice(index, 1); dirty(); render();
        }, "danger"));
      header.append(label, visible, movement);
      const sections = node("div", "section-list");
      tab.sections.forEach((section, sectionIndex) =>
        sections.append(sectionCard(tab, section, sectionIndex)));
      card.append(header, sections, button("Add shelf or section",
        () => addSection(tab), "add-section secondary"));
      root.append(card);
    });
  }
  async function loadHistory() {
    const data = await api("/api/admin/native-store/layout-v2/active/history");
    const list = $("history-revision");
    list.replaceChildren();
    for (const item of data.items) {
      const option = node("option", "", `Revision ${item.revision}${item.updatedAt ?
        ` · ${new Date(item.updatedAt).toLocaleString()}` : " · original"}`);
      option.value = String(item.revision);
      list.append(option);
    }
    $("restore-layout").disabled = !data.items.length;
  }
  async function load() {
    const supplied = $("token").value.trim();
    if (supplied) token = supplied;
    if (!token) return status("Enter an administrator token.", true);
    try {
      const [active, draft] = await Promise.all([
        api("/api/admin/native-store/layout-v2/active"),
        api("/api/admin/native-store/layout-v2/draft")]);
      layout = structuredClone(draft.layout);
      revision = active.revision;
      draftRevision = draft.revision;
      draftSaved = true;
      products = draft.products;
      $("token").value = "";
      $("workspace").hidden = false;
      $("preview-panel").hidden = true;
      render(); status("Editor loaded. Changes are local until you save the draft.");
      void loadHistory().catch(cause => status(cause.message, true));
      void loadDiscovery();
      void loadAccess();
    } catch (cause) { status(cause.message, true); }
  }
  async function preview() {
    if (!layout) return;
    try {
      const data = await api("/api/admin/native-store/layout-v2/draft/preview",
        "POST", { layout });
      const root = $("preview-tabs"); root.replaceChildren();
      for (const tab of data.tabs) {
        const tabNode = node("div", "preview-tab");
        tabNode.append(node("h3", "", tab.label));
        for (const section of tab.sections) {
          const sectionNode = node("div", "preview-section");
          sectionNode.append(node("h4", "", section.title),
            node("p", "", (section.items || []).map(item => item.name).join(" · ") ||
              "No games in this section"));
          tabNode.append(sectionNode);
        }
        root.append(tabNode);
      }
      $("preview-panel").hidden = false;
      status(data.nativeCompatibility?.supported ?
        `Preview fits the Store${data.bytes === null ? "" : ` (${data.bytes} bytes)`}. Save the draft, then publish.` :
        `This layout cannot be published yet. ${data.nativeCompatibility?.reason || "It does not fit the current Store."}`,
        !data.nativeCompatibility?.supported);
    } catch (cause) { status(cause.message, true); }
  }
  async function saveDraft() {
    if (!layout) return;
    const submitted = structuredClone(layout);
    const submittedText = JSON.stringify(submitted);
    draftSaved = false;
    try {
      const data = await api("/api/admin/native-store/layout-v2/draft",
        "PUT", { revision: draftRevision, layout: submitted });
      draftRevision = data.revision;
      draftSaved = JSON.stringify(layout) === submittedText;
      render();
      if (!draftSaved) {
        status(`Draft ${draftRevision} saved. You have newer unsaved changes; save again before publishing.`);
        return;
      }
      status(data.nativeCompatibility?.supported ?
        `Draft ${draftRevision} saved. Publish when ready.` :
        `Draft ${draftRevision} saved, but cannot publish yet: ${data.nativeCompatibility?.reason || "Layout does not fit the Store."}`,
      !data.nativeCompatibility?.supported);
    } catch (cause) { status(cause.message, true); }
  }
  async function publish() {
    if (!layout) return;
    if (!draftSaved) return status("Save the draft before publishing.", true);
    try {
      const data = await api("/api/admin/native-store/layout-v2/active/publish",
        "POST", { activeRevision: revision, draftRevision });
      revision = data.revision;
      render();
      status(`Published revision ${revision}. Reopen the Store to see it.`);
      void loadHistory().catch(cause => status(cause.message, true));
    } catch (cause) { status(cause.message, true); }
  }
  async function restoreLayout() {
    const sourceRevision = Number($("history-revision").value);
    if (!Number.isInteger(sourceRevision) || !$("history-revision").value)
      return status("Choose a published revision to restore.", true);
    try {
      const data = await api("/api/admin/native-store/layout-v2/active/rollback",
        "POST", { activeRevision: revision, sourceRevision });
      revision = data.revision;
      layout = structuredClone(data.layout);
      draftSaved = false;
      render();
      status(`Restored revision ${sourceRevision} as published revision ${revision}. Save it as a draft to edit further.`);
      void loadHistory().catch(cause => status(cause.message, true));
    } catch (cause) { status(cause.message, true); }
  }
  async function publishLegacy() {
    if (!layout) return;
    if (!draftSaved) return status("Save the draft before publishing.", true);
    try {
      const native = await api("/api/admin/native-store/layout");
      const data = await api("/api/admin/native-store/layout-v2/draft/publish",
        "POST", { draftRevision, nativeRevision: native.revision });
      status(`Published revision ${data.revision} for older Store clients.`);
    } catch (cause) { status(cause.message, true); }
  }

  $("connect").addEventListener("click", load);
  $("token").addEventListener("keydown", event => {
    if (event.key === "Enter") { event.preventDefault(); load(); }
  });
  $("add-tab").addEventListener("click", addTab);
  $("preview").addEventListener("click", preview);
  $("save-draft").addEventListener("click", saveDraft);
  $("publish").addEventListener("click", publish);
  $("restore-layout").addEventListener("click", restoreLayout);
  $("publish-legacy").addEventListener("click", publishLegacy);
  $("rescan").addEventListener("click", rescan);
  $("refresh-access").addEventListener("click", loadAccess);
  $("add-group").addEventListener("click", addGroup);
  $("save-groups").addEventListener("click", saveGroups);
})();
