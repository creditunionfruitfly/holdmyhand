import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { lstatSync, mkdirSync, mkdtempSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { parseArgs } from "node:util";
import { parse } from "yaml";
import { validate } from "./provenance/check.mjs";

const file = "data/distribution.json";
const digest = bytes => createHash("sha256").update(bytes).digest("hex");
const pattern = /^(?:character\/[a-z-]+\.(?:rig|pack|hair\.bin)|ui\/lettering\.pack|stages\/(?:[a-z-]+\.pack|(?:scramble-(?:red|gold)|mob-(?:east|west))\.rig)|audio\/[a-z-]+\.wav)$/;

export function inventory(config = JSON.parse(readFileSync(file)), record = false) {
  const files = new Map();
  for (const [path, hash] of config.playtest) {
    assert(pattern.test(path) && !path.endsWith("-full.pack") && !files.has(path), "invalid playtest path " + path);
    assert(record || /^[a-f0-9]{64}$/.test(hash), "missing SHA-256 for " + path);
    files.set(path, hash);
  }
  assert(files.size, "empty playtest inventory");
  return files;
}

function read(folder, path) {
  const source = join(folder, path);
  for (const part of [folder, dirname(source)])
    assert(lstatSync(part).isDirectory(), "unexpected link in " + source);
  assert(lstatSync(source).isFile(), "expected regular file at " + source);
  return readFileSync(source);
}

function check(bytes, path, expected) {
  assert(bytes.length && !bytes.subarray(0, 50).toString().startsWith("version https://git-lfs"),
    "empty or unresolved LFS file " + path);
  const hash = digest(bytes);
  if (expected) assert.equal(hash, expected, "unreviewed or stale player file " + path);
  return hash;
}

// Both release paths copy the bytes that were checked, from a clean build.
// Keep the source tree, local captures and loose files out of the package.
export function* checkedAssets(source, files = inventory()) {
  for (const [path, hash] of files) {
    const bytes = read(join(source, "assets"), path);
    check(bytes, path, hash);
    yield [path, bytes];
  }
}

export function copyAssets(source, destination, files = inventory()) {
  for (const [path, bytes] of checkedAssets(source, files)) {
    const output = join(destination, "assets", path);
    mkdirSync(dirname(output), { recursive: true });
    writeFileSync(output, bytes, { flag: "wx" });
  }
}

export function windowsPlayer(source = "out/windows", files = inventory()) {
  const shaders = read(source, "shader-files.txt").toString().trim().split(/\r?\n/);
  assert(shaders.every(name => /^[\w-]+\.dxil$/.test(name)), "unexpected shader manifest");
  const player = mkdtempSync(join(source, "player-"));
  for (const path of ["holdmyhand.exe", "NOTICES.md", "CREDITS.md", "licenses/glm.txt",
                      ...shaders.map(name => "shaders/" + name)]) {
    const bytes = read(source, path);
    assert(bytes.length, "empty player file " + path);
    const target = join(player, path);
    mkdirSync(dirname(target), { recursive: true });
    writeFileSync(target, bytes, { flag: "wx" });
  }
  copyAssets(source, player, files);
  return player;
}

async function pack(tier, record) {
  assert(["playtest", "full"].includes(tier), "expected --tier playtest or --tier full");
  const config = JSON.parse(readFileSync(file));
  const rows = [];
  function source(path) {
    validate(parse(read("assets", path + ".prov.yaml").toString()));
    return read("assets", path);
  }
  for (const [path, expected] of inventory(config, record)) {
    const bytes = source(path);
    const hash = check(bytes, path, record ? null : expected);
    rows.push({ path, bytes: bytes.length, hash });
  }
  const dest = "out/assets";
  mkdirSync(dest, { recursive: true });
  if (tier === "full") {
    const { extension, fullStage } = await import("./stages/detail.mjs");
    const [name, expected] = config.full;
    assert(/^stage-[1-9]\d*-full\.pack$/.test(name) && /^[a-f0-9]{64}$/.test(expected));
    const bytes = fullStage(source("stages/paris.pack"), source(extension.slice("assets/".length)));
    const hash = check(bytes, name, record ? null : expected);
    config.full = [name, hash];
    writeFileSync(join(dest, name), bytes);
    console.log(name, bytes.length, "bytes", hash);
  }
  if (record) {
    config.playtest = rows.map(({path, hash}) => [path, hash]);
    writeFileSync(file, JSON.stringify(config, null, 2) + "\n");
  }
  writeFileSync(join(dest, "playtest.json"), JSON.stringify(rows, null, 2) + "\n");
  console.log(rows.length, "approved player files,", rows.reduce((n, f) => n + f.bytes, 0), "bytes");
}

if (import.meta.main) {
  const { values: { tier, paths, windows, record } } = parseArgs({ options: {
    tier: { type: "string" }, paths: { type: "boolean" },
    windows: { type: "boolean" }, record: { type: "boolean" },
  } });
  assert([tier, paths, windows].filter(Boolean).length === 1 && (!record || tier), "select one asset operation");
  if (paths) process.stdout.write([...inventory().keys()].join(";"));
  else if (windows) process.stdout.write(windowsPlayer());
  else await pack(tier, record);
}
