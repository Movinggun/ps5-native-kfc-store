/** Role-aware, 19-slot campaign renderer. Package or verified enriched images are inputs. */
import { createHash } from "node:crypto";
import sharp from "sharp";

const exactSizes = Object.freeze([
  [1920, 1080], [1920, 658], [1920, 418], [1576, 600], [1576, 360],
  [1576, 300], [877, 658], [772, 579], [772, 294], [520, 280],
  [520, 200], [504, 504], [424, 127], [418, 418], [370, 555],
  [370, 370], [370, 209], [236, 236], [236, 133]
]);
const maxVariantBytes = 2 * 1024 * 1024;
const sourceSha = /^[a-f0-9]{64}$/;
const transparentSlots = new Set(["1576x600", "1576x360", "877x658", "418x418"]);
const titleSlots = new Set(["772x294", "520x280", "520x200", "424x127"]);

async function renderCleanVariant(hero, cover, width, height) {
  if (!exactSizes.some(([w, h]) => w === width && h === height)) {
    throw new TypeError("unobserved Store art size");
  }
  let image;
  if (width === 1920 && (height === 418 || height === 658)) {
    // The outer Store billboards sit behind native tabs, copy and an inner
    // creative. Keep the background atmospheric and free of readable logos.
    image = await sharp(hero.bytes, { limitInputPixels: 16 * 1024 * 1024 })
      .resize(width, height, { fit: "cover", position: "attention" })
      .blur(38).modulate({ brightness: 0.42, saturation: 0.82 })
      .png({ compressionLevel: 9 }).toBuffer();
  } else if (width === height) {
    image = await sharp(cover.bytes, { limitInputPixels: 16 * 1024 * 1024 })
      .resize(width, height, { fit: "cover", position: "centre" })
      .png({ compressionLevel: 9 }).toBuffer();
  } else if (width < height) {
    // The package cover is square. Keep it square, over a subdued game-art
    // background, instead of distorting it into the Store's portrait box.
    const backdrop = await sharp(hero.bytes, { limitInputPixels: 16 * 1024 * 1024 })
      .resize(width, height, { fit: "cover", position: "attention" })
      .blur(18).modulate({ brightness: 0.55 }).png().toBuffer();
    const side = Math.min(width - 24, height - 32);
    const foreground = await sharp(cover.bytes, { limitInputPixels: 16 * 1024 * 1024 })
      .resize(side, side, { fit: "contain" }).png().toBuffer();
    image = await sharp(backdrop).composite([{ input: foreground,
      left: Math.floor((width - side) / 2), top: Math.floor((height - side) / 2) }])
      .png({ compressionLevel: 9 }).toBuffer();
  } else if (width / height > 2.2) {
    // The inner promo slots are much wider than source hero art. Use a dark
    // blurred fill plus a full, feathered hero on the right; this preserves
    // source subjects and game logos without stretching or clipping them.
    const backdrop = await sharp(hero.bytes,
      { limitInputPixels: 16 * 1024 * 1024 })
      .extract({ left: 0, top: 0,
        width: Math.max(8, Math.round(hero.width * 0.05)),
        height: hero.height })
      .resize(width, height, { fit: "fill" })
      .blur(35).modulate({ brightness: 0.48, saturation: 0.85 })
      .png().toBuffer();
    const heroWidth = Math.min(width, Math.round(height * hero.width / hero.height));
    const fade = Math.max(12, Math.round(heroWidth * 0.09));
    const mask = Buffer.from(`<svg width="${heroWidth}" height="${height}" ` +
      `xmlns="http://www.w3.org/2000/svg"><defs><linearGradient id="fade">` +
      `<stop offset="0" stop-color="white" stop-opacity="0"/>` +
      `<stop offset="${fade / heroWidth}" stop-color="white"/>` +
      `<stop offset="${1 - fade / heroWidth}" stop-color="white"/>` +
      `<stop offset="1" stop-color="white" stop-opacity="0"/>` +
      `</linearGradient></defs><rect width="100%" height="100%" ` +
      `fill="url(#fade)"/></svg>`);
    const foreground = await sharp(hero.bytes,
      { limitInputPixels: 16 * 1024 * 1024 })
      .resize(heroWidth, height, { fit: "fill" }).ensureAlpha()
      .composite([{ input: mask, blend: "dest-in" }]).png().toBuffer();
    image = await sharp(backdrop).composite([{ input: foreground,
      left: width - heroWidth, top: 0 }]).png({ compressionLevel: 9 }).toBuffer();
  } else {
    image = await sharp(hero.bytes, { limitInputPixels: 16 * 1024 * 1024 })
      .resize(width, height, { fit: "cover", position: "attention" })
      .png({ compressionLevel: 9 }).toBuffer();
  }
  if (image.length > maxVariantBytes) {
    // Paletted PNG is supported by the existing PNG delivery path and avoids
    // forwarding multi-megabyte 3840x2160 package backgrounds to Store UI.
    image = await sharp(image).png({ palette: true, quality: 92,
      compressionLevel: 9 }).toBuffer();
  }
  const result = await sharp(image).metadata();
  if (image.length < 100 || image.length > maxVariantBytes ||
      result.format !== "png" || result.width !== width || result.height !== height) {
    throw new Error(`clean art failed bounds for ${width}x${height}`);
  }
  return image;
}

function sha256(bytes) {
  return createHash("sha256").update(bytes).digest("hex");
}

function safeName(value) {
  return String(value).normalize("NFKD").replace(/[^A-Za-z0-9]+/g, "-")
    .replace(/^-+|-+$/g, "").toLowerCase().slice(0, 42) || "game";
}

function xml(value) {
  return String(value).replace(/[&<>"']/g, char => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&apos;"
  })[char]);
}

async function verifiedImage(source) {
  if (!source || !Buffer.isBuffer(source.bytes) ||
      source.bytes.length < 100 || source.bytes.length > 16 * 1024 * 1024 ||
      !Number.isInteger(source.width) || !Number.isInteger(source.height) ||
      source.width < 256 || source.height < 256 ||
      source.width > 8192 || source.height > 8192 ||
      !sourceSha.test(source.sha256) || sha256(source.bytes) !== source.sha256) {
    throw new TypeError("campaign source bytes are not verified");
  }
  const metadata = await sharp(source.bytes,
    { limitInputPixels: 16 * 1024 * 1024 }).metadata();
  if (!["png", "jpeg", "webp"].includes(metadata.format) ||
      metadata.width !== source.width || metadata.height !== source.height) {
    throw new TypeError("campaign source geometry changed");
  }
  return source;
}

async function boundedPng(bytes, width, height) {
  let result = bytes;
  if (result.length > maxVariantBytes) {
    result = await sharp(result).png({ palette: true, quality: 90,
      compressionLevel: 9 }).toBuffer();
  }
  const metadata = await sharp(result).metadata();
  if (result.length < 100 || result.length > maxVariantBytes ||
      metadata.format !== "png" || metadata.width !== width ||
      metadata.height !== height) {
    throw new TypeError(`composed ${width}x${height} art exceeds Store bounds`);
  }
  return result;
}

async function transparentVariant(width, height) {
  const bytes = await sharp({ create: { width, height, channels: 4,
    background: { r: 0, g: 0, b: 0, alpha: 0 } } })
    .png({ compressionLevel: 9 }).toBuffer();
  return boundedPng(bytes, width, height);
}

function lineWidth(value) {
  let sum = 0;
  for (const char of value) {
    sum += /[WM@#%]/.test(char) ? 1.25 :
      /[il1|!.,:;'`]/.test(char) ? 0.43 :
      /[A-Z0-9]/.test(char) ? 0.84 : 0.72;
  }
  return sum;
}

function titleLines(title, width, height) {
  const maxWidth = width * 0.94;
  let font = Math.min(Math.round(width * 0.115),
    Math.round(height * (height < 150 ? 0.38 : 0.25)), 64);
  let lines;
  do {
    lines = [];
    for (const word of title.trim().split(/\s+/)) {
      const last = lines.length - 1;
      const candidate = last < 0 ? word : `${lines[last]} ${word}`;
      if (last >= 0 && lineWidth(candidate) * font > maxWidth)
        lines.push(word);
      else if (last < 0) lines.push(word);
      else lines[last] = candidate;
    }
    if (lines.length <= 2 && lines.every(line =>
      lineWidth(line) * font <= maxWidth)) break;
    font -= 2;
  } while (font >= 17);
  if (lines.length > 2 || lines.some(line =>
    lineWidth(line) * font > maxWidth)) {
    // Long catalog titles can change at any time. Bound them to two readable
    // lines instead of aborting the entire campaign refresh.
    font = Math.max(17, font);
    function fit(value, ellipsis) {
      let result = value;
      const suffix = ellipsis ? "…" : "";
      while (result.length > 1 &&
             lineWidth(result + suffix) * font > maxWidth)
        result = result.slice(0, -1).trimEnd();
      return result + suffix;
    }
    const first = fit(lines[0], lineWidth(lines[0]) * font > maxWidth);
    const rest = lines.slice(1).join(" ");
    lines = rest ? [first, fit(rest,
      lineWidth(rest) * font > maxWidth)] : [first];
  }
  return { lines, font };
}

async function titleVariant(title, width, height) {
  const { lines, font } = titleLines(title, width, height);
  const gap = Math.round(font * 1.16);
  const block = (lines.length - 1) * gap + font;
  const start = Math.round((height - block) / 2 + font * 0.82);
  const nodes = lines.map((line, index) =>
    `<text x="0" y="${start + index * gap}" fill="#fff" ` +
    `font-family="Arial,sans-serif" font-size="${font}" ` +
    `font-weight="700" stroke="#070b16" stroke-opacity=".42" ` +
    `stroke-width="2" paint-order="stroke">${xml(line)}</text>`).join("");
  const svg = Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" ` +
    `width="${width}" height="${height}" viewBox="0 0 ${width} ${height}">` +
    nodes + `</svg>`);
  return boundedPng(await sharp(svg).png({ compressionLevel: 9 }).toBuffer(),
    width, height);
}

async function wideBackground(hero, width, height) {
  // One sharp scene carries the banner. Native copy stays legible over the
  // dark left gradient, while the right keeps its original proportions.
  const image = await sharp(hero.bytes,
    { limitInputPixels: 16 * 1024 * 1024 })
    .resize(width, height, { fit: "cover", position: "attention" })
    .png().toBuffer();
  const fade = Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" ` +
    `width="${width}" height="${height}"><defs>` +
    `<linearGradient id="shade"><stop stop-color="#030713" ` +
    `stop-opacity=".88"/><stop offset=".35" stop-color="#030713" ` +
    `stop-opacity=".72"/><stop offset=".67" stop-color="#030713" ` +
    `stop-opacity=".12"/><stop offset="1" stop-color="#030713" ` +
    `stop-opacity=".04"/></linearGradient></defs>` +
    `<rect width="100%" height="100%" fill="url(#shade)"/></svg>`);
  const bytes = await sharp(image).composite([{ input: fade }])
    .png({ compressionLevel: 9 }).toBuffer();
  return boundedPng(bytes, width, height);
}

function bannerTitleLines(title) {
  const normalized = title.trim().replace(/\s+/g, " ");
  const words = normalized.split(" ");
  const width = 212;
  function fit(value, font, ellipsis = false) {
    const suffix = ellipsis ? "…" : "";
    let result = value;
    while (result.length > 1 && lineWidth(result + suffix) * font > width)
      result = result.slice(0, -1).trimEnd();
    return result + suffix;
  }
  for (let font = 18; font >= 14; --font)
    if (lineWidth(normalized) * font <= width)
      return { lines: [normalized], font };
  for (let font = 17; font >= 12; --font) {
    if (words.some(word => lineWidth(word) * font > width)) continue;
    const lines = [];
    for (const word of words) {
      const last = lines.length - 1;
      const joined = last < 0 ? word : `${lines[last]} ${word}`;
      if (last >= 0 && lineWidth(joined) * font > width)
        lines.push(word);
      else if (last < 0) lines.push(word);
      else lines[last] = joined;
    }
    if (lines.length <= 2) return { lines, font };
  }
  const font = 12;
  const lines = [];
  for (const word of words) {
    const fitted = fit(word, font);
    const last = lines.length - 1;
    const joined = last < 0 ? fitted : `${lines[last]} ${fitted}`;
    if (last >= 0 && lineWidth(joined) * font > width)
      lines.push(fitted);
    else if (last < 0) lines.push(fitted);
    else lines[last] = joined;
  }
  if (lines.length > 2)
    lines.splice(1, lines.length - 1, fit(lines.slice(1).join(" "), font, true));
  return { lines, font };
}

async function thumbnailVariant(cover, title) {
  // The highlights carousel has no separate label. Crop the verified cover
  // across the full tile, retaining its wordmark and a readable lower title.
  const width = 236, height = 133;
  const scene = await sharp(cover.bytes,
    { limitInputPixels: 16 * 1024 * 1024 })
    .resize(width, height, { fit: "cover", position: "attention" })
    .png().toBuffer();
  const { lines, font } = bannerTitleLines(title);
  const gap = Math.round(font * 1.13);
  const firstBaseline = 122 - (lines.length - 1) * gap;
  const words = lines.map((line, index) =>
    `<text x="10" y="${firstBaseline + index * gap}" fill="#fff" ` +
    `font-family="Arial,sans-serif" font-size="${font}" ` +
    `font-weight="700" stroke="#02040a" stroke-opacity=".75" ` +
    `stroke-width="2" paint-order="stroke">${xml(line)}</text>`).join("");
  const overlay = Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" ` +
    `width="${width}" height="${height}"><defs>` +
    `<linearGradient id="shade" x1="0" y1="0" x2="0" y2="1">` +
    `<stop offset="0" stop-color="#01030a" stop-opacity="0"/>` +
    `<stop offset=".55" stop-color="#01030a" stop-opacity=".08"/>` +
    `<stop offset="1" stop-color="#01030a" stop-opacity=".76"/>` +
    `</linearGradient></defs><rect width="236" height="133" ` +
    `fill="url(#shade)"/>${words}</svg>`);
  return boundedPng(await sharp(scene).composite([{ input: overlay }])
    .png({ compressionLevel: 9 }).toBuffer(), width, height);
}

async function fullBleedPortrait(cover, hero, title, mode) {
  // Native collection cards have no separate title node. Fill the whole box
  // with the matching cover instead of a square poster on a blurred frame.
  if (mode === "hero-title") {
    // Some square covers put their wordmark across the full width. Cropping
    // those into a portrait clips the logo; use the game's hero plus a clean
    // title at the bottom of the same full-bleed card.
    const scene = await sharp(hero.bytes,
      { limitInputPixels: 16 * 1024 * 1024 })
      .resize(370, 555, { fit: "cover", position: "attention" })
      .png().toBuffer();
    const shade = Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" ` +
      `width="370" height="190"><defs><linearGradient id="fade" ` +
      `x1="0" y1="0" x2="0" y2="1"><stop stop-color="#050914" ` +
      `stop-opacity="0"/><stop offset="1" stop-color="#050914" ` +
      `stop-opacity=".88"/></linearGradient></defs><rect width="370" ` +
      `height="190" fill="url(#fade)"/></svg>`);
    const wordmark = await titleVariant(title, 330, 110);
    return boundedPng(await sharp(scene).composite([
      { input: shade, left: 0, top: 365 },
      { input: wordmark, left: 20, top: 435 }
    ]).png({ compressionLevel: 9 }).toBuffer(), 370, 555);
  }
  if (mode !== "cover-crop")
    throw new TypeError("unknown portrait composition mode");
  return boundedPng(await sharp(cover.bytes,
    { limitInputPixels: 16 * 1024 * 1024 })
    .resize(370, 555, { fit: "cover", position: "centre" })
    .png({ compressionLevel: 9 }).toBuffer(), 370, 555);
}

/** Return exactly the 19 schema-v2 buffers for any verified hero/cover pair.
 * Optional baseline slots retain already reviewed cover and wide artwork;
 * composition-only layers are always remade from their roles.
 */
async function renderComposedVariants({ title, hero, cover, baseline = {},
  portraitMode = "cover-crop" }) {
  if (typeof title !== "string" || !title.trim() || title.length > 200)
    throw new TypeError("campaign title is required");
  await verifiedImage(hero);
  await verifiedImage(cover);
  const result = {};
  for (const [width, height] of exactSizes) {
    const size = `${width}x${height}`;
    let bytes;
    if (transparentSlots.has(size))
      bytes = await transparentVariant(width, height);
    else if (titleSlots.has(size))
      bytes = await titleVariant(title, width, height);
    else if (size === "370x555")
      bytes = await fullBleedPortrait(cover, hero, title, portraitMode);
    else if (size === "1920x1080")
      bytes = await wideBackground(hero, width, height);
    else if (size === "236x133")
      bytes = await thumbnailVariant(cover, title);
    else if (Buffer.isBuffer(baseline[size]))
      bytes = await boundedPng(baseline[size], width, height);
    else if (size === "1920x658" || size === "1920x418")
      bytes = await wideBackground(hero, width, height);
    else bytes = await renderCleanVariant(hero, cover, width, height);
    result[size] = bytes;
  }
  return result;
}

export { renderComposedVariants, exactSizes, safeName, titleLines, transparentSlots, titleSlots };
