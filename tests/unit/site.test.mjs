import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { test } from "node:test";
import { execFileSync } from "node:child_process";
import { globSync, lstatSync, mkdirSync, mkdtempSync, readFileSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import { parse } from "yaml";
import { inventory, windowsPlayer } from "../../tools/assets.mjs";
import { inflateSync } from "node:zlib";
import { newest, restore, restoreEntries, packSite } from "../../.github/scripts/assemble-site.mjs";

test("all external actions are pinned by commit and annotated with a version", () => {
  for (const path of globSync([".github/workflows/*.yml", ".github/actions/*/action.yml"])) {
    const text = readFileSync(path, "utf8");
    assert.doesNotThrow(() => parse(text));
    for (const [, action] of text.matchAll(/uses:\s+(.+)/g))
      assert.match(action, /^(\.\/\.github\/actions\/[\w-]+|[\w/-]+@[a-f0-9]{40} # v[\d.]+)$/);
  }
});

test("milestone selection compares numeric patches and ignores non-gate tags", () => {
  assert.deepEqual(newest(["v0.1.0", "v0.0.9", "v0.0.10", "v0.0.10-rc", "v1.0.0", "v0.0.2"]),
    [["m0", "v0.0.10"], ["m1", "v0.1.0"]]);
});

const pack = "stages/paris.pack";
const hash = createHash("sha256").update("paris.pack").digest("hex");
const config = { playtest: [[pack, hash]] };

test("player manifest rejects duplicates, full packs, invalid hashes and paths outside public folders", () => {
  for (const bad of [[pack, hash], ["stages/q-full.pack", hash], ["audio/stem.wav", "stale"],
                     ["../audio/stem.wav", hash], ["private.wav", hash], ["art/her.pack", hash]])
    assert.throws(() => inventory({ playtest: [...config.playtest, bad] }));
});

test("Windows staging copies only compiled shaders, notices and the exact reviewed bytes", t => {
  const source = mkdtempSync(join(tmpdir(), "hmh-win-"));
  t.after(() => rmSync(source, { recursive: true }));
  const allowed = ["NOTICES.md", "CREDITS.md", "licenses/glm.txt", "holdmyhand.exe", "shaders/hud-ps.dxil", "assets/" + pack];
  for (const file of [...allowed, "shaders/unused.dxil", "licenses/private.txt", "assets/audio/recording.wav"]) {
    const path = join(source, file);
    mkdirSync(join(path, ".."), { recursive: true });
    writeFileSync(path, file.split("/").at(-1));
  }
  const manifest = join(source, "shader-files.txt");
  writeFileSync(manifest, "hud-ps.dxil\r\n");
  const stage = () => windowsPlayer(source, inventory(config));
  const dest = stage();
  assert.deepEqual(globSync("**/*.*", { cwd: dest }).map(f => f.replaceAll("\\", "/")).sort(), allowed.sort());
  const path = join(source, "assets", pack);
  writeFileSync(path, "changed");
  assert.throws(stage, /stale/);
  writeFileSync(path, "version https://git-lfs.github.com/spec/v1\n");
  assert.throws(stage, /unresolved LFS/);
  if (process.platform !== "win32") {
    rmSync(path);
    symlinkSync(join(source, "NOTICES.md"), path);
    assert.throws(stage, /regular file/);
  }
  writeFileSync(manifest, "../debug.dxil");
  assert.throws(stage, /shader manifest/);
});

test("frozen site retains its own metadata and excludes local-only files", { skip: process.platform === "win32" }, t => {
  const cwd = mkdtempSync(join(tmpdir(), "hmh-site-"));
  t.after(() => rmSync(cwd, { recursive: true }));
  const git = (...args) => execFileSync("git", args, { cwd, encoding: "utf8" }).trim();
  git("init", "-q", "-b", "main");
  git("-c", "user.email=fixture@example.invalid", "-c", "user.name=Fixture",
      "-c", "commit.gpgsign=false", "commit", "-q", "--allow-empty", "-m", "test");
  const site = join(cwd, "out/web/site");
  mkdirSync(join(site, "assets/stages"), { recursive: true });
  mkdirSync(join(site, "licenses"));
  mkdirSync(join(cwd, "data"));
  writeFileSync(join(cwd, "data/distribution.json"), JSON.stringify(config));
  writeFileSync(join(site, "licenses/private.txt"), "unrelated");
  for (const file of ["index.html", "boot.mjs", "prepare.mjs", "groom-worker.mjs", "groom.mjs", "groom.wasm", "review.mjs", "play.mjs", "feedback.mjs", "quality.mjs", "preferences.mjs", "bindings.mjs", "play.css", "transport.mjs", "transport.css", "sound.mjs", "arrangement.mjs", "settings.mjs", "holdmyhand.js", "holdmyhand.data",
                      "holdmyhand.wasm", "NOTICES.md", "CREDITS.md", "private.jpg"])
    writeFileSync(join(site, file), file);
  for (const file of ["paris.pack", "stage-1-full.pack", "paris.pack.prov.yaml", "private.pack"])
    writeFileSync(join(site, "assets/stages", file), file);
  const assemble = (...args) => execFileSync(process.execPath, [resolve(".github/scripts/assemble-site.mjs"), ...args], { cwd });
  assemble("--snapshot", "v0.0.0");
  const archive = join(cwd, "site-m0.zip");
  const output = join(cwd, "_site");
  execFileSync("zip", ["-qr", archive, "."], { cwd: output });
  assemble();
  const version = restore(archive, "m0", "v0.0.0", git("rev-parse", "HEAD"), output);
  assert.equal(version.ref, "v0.0.0");
  assert.equal(JSON.parse(readFileSync(join(output, "builds.json")))[0].channel, "main");
  assert.deepEqual(globSync("m0/assets/stages/*", { cwd: output }), ["m0/assets/stages/paris.pack"]);
  for (const name of ["prepare.mjs", "groom-worker.mjs", "groom.mjs", "groom.wasm", "review.mjs", "play.mjs", "feedback.mjs", "quality.mjs", "preferences.mjs", "bindings.mjs", "play.css", "transport.mjs", "transport.css", "sound.mjs", "arrangement.mjs"])
    assert.equal(readFileSync(join(output, "m0", name), "utf8"), name);
  assert.deepEqual(globSync("**/private.*", { cwd: output }), []);
  assert.throws(() => restore(archive, "m0", "v0.0.1", version.commit, join(cwd, "wrong")), /metadata/);
});

test("Pages compresses approved bytes only and restores frozen compressed builds", t => {
  const cwd=mkdtempSync(join(tmpdir(),"player-compression-"));
  t.after(()=>rmSync(cwd,{recursive:true,force:true}));
  const src=join(cwd,"source"),dest=join(cwd,"site");
  const raw=Buffer.from("shore".repeat(5000));
  const file="assets/"+pack;
  const expected=new Map([[pack,createHash("sha256").update(raw).digest("hex")]]);
  mkdirSync(join(src,"assets/stages"),{recursive:true});
  mkdirSync(dest);
  writeFileSync(join(src,file),raw);
  writeFileSync(join(src,"assets/stages/private.pack"),raw);
  for (const name of ["boot.mjs","index.html","settings.mjs","holdmyhand.js","holdmyhand.wasm",
                      "holdmyhand.data","NOTICES.md","CREDITS.md"]) writeFileSync(join(dest,name),name);
  writeFileSync(join(dest,"version.json"),JSON.stringify({channel:"m0",ref:"v0.0.0",commit:hash,builtAt:new Date().toISOString()}));
  writeFileSync(join(dest,"archive.mjs"),readFileSync("src/platform/web/archive.mjs"));
  const sizes=packSite(src,dest,expected);
  assert.deepEqual(sizes,{[file]:raw.length});
  // Use the actual packed files on every platform, including runners without Info-ZIP.
  const entries=globSync("**/*",{cwd:dest}).filter(p=>lstatSync(join(dest,p)).isFile())
    .map(p=>p.replaceAll("\\","/"));
  const read=entry=>readFileSync(join(dest,entry));
  restoreEntries(entries,read,"m0","v0.0.0",hash,cwd);
  const output=join(cwd,"m0");
  assert.deepEqual(globSync("assets/stages/*",{cwd:output}).map(p=>p.replaceAll("\\","/")),[file+".dfl"]);
  const code=readFileSync(join(output,"archive.mjs"),"utf8");
  assert(code.includes(JSON.stringify(sizes)));
  assert.deepEqual(inflateSync(readFileSync(join(output,file+".dfl"))),raw);
  writeFileSync(join(src,file),"tampered");
  assert.throws(()=>packSite(src,cwd,expected), /stale/);
  const reject=more=>restoreEntries([...entries,more],read,"m0","v0.0.0",hash,join(cwd,"reject"));
  assert.throws(()=>reject(file),/Duplicate/);
  assert.throws(()=>restoreEntries(["../secret"],read,"m0","v0.0.0",hash,cwd),/Unexpected archive entry/);
});
