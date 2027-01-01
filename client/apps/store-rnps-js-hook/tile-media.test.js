const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

function fixture() {
  const origin = 'http://127.0.0.1:4178';
  const products = Array.from({length: 65}, (_, i) => ({
    id: 'KF0000-KFCB00000_00-' + i.toString(16).padStart(16, '0').toUpperCase(),
    media: {images: [{type: 'MASTER', url: origin + '/api/art/game' + i + '.cover.png'},
      {type: 'GAMEHUB_COVER_ART', url: origin + '/api/art/cover' + i + '.cover.png'}]}
  }));
  const byId = new Map(products.map(p => [p.id, p]));
  let fallback = true;
  const context = vm.createContext({setTimeout() { return 1; }, clearTimeout() {},
    __kfcStoreFetchAdapterV1: {status: () => ({installed: true}),
      isSyntheticProductId: id => byId.has(id),
      syntheticProductDetail: id => byId.get(id),
      syntheticCategoryPage: () => ({products})},
    KfcFullOverlay: {status: () => ({active: true, localFallback: fallback})},
    __kfcStoreBgsAdapterV1: {armVisualOnly() {}}});
  // Deliberately do not install a diagnostics object: release builds need art.
  vm.runInContext(fs.readFileSync(path.join(__dirname, 'image-adapter.js'), 'utf8'), context);
  const adapter = context.__kfcStoreImageAdapterV1;
  assert.equal(adapter.armVisualOnly({origin, categoryId: 'local'}), true);
  const react = {createElement(type, props, child) { return {type, props, child, receiver: this}; },
    cloneElement() {}, isValidElement() {}};
  const originalCreate = react.createElement;
  const exports = {getNetworkImageURL: () => 'native', getBoxArtUrl: () => 'native'};
  function req() {}
  req.s = 606; req.m = new Array(1774);
  for (const id of [606, 529, 1105, 1107]) req.m[id] = function() {};
  req.c = {606: {i: 606}, 529: {i: 529, exports}, 42: {i: 42, exports: react}};
  assert.equal(adapter.captureVisualLoader(req), true);
  const type = {type: {render: function m() {}}};
  return {adapter, react, originalCreate, products, type, byId,
    fallback(value) { fallback = value; }};
}

test('release builds hydrate recycled tiles past 30 items and on return without diagnostic hooks', () => {
  const {adapter, react, originalCreate, products, type} = fixture();
  const pressed = () => 7, symbol = Symbol('retained');
  let previousMedia;
  for (const product of products.concat(products.slice(0, 30))) {
    const props = Object.freeze({name: product.id, media: null,
      isLoadingTileData: true, showLoading: true, onPress: pressed, [symbol]: 9});
    const element = react.createElement(type, props, 'child');
    assert.notEqual(element.props, props);
    assert.equal(element.props.media.uri, product.media.images[1].url);
    assert.equal(element.props.media.pixelDensity, 2);
    assert.notEqual(element.props.media, previousMedia);
    if (previousMedia) assert.notEqual(element.props.media.onLoad, previousMedia.onLoad);
    previousMedia = element.props.media;
    element.props.media.onLoad();
    assert.equal(element.props.isLoadingTileData, false);
    assert.equal(element.props.showLoading, false);
    assert.equal(element.props.onPress, pressed);
    assert.equal(element.props[symbol], 9);
    assert.equal(element.receiver, react);
    assert.equal(element.child, 'child');
    assert.equal(props.media, null);
  }
  assert.equal(adapter.status().mediaLoaded, 95);
  adapter.uninstall();
  assert.equal(react.createElement, originalCreate);
});

test('tile recovery preserves native media and rejects unknown products, URLs and contexts', () => {
  const f = fixture(), {react, products, type} = f;
  const media = {uri: products[0].media.images[0].url, onLoad() {}, timeout: {value: 5}};
  const props = {name: products[0].id, isLoadingTileData: true, showLoading: true, media};
  assert.equal(react.createElement(type, props).props.media, media);
  for (const changed of [{name: 'Unknown'}, {name: 0}, {isLoadingTileData: false}]) {
    const candidate = {...props, ...changed};
    assert.equal(react.createElement(type, candidate).props, candidate);
  }
  assert.equal(react.createElement('Image', props).props, props);
  f.fallback(false);
  assert.equal(react.createElement(type, props).props, props);
  f.fallback(true);
  let reads = 0;
  const accessor = {...props};
  Object.defineProperty(accessor, 'media', {get() { reads++; return media; }});
  assert.equal(react.createElement(type, accessor).props, accessor);
  assert.equal(reads, 0);
  // Even a catalog-shaped product cannot introduce an unlisted or foreign URL.
  f.byId.set(products[0].id, {...products[0], media: {images: [
    {url: 'http://example.invalid/api/art/cover.png'}]}});
  assert.equal(react.createElement(type, {...props, media: null}).props.showLoading, true);
  f.byId.set(products[0].id, products[1]);
  assert.equal(react.createElement(type, props).props, props);
  const foreignWrapper = () => {};
  react.createElement = foreignWrapper;
  f.adapter.uninstall();
  assert.equal(react.createElement, foreignWrapper);
});
