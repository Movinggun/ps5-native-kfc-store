"use strict";

// A scanned base PKG can carry the full PlayStation content ID. Probe that
// product page directly and accept artwork only when Sony identifies the same
// SKU, title, edition, and platform. No search or approximate title matching.
const CONTENT_ID = /^(?:EP|UP|JP)\d{4}-(PPSA\d{5}|CUSA\d{5})_\d{2}-[A-Z0-9]{16}$/;
const MAX_HTML_BYTES = 2 * 1024 * 1024;
const MAX_PAGES = 3;

function normalizeTitle(value) {
  return String(value || "").replace(/[®™©]/g, "").normalize("NFKC")
    .replace(/\s+PS(?:4\s*(?:&|and)\s*PS5|5\s*(?:&|and)\s*PS4)$/i, "")
    .replace(/[^\p{L}\p{N}]+/gu, " ").trim().replace(/\s+/g, " ").toLowerCase();
}

function edition(title) {
  return /\b(?:complete|gold|deluxe|ultimate|enhanced|remastered|definitive|game of the year|goty) edition\b/
    .exec(normalizeTitle(title))?.[0] || "base";
}

function productUrl(contentId) {
  const match = CONTENT_ID.exec(contentId);
  if (!match) return "";
  const locale = contentId.startsWith("UP") ? "en-us" :
    contentId.startsWith("JP") ? "ja-jp" : "en-gb";
  return `https://store.playstation.com/${locale}/product/${contentId}`;
}

function scriptJson(html, id) {
  const escaped = id.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
  const match = new RegExp(`<script\\b[^>]*\\bid=["']${escaped}["'][^>]*>([\\s\\S]*?)<\\/script>`, "i")
    .exec(html);
  if (!match) return null;
  try { return JSON.parse(match[1]); } catch { return null; }
}

function batarangProduct(page, section, contentId) {
  const envelope = page?.props?.pageProps?.batarangs?.[section]?.text;
  if (typeof envelope !== "string") return null;
  const data = scriptJson(envelope, /<script\b[^>]*\bid=["']([^"']+)["']/.exec(envelope)?.[1] || "");
  return data?.cache?.[`Product:${contentId}`] || null;
}

function verifiedImage(url) {
  try {
    const parsed = new URL(url);
    return parsed.protocol === "https:" && parsed.hostname === "image.api.playstation.com" &&
      !parsed.username && !parsed.password && !parsed.hash ? parsed.href : "";
  } catch { return ""; }
}

async function boundedHtml(url, fetcher, timeoutMs) {
  const response = await fetcher(url, {
    redirect: "manual", signal: AbortSignal.timeout(timeoutMs),
    headers: { Accept: "text/html" }
  });
  if (response.status === 429 || response.status >= 500)
    throw new Error(`PlayStation product page temporarily unavailable (${response.status})`);
  if (!response.ok || response.status >= 300 ||
      !(response.headers.get("content-type") || "").toLowerCase().includes("text/html")) return "";
  if (Number(response.headers.get("content-length") || 0) > MAX_HTML_BYTES) return "";
  let total = 0;
  const chunks = [];
  for await (const chunk of response.body) {
    total += chunk.length;
    if (total > MAX_HTML_BYTES) {
      await response.body.cancel().catch(() => {});
      return "";
    }
    chunks.push(chunk);
  }
  return Buffer.concat(chunks).toString("utf8");
}

function candidatesFromHtml(game, contentId, sourcePage, html) {
  const structured = scriptJson(html, "mfe-jsonld-tags");
  if (!structured || structured.sku !== contentId ||
      normalizeTitle(structured.name) !== normalizeTitle(game.title) ||
      edition(structured.name) !== edition(game.title)) return [];
  const page = scriptJson(html, "__NEXT_DATA__");
  if (page?.props?.pageProps?.productId !== contentId) return [];
  const title = batarangProduct(page, "game-title", contentId);
  if (!title || title.id !== contentId ||
      normalizeTitle(title.name) !== normalizeTitle(game.title) ||
      ![].concat(title.platforms || []).includes(game.platform)) return [];
  // A branded edition page may retain the base game name. Require its edition
  // label to agree with the package title before accepting any image.
  const storeEdition = normalizeTitle(title.edition?.name || "");
  if (edition(game.title) === "base") {
    if (storeEdition && !["standard edition", "base game", "スタンダードエディション"].includes(storeEdition))
      return [];
  } else if (storeEdition && storeEdition !== edition(game.title)) return [];

  const media = batarangProduct(page, "media-carousel", contentId)?.media || [];
  const byRole = role => [...new Set(media.filter(item => item.type === "IMAGE" && item.role === role)
    .map(item => verifiedImage(item.url)).filter(Boolean))];
  const result = [];
  const cover = byRole("MASTER");
  // JSON-LD is scoped to the exact SKU and is a safe cover fallback; the
  // variant pipeline validates actual dimensions before it can be displayed.
  if (!cover.length && verifiedImage(structured.image)) cover.push(verifiedImage(structured.image));
  if (cover.length === 1) result.push({ url: cover[0], sourcePage, provider: "playstation-store",
    titleId: game.titleId || game.id, contentId, title: game.title, platform: game.platform,
    kind: "square", confidence: "exact", matchBasis: "content-id" });
  // Sony currently supplies GAMEHUB_COVER_ART as 16:9 key art; MASTER is its
  // square storefront tile. The variant pipeline verifies dimensions again.
  const wide = byRole("GAMEHUB_COVER_ART");
  if (!wide.length) wide.push(...byRole("SIXTEEN_BY_NINE_BANNER"));
  if (wide.length === 1) result.push({ url: wide[0], sourcePage, provider: "playstation-store",
    titleId: game.titleId || game.id, contentId, title: game.title, platform: game.platform,
    kind: "wide", confidence: "exact", matchBasis: "content-id" });
  return result;
}

async function resolveOfficialArt(game, { fetcher = fetch, timeoutMs = 7000 } = {}) {
  const titleId = game?.titleId || game?.id;
  if (!/^(?:PPSA|CUSA)\d{5}$/.test(titleId) ||
      !["PS4", "PS5"].includes(game?.platform) || !game?.title) return [];
  const contentIds = [...new Set((game.base || []).filter(pkg => pkg.platform === game.platform)
    .map(pkg => String(pkg.contentId || "").toUpperCase())
    .filter(value => CONTENT_ID.exec(value)?.[1] === titleId))].slice(0, MAX_PAGES);
  let temporaryFailures = 0;
  let definitiveResponses = 0;
  for (const contentId of contentIds) {
    const sourcePage = productUrl(contentId);
    if (!sourcePage) continue;
    try {
      const html = await boundedHtml(sourcePage, fetcher, timeoutMs);
      definitiveResponses++;
      if (!html) continue;
      const candidates = candidatesFromHtml(game, contentId, sourcePage, html);
      if (candidates.length) return candidates;
    } catch { temporaryFailures++; }
  }
  if (temporaryFailures && !definitiveResponses)
    throw new Error("All PlayStation product page probes failed temporarily");
  return [];
}

module.exports = { resolveOfficialArt, candidatesFromHtml, productUrl, normalizeTitle };
