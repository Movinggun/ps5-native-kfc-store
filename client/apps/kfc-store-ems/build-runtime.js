"use strict";

const fs = require("node:fs");
const path = require("node:path");
const ts = require("typescript");
const terser = require("terser");

const source = path.join(__dirname, "full-overlay.js");
const defaultTarget = path.join(__dirname, "full-overlay.es5.js");
async function compileRuntime() {
  const input = fs.readFileSync(source, "utf8");
  if (/[^\x00-\x7f]/.test(input)) throw new Error("full overlay source must be ASCII");
  const result = ts.transpileModule(input, {
    fileName: "full-overlay.js",
    compilerOptions: {
      target: ts.ScriptTarget.ES5,
      module: ts.ModuleKind.CommonJS,
      newLine: ts.NewLineKind.LineFeed,
      removeComments: false
    },
    reportDiagnostics: true
  });
  const errors = (result.diagnostics || []).filter(d => d.category === ts.DiagnosticCategory.Error);
  if (errors.length) throw new Error(ts.formatDiagnosticsWithColorAndContext(errors, {
    getCurrentDirectory: () => __dirname,
    getCanonicalFileName: name => name,
    getNewLine: () => "\n"
  }));
  const minified = await terser.minify(result.outputText, {
    ecma: 5, compress: false, mangle: false,
    format: { comments: false, beautify: false, ascii_only: true }
  });
  if (!minified.code || /[^\x00-\x7f]/.test(minified.code)) {
    throw new Error("generated runtime must be nonempty ASCII");
  }
  return `${minified.code}\n`;
}

if (require.main === module) {
  const args = process.argv.slice(2);
  if (args.length > 1 || (args.length === 1 && !args[0].startsWith("--output=")) ||
      (args.length === 1 && args[0].length === "--output=".length)) {
    console.error("usage: node build-runtime.js [--output=PATH]");
    process.exit(2);
  }
  const target = args.length ? path.resolve(args[0].slice("--output=".length)) :
    defaultTarget;
  compileRuntime().then(output => {
    fs.writeFileSync(target, output);
    console.log(`Wrote ${path.basename(target)} (${Buffer.byteLength(output)} bytes)`);
  }).catch(error => { console.error(error); process.exitCode = 1; });
}

module.exports = { compileRuntime };
