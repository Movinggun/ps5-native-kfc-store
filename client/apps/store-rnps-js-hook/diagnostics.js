/* Opt-in diagnostics only. No requests, module loads, or Store actions. */
(function (root) {
  'use strict';
  if (root.__kfcStoreDiagnosticsV1) return;
  var count = 0;
  // Store bootstrap may replace console.log after the native bridge works.
  // Keep the original receiver and function without altering global logging.
  var consoleReceiver = root.console;
  var consoleLog = consoleReceiver && consoleReceiver.log;
  var apply = Reflect.apply;
  function clean(value) {
    var text;
    try { text = String(value || ''); } catch (_) { return '<unreadable>'; }
    return text.replace(/https?:\/\/[^\s"'<>]+/gi, '<url>')
      .replace(/\b(?:Bearer\s+\S+|kfcs_[A-Za-z0-9_-]+|kfcd_[A-Za-z0-9_-]+)/g, '<redacted>')
      .replace(/[^\x20-\x7e]/g, ' ').slice(0, 240);
  }
  function status(name) {
    try {
      var source = root[name], output = {};
      if (!source || typeof source.status !== 'function') return null;
      var input = source.status();
      // Copy counters and flags only; do not include account IDs or payloads.
      for (var key in input) if (Object.prototype.hasOwnProperty.call(input, key)) {
        if (typeof input[key] === 'boolean' ||
            (typeof input[key] === 'number' && isFinite(input[key]))) output[key] = input[key];
      }
      if (name === 'KfcFullOverlay' && input.lastError) output.lastError = clean(input.lastError);
      return output;
    } catch (_) { return {statusFailed: true}; }
  }
  function report(stage, error) {
    try {
      if (count >= 32 || typeof consoleLog !== 'function') return;
      var value = {seq: ++count, stage: clean(stage),
        bgs: status('__kfcStoreBgsAdapterV1'),
        catalog: status('__kfcStoreCatalogAdapterV1'),
        fetch: status('__kfcStoreFetchAdapterV1'),
        overlay: status('KfcFullOverlay')};
      if (error) value.error = {name: clean(error.name), message: clean(error.message || error)};
      var json = JSON.stringify(value);
      if (json.length <= 3000) apply(consoleLog, consoleReceiver, ['kfcdiag1|' + json]);
    } catch (_) { /* Diagnostics must never replace the original error. */ }
  }
  function sample() {
    report('bundle-return');
    if (typeof root.setTimeout === 'function') {
      [1000, 5000, 15000].forEach(function (ms) {
        root.setTimeout(function () { report('after-' + ms + 'ms'); }, ms);
      });
    }
  }
  root.__kfcStoreDiagnosticsV1 = {report: report, sample: sample};
  report('diagnostics-ready');
})(typeof globalThis !== 'undefined' ? globalThis : this);
