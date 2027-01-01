"use strict";

// The editor projects a bundled stock Store slot shape. A different console
// Store template can have different card counts or traversal order. This file
// contains no captured Store response: native-store-stock-shape.json has only
// component geometry, focus flags, and carousel group membership.
const stockShape = require("./native-store-stock-shape.json");
const overlay = require("./native-store-overlay-planner");
const { previewLayout } = require("./native-store-layout");

function previewNativeLayout(layout, storeSafe, products, origin) {
  // The slot planner needs a media identity for every card, even while a
  // newly scanned title has no artwork. Keep this local to the editor and
  // return an empty URL so the browser renders its ordinary empty-art state.
  const placeholders = new Set();
  const categoryPages = storeSafe.categoryPages.map(page => ({ ...page,
    products: page.products.map(product => {
      if (product.media?.images?.length) return product;
      const url = origin + "/admin/missing-art/" + product.id;
      placeholders.add(url);
      return { ...product, media: { ...product.media,
        images: [{ url, type: "GAMEHUB_COVER_ART", metadata: {} }] } };
    })
  }));
  const safe = { ...storeSafe, nativeStoreLayout: layout, categoryPages,
    categoryResponse: categoryPages[0] };
  const plan = overlay.buildDraftPlan(stockShape, safe);
  const effective = plan.nativeStoreLayout || layout;
  const preview = previewLayout(effective, products);
  const productsById = new Map(products.map(product => [product.id, product]));
  const productsByName = new Map();
  for (const product of products) {
    if (!productsByName.has(product.name)) productsByName.set(product.name, product);
    else productsByName.set(product.name, null);
  }
  const productsByView = new Map(products.map(product =>
    [overlay.detailViewId(product.id), product]));
  const productsByMediaUrl = new Map();
  for (const page of categoryPages) {
    for (const source of page.products || []) {
      const product = productsById.get(source.id);
      if (!product) continue;
      const urls = (source.media?.images || []).map(image => image.url).concat(
        Object.values(source.campaignArtwork?.bySize || {}));
      for (const url of urls) {
        if (!url) continue;
        if (!productsByMediaUrl.has(url)) productsByMediaUrl.set(url, product);
        else if (productsByMediaUrl.get(url)?.id !== product.id)
          productsByMediaUrl.set(url, null);
      }
    }
  }
  const categories = new Map(plan.categoryResponses.map(category =>
    [category.categoryId, category]));
  const views = new Map(stockShape.views.map(view => [view.id, view]));
  const shapes = new Map();
  for (const tab of stockShape.navTree.items) {
    for (const section of tab.items) {
      const viewId = section.links[0].link.slice("EMS_VIEW:".length);
      shapes.set(`${tab.slug}/${section.slug}`, views.get(viewId));
    }
  }
  const localUrl = url => placeholders.has(url) ? "" : typeof url === "string" &&
    url.startsWith(`${origin}/`) ? url.slice(origin.length) : url;
  const productForSlot = slot => {
    const id = /^EMS_VIEW:([0-9a-f-]{36})$/i.exec(slot?.link || "")?.[1];
    return productsByView.get(id) || productsByMediaUrl.get(slot?.url) ||
      productsByName.get(slot?.altText) || null;
  };

  return preview.map(tab => ({ ...tab, sections: tab.sections.map(section => {
    const shape = shapes.get(section.key);
    const resolved = plan.sections[section.key];
    if (!shape || !resolved) throw new TypeError(`Missing native Store section ${section.key}`);
    const zoneToGroup = new Map();
    const groups = shape.extendedAttributes?.groups || {};
    for (const [group, zones] of Object.entries(groups)) {
      for (const zone of zones) zoneToGroup.set(zone, group);
    }
    const groupFor = node =>
      /^GROUP:(group[0-9]+)$/.exec(node.attributes?.previewLink || "")?.[1] ||
      zoneToGroup.get(node.zoneId) || null;
    const mediaSlots = [];
    const textSlots = [];
    const categorySlots = [];
    let mediaIndex = 0;
    let textIndex = 0;
    let categoryIndex = 0;
    function visit(node) {
      if (Array.isArray(node.children) && !node.componentType) {
        node.children.forEach(visit);
        return;
      }
      const geometry = { width: Number(node.width) || 0,
        height: Number(node.height) || 0,
        offsetX: Number(node.offsetX) || 0,
        offsetY: Number(node.offsetY) || 0,
        focusable: !!node.attributes?.isFocusable,
        group: groupFor(node) };
      if (node.componentType === "STRAND" || node.componentType === "GRID") {
        const slot = resolved.categories[categoryIndex++];
        categorySlots.push({ ...geometry, categoryId: slot?.categoryId || "",
          type: node.componentType.toLowerCase() });
      } else if (node.componentType === "IMAGE" || node.componentType === "VIDEO") {
        const slot = resolved.media[mediaIndex++];
        const product = productForSlot(slot);
        mediaSlots.push({ ...geometry, url: localUrl(slot?.url || ""),
          productId: product?.id || null,
          type: node.componentType.toLowerCase() });
      } else if (node.componentType === "SIMPLE-TEXT") {
        const slot = resolved.texts[textIndex++];
        const product = productsByView.get(
          /^EMS_VIEW:([0-9a-f-]{36})$/i.exec(slot?.link || "")?.[1]);
        textSlots.push({ ...geometry, text: slot?.text || "",
          productId: product?.id || null });
      }
    }
    const cardRows = [];
    for (const child of shape.children) {
      const firstMedia = mediaSlots.length;
      const firstText = textSlots.length;
      visit(child);
      // A stock view can contain several alternate horizontal rows at the
      // same coordinates. Keep their child boundaries for the browser preview;
      // flattening all of them paints unrelated cards over one another.
      const rowMedia = mediaSlots.slice(firstMedia).filter(slot =>
        slot.focusable && slot.url);
      const rowText = textSlots.slice(firstText);
      if (rowMedia.length < 2) continue;
      const cards = rowMedia.map(slot => {
        const label = rowText.find(text =>
          text.offsetX >= slot.offsetX &&
          text.offsetX + text.width <= slot.offsetX + slot.width &&
          text.offsetY >= slot.offsetY &&
          text.offsetY + text.height <= slot.offsetY + slot.height);
        return { productId: slot.productId,
          label: label?.text || productsById.get(slot.productId)?.name || "",
          url: slot.url, offsetX: slot.offsetX, width: slot.width };
      });
      if (cards.every(card => card.label))
        cardRows.push(cards.sort((left, right) => left.offsetX - right.offsetX));
    }
    if (mediaIndex !== resolved.media.length ||
        textIndex !== resolved.texts.length ||
        categoryIndex !== resolved.categories.length)
      throw new TypeError(`Native Store preview slot mismatch in ${section.key}`);

    const slides = Object.keys(groups).sort().map(group => {
      const media = mediaSlots.filter(slot => slot.group === group);
      const label = textSlots.find(slot => slot.group === group);
      const productId = media.find(slot => slot.focusable && slot.productId)?.productId ||
        media.find(slot => slot.productId)?.productId || null;
      const product = productsById.get(productId) || null;
      const backgroundUrl = media.find(slot => !slot.focusable &&
        slot.width >= 1500 && slot.height >= 800)?.url || "";
      const featureUrl = media.find(slot => !slot.focusable &&
        slot.width > 500 && slot.width < 1500)?.url || "";
      const thumbnailUrl = media.find(slot => slot.focusable)?.url || "";
      return { id: group, product, backgroundUrl, featureUrl, thumbnailUrl,
        headline: product?.name || "", summary: label?.text || "" };
    });
    const categoryItems = resolved.categories.flatMap(slot =>
      (categories.get(slot.categoryId)?.pages || []).flatMap(page =>
        page.products.map(product => productsById.get(product.id)).filter(Boolean)));
    const mediaItems = mediaSlots.filter(slot => slot.focusable && slot.productId)
      .map(slot => productsById.get(slot.productId)).filter(Boolean);
    const linkedProduct = textSlots.map(slot => productsById.get(slot.productId))
      .find(Boolean);
    const featured = slides[0]?.product || linkedProduct ||
      productsById.get(mediaSlots.find(slot => slot.productId)?.productId) ||
      categoryItems[0] || null;
    const unique = list => [...new Map(list.map(product => [product.id, product])).values()];
    const items = slides.length ? slides.map(slide => slide.product).filter(Boolean) :
      categoryItems.length ? categoryItems :
      mediaItems.length ? unique(mediaItems) : featured ? [featured] : [];
    const type = slides.length ? "carousel" :
      categorySlots.some(slot => slot.type === "grid") ? "grid" :
      categorySlots.length ? "shelf" : "banner";
    return { ...section, type, featured, items, slides, cardRows,
      initialSlideIndex: 0,
      mediaUrls: mediaSlots.map(slot => slot.url),
      mediaSlots, textSlots, categorySlots,
      canvasWidth: shape.attributes?.width || 1920,
      canvasHeight: shape.attributes?.height || 1080 };
  }) }));
}

module.exports = { previewNativeLayout };
