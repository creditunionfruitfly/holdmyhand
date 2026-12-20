import assert from "node:assert/strict";
import { test } from "node:test";
import { execFileSync } from "node:child_process";
import { globSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import { parse } from "yaml";
import { newest, restore } from "../../.github/scripts/assemble-site.mjs";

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

test("frozen site retains its own metadata and excludes local-only files", { skip: process.platform === "win32" }, t => {
  const cwd = mkdtempSync(join(tmpdir(), "hmh-site-"));
  t.after(() => rmSync(cwd, { recursive: true }));
  const git = (...args) => execFileSync("git", args, { cwd, encoding: "utf8" }).trim();
  git("init", "-q", "-b", "main");
  git("-c", "user.email=fixture@example.invalid", "-c", "user.name=Fixture",
      "-c", "commit.gpgsign=false", "commit", "-q", "--allow-empty", "-m", "test");
  const site = join(cwd, "out/web/site");
  mkdirSync(site, { recursive: true });
  mkdirSync(join(cwd, "assets/stages"), { recursive: true });
  for (const file of ["index.html", "boot.mjs", "review.mjs", "transport.mjs", "transport.css", "sound.mjs", "arrangement.mjs", "settings.mjs", "holdmyhand.js", "holdmyhand.data",
                      "holdmyhand.wasm", "NOTICES.md", "CREDITS.md", "private.jpg"])
    writeFileSync(join(site, file), file);
  for (const file of ["stage-1.pack", "stage-1-full.pack", "stage-1.pack.prov.yaml"])
    writeFileSync(join(cwd, "assets/stages", file), file);
  const assemble = (...args) => execFileSync(process.execPath, [resolve(".github/scripts/assemble-site.mjs"), ...args], { cwd });
  assemble("--snapshot", "v0.0.0");
  const archive = join(cwd, "site-m0.zip");
  const output = join(cwd, "_site");
  execFileSync("zip", ["-qr", archive, "."], { cwd: output });
  assemble();
  const version = restore(archive, "m0", "v0.0.0", git("rev-parse", "HEAD"), output);
  assert.equal(version.ref, "v0.0.0");
  assert.equal(JSON.parse(readFileSync(join(output, "builds.json")))[0].channel, "main");
  assert.deepEqual(globSync("m0/assets/stages/*", { cwd: output }), ["m0/assets/stages/stage-1.pack"]);
  for (const name of ["review.mjs", "transport.mjs", "transport.css", "sound.mjs", "arrangement.mjs"])
    assert.equal(readFileSync(join(output, "m0", name), "utf8"), name);
  assert.deepEqual(globSync("**/private.jpg", { cwd: output }), []);
  assert.throws(() => restore(archive, "m0", "v0.0.1", version.commit, join(cwd, "wrong")), /metadata/);
});
