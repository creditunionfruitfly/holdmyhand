import { execFileSync } from "node:child_process";
import { deflateSync } from "node:zlib";
import { appendFileSync, copyFileSync, globSync, lstatSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { parseArgs } from "node:util";
import { checkedAssets, inventory } from "../../tools/assets.mjs";

const git = ref => execFileSync("git", ["rev-parse", ref], { encoding: "utf8" }).trim();
const run = (cmd, args) => execFileSync(cmd, args, { encoding: "utf8" }).trim();
const tagPattern = /^v0\.(0|[1-9]\d*)\.(0|[1-9]\d*)$/;
const required = ["index.html", "boot.mjs", "settings.mjs", "holdmyhand.js", "holdmyhand.wasm",
                  "holdmyhand.data", "NOTICES.md", "CREDITS.md"];
const licenses = ["compiler-rt", "dawn", "emscripten", "glm", "libcxx", "libcxxabi", "libunwind",
                  "llvm-libc", "musl", "webgpu-cpp"];
const publicFiles = new Set([...required, "archive.mjs", "review.mjs", "play.mjs", "feedback.mjs", "quality.mjs", "preferences.mjs", "bindings.mjs", "play.css", "touch.mjs", "touch.css", "transport.mjs", "transport.css", "arrangement.mjs",
  "sound.mjs", "prepare.mjs", "groom-worker.mjs", "groom.mjs", "groom.wasm", ...licenses.map(name => "licenses/" + name + ".txt")]);

export function newest(tags) {
  const gates = new Map();
  for (const tag of tags) {
    const match = tag.match(tagPattern);
    if (!match) continue;
    const key = "m" + match[1];
    if (!gates.has(key) || BigInt(match[2]) > BigInt(gates.get(key).split(".")[2])) gates.set(key, tag);
  }
  return [...gates].sort(([a], [b]) => Number(a.slice(1)) - Number(b.slice(1)));
}

export function copyPublic(from, destination) {
  for (const name of publicFiles) {
    const file = join(from, name);
    const info = lstatSync(file, { throwIfNoEntry: false });
    if (!info) continue;
    if (!info.isFile() || !lstatSync(dirname(file)).isDirectory()) throw new Error(`Unexpected deployment entry ${file}`);
    const target = join(destination, name);
    mkdirSync(dirname(target), { recursive: true });
    copyFileSync(file, target);
  }
}

export function packSite(source, destination, files = inventory(), options = {}) {
  const sizes = {};
  for (const [path, raw] of checkedAssets(source, files)) {
    const encoded = deflateSync(raw,options);
    const compressed = encoded.length < raw.length;
    const name = "assets/" + path;
    const file = join(destination, name + (compressed ? ".dfl" : ""));
    mkdirSync(dirname(file), { recursive: true });
    writeFileSync(file, compressed ? encoded : raw, { flag:"wx" });
    if (compressed) sizes[name] = raw.length;
  }
  if (Object.keys(sizes).length) {
    const index = join(destination, "archive.mjs");
    if (!lstatSync(index).isFile()) throw Error("Missing archive loader");
    appendFileSync(index, "\nObject.assign(sizes," + JSON.stringify(sizes) + ");\n");
  }
  return sizes;
}

export function verify(folder) {
  for (const path of required)
    if (!lstatSync(join(folder, path)).size) throw new Error(`Empty player file ${path}`);
}

export function restore(zip, channel, tag, commit, destination) {
  const entries = run("unzip", ["-Z1", zip]).split("\n");
  const read = entry => execFileSync("unzip", ["-p", zip, entry], { maxBuffer: 1_000_000_000 });
  return restoreEntries(entries, read, channel, tag, commit, destination);
}

// Validate each entry before reading its bytes. Only write regular files inside the gate.
export function restoreEntries(entries, read, channel, tag, commit, destination) {
  const folder = join(destination, channel);
  const allowed = new Set([...publicFiles, "version.json"]);
  for (const key of inventory().keys()) {
    allowed.add("assets/" + key);
    allowed.add("assets/" + key + ".dfl");
  }
  const extracted = new Set();
  for (const entry of entries) {
    if (entry.endsWith("/")) continue;
    if (!allowed.has(entry)) throw new Error(`Unexpected archive entry ${entry}`);
    const name = entry.replace(/\.dfl$/, "");
    if (extracted.has(name)) throw new Error("Duplicate archive entry " + name);
    extracted.add(name);
    const file = join(folder, entry);
    mkdirSync(dirname(file), { recursive: true });
    writeFileSync(file, read(entry), { flag: "wx" });
  }
  verify(folder);
  const version = JSON.parse(readFileSync(join(folder, "version.json"), "utf8"));
  if (version.ref !== tag || version.channel !== channel || version.commit !== commit || !Date.parse(version.builtAt))
    throw new Error(`Invalid frozen metadata for ${tag}`);
  return version;
}

function downloadGates(destination) {
  const repo = process.env.GITHUB_REPOSITORY ?? "creditunionfruitfly/holdmyhand";
  const tags = run("gh", ["api", "--paginate", `repos/${repo}/releases`, "--jq",
    ".[] | select(.draft == false) | .tag_name"]).split("\n");
  const temp = mkdtempSync(join(tmpdir(), "hmh-gates-"));
  try {
    return newest(tags).map(([channel, tag]) => {
      const file = `site-${channel}.zip`;
      run("gh", ["release", "download", tag, "--repo", repo, "--pattern", file, "--dir", temp]);
      return restore(join(temp, file), channel, tag, git(`refs/tags/${tag}^{commit}`), destination);
    });
  } finally { rmSync(temp, { recursive: true, force: true }); }
}

if (import.meta.main) {
  const { values } = parseArgs({ options: { snapshot: { type: "string" }, restore: { type: "boolean" } } });
  const gate = values.snapshot?.match(tagPattern);
  if (values.snapshot !== undefined && (!gate || values.restore)) throw new Error("Expected --snapshot v0.<n>.<patch>");
  const output = "_site";
  rmSync(output, { recursive: true, force: true });
  copyPublic("out/web/site", output);
  packSite("out/web/site", output);
  verify(output);
  const version = { channel: gate ? "m" + gate[1] : "main", commit: git("HEAD"),
    ref: values.snapshot ?? process.env.BUILD_REF ?? "refs/heads/main", builtAt: new Date().toISOString() };
  const write = (name, data) => writeFileSync(join(output, name), JSON.stringify(data, null, 2) + "\n");
  write("version.json", version);
  if (!gate) {
    const frozen = values.restore ? downloadGates(output) : [];
    write("builds.json", [version, ...frozen].map(v => ({ ...v, path: v.channel === "main" ? "./" : `./${v.channel}/` })));
  }
  const bytes = globSync("_site/**/*").reduce((total, path) => total + lstatSync(path).size, 0);
  if (bytes > 1_000_000_000) throw new Error("Pages site exceeds the 1 GB limit");
  console.log(version, bytes, "bytes");
}
