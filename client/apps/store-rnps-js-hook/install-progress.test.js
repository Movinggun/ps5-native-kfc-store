const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
function fixture() {
  const context = vm.createContext({});
  const source = fs.readFileSync(path.join(__dirname, 'install-press-observer.js'), 'utf8');
  vm.runInContext(source.replace('root[slot] = {arm: arm,', `root.__test = {
    key: installFeedbackKey, valid: validStatus, refresh: refreshAcceptedDetail, detailId: detailViewId,
    confirmationId: confirmationViewId, live: liveDetail,
    configure: function(product, ref) {allowed={};allowed[product]=true;retained={};systemNavigatorRef={current:ref};},
    pending: function(product) {pendingProduct=product;}
  }; root[slot] = {arm: arm,`), context);
  return {context, api:context.__test};
}
test('accepted installs remain on the game page without progress-driven redraws', () => {
  const {context,api}=fixture();
  const product='KF0000-KFCB00000_00-0000000000000001';
  const link='EMS_VIEW:'+api.detailId(product), calls=[];
  const top={routeName:'StandaloneView',key:'game',params:{link,exitOnBack:true}};
  api.configure(product,{_navState:{index:0,routes:[top]},dispatch(action){calls.push(action);return true;}});
  context.__kfcStoreBgsAdapterV1={refreshInstallViews:id=>id===product};
  const initial={productId:product,state:'accepted',progress:0,bytes:0,total:100};
  assert.equal(api.refresh(product,api.key(initial)),true);
  for (const state of ['transferring','finalizing','completed'])
    assert.equal(api.refresh(product,api.key({...initial,state,progress:95,bytes:95})),false);
  assert.equal(calls.length,1);
  assert.equal(calls[0].params.link,link);
  assert.equal(calls[0].params.exitOnBack,true);
  assert.notEqual(calls[0].params.link,'EMS_VIEW:'+api.confirmationId(product));
  assert.equal(api.refresh(product,api.key({...initial,state:'failed'})),true);
  top.params.link='EMS_VIEW:another-game';
  assert.equal(api.refresh(product,api.key(initial)),false);
});

test('native errors survive status validation and change failure feedback', () => {
  const {api}=fixture();
  const product='KF0000-KFCB00000_00-0000000000000001';
  api.configure(product,{});
  const status={v:1,state:'failed',productId:product,progress:0,bytes:0,total:0,
    queueOpen:true,queue:[],completedProductIds:[],reinstallableProductIds:[],
    nativeResult:-2135813884};
  assert.equal(api.valid(status),true);
  assert.notEqual(api.key(status),api.key({...status,nativeResult:-1}));
  for (const nativeResult of [NaN,Infinity,1.5,2147483648,-2147483649,'-1'])
    assert.equal(api.valid({...status,nativeResult}),false);
  assert.equal(api.valid({...status,state:'uncertain'}),false);
  assert.equal(api.valid({...status,unexpected:true}),false);
});
test('native pending and accepted states retain duplicate-submission protection', () => {
  const {context,api}=fixture();
  const product='KF0000-KFCB00000_00-0000000000000001';
  api.configure(product,{_navState:{index:0,routes:[{routeName:'StandaloneView',key:'game',params:{link:'EMS_VIEW:'+api.detailId(product)}}]}});
  context.__kfcStoreAccountStateV1={state:'signed_in'};
  context.__kfcStoreFetchAdapterV1={status:()=>({installed:true,detailViewsEnabled:true}),syntheticDetailViewId:api.detailId};
  context.KfcFullOverlay={status:()=>({active:true,detailViews:1}),hasCommittedUtilityViews:()=>true,
    detailViewId:api.detailId,confirmationViewId:api.confirmationId};
  context.__kfcStoreInstallStateV1={state:'ready',untilMs:Date.now()+60000};
  assert.equal(api.live(product),'install');
  for (const state of ['submitting','checking','accepted','transferring','finalizing','completed']) {
    context.__kfcStoreInstallStateV1={state,productId:product,queueOpen:true,queue:[]};
    assert.equal(api.live(product),'');
  }
  api.pending(product);
  context.__kfcStoreInstallStateV1={state:'ready',untilMs:Date.now()+60000};
  assert.equal(api.live(product),'');
});
