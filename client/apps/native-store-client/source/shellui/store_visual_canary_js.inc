R"HBTCANARY((function () {
  var G = globalThis;
  var adapter = G.__kfcStoreFetchAdapterV1;
  if (!adapter || typeof adapter.status !== 'function' ||
      !adapter.status().ownsFetch)
    throw new Error('kfc-canary-wrapper-missing');

  function emit(prefix, values) {
    try {
      if (!G.console || typeof G.console.log !== 'function') return;
      G.console.log(prefix + values.join('|'));
    } catch (_) {}
  }
  function emitStatus() {
    var s = adapter.status();
    var values = [s.ownsFetch ? 1 : 0, s.fetchCalls, s.emsRequests,
      s.syntheticEmsReplies, s.overlayAttempts, s.overlayHooks,
      s.fallbacks, s.syntheticReplies];
    for (var i = 0; i < values.length; ++i)
      if (typeof values[i] !== 'number' || values[i] < 0 ||
          values[i] > 999999 || values[i] !== Math.floor(values[i])) return;
    emit('kfcv1|', values);
  }
  function emitCanary(status, headers, clone, body) {
    emit('kfcc1|', [status ? 1 : 0, headers ? 1 : 0,
      clone ? 1 : 0, body ? 1 : 0]);
  }

  var before = adapter.status();
  var pending = G.fetch('https://ps5.e1-np.playstation.net/api/ems/v2/experiences');
  var after = adapter.status();
  if (after.fetchCalls !== before.fetchCalls + 1 ||
      after.emsRequests !== before.emsRequests + 1 ||
      after.syntheticEmsReplies !== before.syntheticEmsReplies + 1)
    throw new Error('kfc-canary-not-synthetic');
  emitStatus();
  if (!pending || typeof pending.then !== 'function')
    throw new Error('kfc-canary-not-promise');
  pending.then(function (response) {
    var status = !!response && response.ok === true && response.status === 200;
    var headers = !!response && !!response.headers &&
      typeof response.headers.get === 'function' &&
      String(response.headers.get('content-type')).indexOf('json') >= 0;
    var clone = !!response && typeof response.clone === 'function';
    if (!response || typeof response.json !== 'function') {
      emitCanary(status, headers, clone, false);
      return;
    }
    try {
      var parsed = response.json();
      if (!parsed || typeof parsed.then !== 'function') {
        emitCanary(status, headers, clone, false);
        return;
      }
      parsed.then(function (body) {
        var shape = !!body && !!body.navTree &&
          Array.isArray(body.navTree.items) && body.navTree.items.length === 5 &&
          Array.isArray(body.views) && body.views.length === 2;
        emitCanary(status, headers, clone, shape);
      }, function () { emitCanary(status, headers, clone, false); });
    } catch (_) { emitCanary(status, headers, clone, false); }
  }, function () { emitCanary(false, false, false, false); });
})())HBTCANARY"
