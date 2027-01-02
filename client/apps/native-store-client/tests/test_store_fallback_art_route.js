"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const vm = require("node:vm");

const source = fs.readFileSync(path.resolve(__dirname,
  "../../store-rnps-js-hook/image-adapter.js"), "utf8");
const origin = "http://192.168.0.2:4206";
const fallback = `${origin}/api/art/store-cover-v1.png`;

function setup(projectedUrl) {
  const product = { id: "synthetic-product", media: {
    images: [{ url: projectedUrl }] } };
  const context = {
    Reflect,
    setTimeout: () => 1,
    clearTimeout: () => {},
    __kfcStoreFetchAdapterV1: {
      status: () => ({ installed: true }),
      isSyntheticProductId: id => id === product.id,
      syntheticCategoryPage: () => ({ products: [product] })
    },
    __kfcStoreBgsAdapterV1: { armVisualOnly: () => true }
  };
  vm.runInNewContext(source, context, { filename: "image-adapter.js" });
  const image = context.__kfcStoreImageAdapterV1;
  const originalNetwork = url => `proxied:${url}`;
  const originalBox = () => "stock-box-art";
  const exports = { getNetworkImageURL: originalNetwork,
    getBoxArtUrl: originalBox };
  return { image, exports, product, capture() {
    const req = () => {};
    req.s = 606;
    req.m = Array.from({ length: 1774 }, () => () => {});
    req.c = { 606: { i: 606 }, 529: { i: 529, exports } };
    assert.equal(image.captureVisualLoader(req), true);
    assert.equal(image.status().state, 3);
  } };
}

test("exact projected fallback art bypasses the remote image proxy", () => {
  const run = setup(fallback);
  assert.equal(run.image.armVisualOnly({ categoryId: "test", origin }), true);
  run.capture();
  assert.equal(run.exports.getNetworkImageURL(fallback), fallback);
  assert.equal(run.exports.getBoxArtUrl({ product: run.product }), fallback);
  assert.equal(run.image.status().allowedUrls, 1);
  assert.equal(run.exports.getNetworkImageURL(`${fallback}?v=2`),
    `proxied:${fallback}?v=2`);
  assert.equal(run.exports.getNetworkImageURL(
    "http://192.168.0.3:4206/api/art/store-cover-v1.png"),
    "proxied:http://192.168.0.3:4206/api/art/store-cover-v1.png");
  run.image.uninstall();
});

test("an unprojected fallback URL cannot bypass the remote image proxy", () => {
  const cover = `${origin}/api/art/test-game.cover.png`;
  const run = setup(cover);
  assert.equal(run.image.armVisualOnly({ categoryId: "test", origin }), true);
  run.capture();
  assert.equal(run.exports.getNetworkImageURL(fallback), `proxied:${fallback}`);
  assert.equal(run.exports.getNetworkImageURL(cover), cover);
  run.image.uninstall();
});

test("a fallback URL on a different origin cannot arm the image shim", () => {
  const run = setup("http://192.168.0.3:4206/api/art/store-cover-v1.png");
  assert.equal(run.image.armVisualOnly({ categoryId: "test", origin }), false);
  assert.equal(run.image.status().state, 0);
});
