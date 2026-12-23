"use strict";

const fs = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");
const zlib = require("node:zlib");
const { execFileSync } = require("node:child_process");

const root = path.resolve(__dirname, "..");
const version = JSON.parse(fs.readFileSync(path.join(root, "package.json"), "utf8")).version;
const name = `native-store-public-v${version}`;
const outputDirectory = path.resolve(root, "../../releases");
const output = path.join(outputDirectory, `${name}.tar.gz`);
const allowlist = [".gitignore", "README.md", "NOTICE.md", "LICENSE",
  "package.json", "package-lock.json", "config.example.json", "catalog.example.json",
  "start.js", "start-store.cmd", "setup", "src", "web",
  "admin-app/package.json", "admin-app/package-lock.json",
  "admin-app/tsconfig.json", "admin-app/vite.config.ts",
  "admin-app/index.html", "admin-app/src", "docs/screenshots", "scripts/check-release.js",
  "scripts/build-release.js",
  "scripts/ensure-portable-node.ps1"];
const forbiddenExtensions = new Set([".pkg", ".elf", ".self", ".sprx", ".pfs"]);

execFileSync(process.execPath, [path.join(__dirname, "check-release.js")],
  { cwd: root, stdio: "inherit" });

const files = [];
function collect(relative) {
  const full = path.resolve(root, relative);
  const within = path.relative(root, full);
  if (!within || within === ".." || within.startsWith(`..${path.sep}`) ||
      path.isAbsolute(within)) throw new Error("Release path escapes project");
  const stat = fs.lstatSync(full);
  if (stat.isSymbolicLink()) throw new Error(`Release cannot include symlink: ${relative}`);
  if (stat.isDirectory()) {
    for (const name of fs.readdirSync(full).sort()) collect(path.join(relative, name));
    return;
  }
  if (!stat.isFile() || forbiddenExtensions.has(path.extname(relative).toLowerCase()))
    throw new Error(`Invalid release file: ${relative}`);
  files.push({ relative: relative.replaceAll("\\", "/"), data: fs.readFileSync(full) });
}
for (const relative of allowlist) collect(relative);
files.sort((a, b) => a.relative.localeCompare(b.relative));

function octal(header, offset, width, value) {
  const digits = value.toString(8);
  if (digits.length > width - 1) throw new Error("Tar number is too large");
  header.write(digits.padStart(width - 1, "0") + "\0", offset, width, "ascii");
}
function member(name, data) {
  const encoded = Buffer.from(name, "utf8");
  if (encoded.length > 100) throw new Error(`Tar path exceeds 100 bytes: ${name}`);
  const header = Buffer.alloc(512);
  encoded.copy(header, 0);
  octal(header, 100, 8, 0o644);
  octal(header, 108, 8, 0);
  octal(header, 116, 8, 0);
  octal(header, 124, 12, data.length);
  octal(header, 136, 12, 0);
  header.fill(32, 148, 156);
  header.write("0", 156, 1, "ascii");
  header.write("ustar\0", 257, 6, "ascii");
  header.write("00", 263, 2, "ascii");
  const checksum = header.reduce((sum, byte) => sum + byte, 0);
  const check = checksum.toString(8).padStart(6, "0");
  header.write(check + "\0 ", 148, 8, "ascii");
  const padding = Buffer.alloc((512 - data.length % 512) % 512);
  return [header, data, padding];
}
const parts = [];
for (const file of files) parts.push(...member(`${name}/${file.relative}`, file.data));
parts.push(Buffer.alloc(1024));
const archive = zlib.gzipSync(Buffer.concat(parts), { level: 9, mtime: 0 });
const digest = crypto.createHash("sha256").update(archive).digest("hex");
fs.mkdirSync(outputDirectory, { recursive: true });
const temporary = `${output}.${process.pid}.tmp`;
try {
  fs.writeFileSync(temporary, archive, { flag: "wx" });
  fs.renameSync(temporary, output);
} finally {
  if (fs.existsSync(temporary)) fs.rmSync(temporary);
}
fs.writeFileSync(`${output}.sha256`, `${digest}  ${path.basename(output)}\n`);
console.log(`${output}\nSHA-256 ${digest}\n${files.length} source and documentation files`);
