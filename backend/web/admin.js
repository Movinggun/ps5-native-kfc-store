"use strict";

(() => {
  const $ = id => document.getElementById(id);
  let token = "";
  let revision = 0;
  let layout = null;
  let products = [];
  let idCounter = 0;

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
  function dirty() { status("Unpublished changes. Preview, then publish when ready."); }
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
    $("revision").textContent = `Published revision ${revision} · ${products.length} products`;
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
  async function load() {
    const supplied = $("token").value.trim();
    if (supplied) token = supplied;
    if (!token) return status("Enter an administrator token.", true);
    try {
      const data = await api("/api/admin/native-store/layout-v2/active");
      layout = structuredClone(data.layout); revision = data.revision;
      products = data.products;
      $("token").value = "";
      $("workspace").hidden = false;
      $("preview-panel").hidden = true;
      render(); status("Editor loaded. Changes are local until you publish.");
    } catch (cause) { status(cause.message, true); }
  }
  async function preview() {
    if (!layout) return;
    try {
      const data = await api("/api/admin/native-store/layout-v2/active/preview",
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
        `Preview fits the Store (${data.bytes} bytes). Publish to update it.` :
        `Draft saved for editing. ${data.nativeCompatibility?.reason || "This layout does not fit the current Store."}`,
        !data.nativeCompatibility?.supported);
    } catch (cause) { status(cause.message, true); }
  }
  async function publish() {
    if (!layout) return;
    try {
      const data = await api("/api/admin/native-store/layout-v2/active",
        "PUT", { activeRevision: revision, layout });
      revision = data.revision;
      render();
      status(`Published revision ${revision}. Reopen the Store to see it.`);
    } catch (cause) { status(cause.message, true); }
  }

  $("connect").addEventListener("click", load);
  $("token").addEventListener("keydown", event => {
    if (event.key === "Enter") { event.preventDefault(); load(); }
  });
  $("add-tab").addEventListener("click", addTab);
  $("preview").addEventListener("click", preview);
  $("publish").addEventListener("click", publish);
})();
