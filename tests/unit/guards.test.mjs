import assert from "node:assert/strict";
import { test } from "node:test";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { sources } from "../../tools/check.mjs";
import { checkFolder, validate } from "../../tools/provenance/check.mjs";
import { checkRows } from "../../tools/engine/check-patches.mjs";
import { generate } from "../../.github/scripts/gen-pr-template.mjs";

test("every constant needs evidence", () => {
  sources({ run: { speed: 1, _source: { speed: "measurement" } } }, "fixture");
  sources({ intervals: [[1, 2], [5, 9]], _source: "timeline" }, "fixture");
  assert.throws(() => sources({ intervals: [[{ at: 2 }]], _source: "timeline" }, "fixture"), /intervals.at/);
  assert.throws(() => sources({ a: 1, b: 2, _source: { a: "test" } }, "fixture"), /fixture.b/);
});

test("provenance and likeness IDs fail closed", t => {
  const dir = mkdtempSync(join(tmpdir(), "hmh-"));
  t.after(() => rmSync(dir, { recursive: true }));
  const asset = join(dir, "test.rig");
  writeFileSync(asset, "");
  assert.throws(() => checkFolder(dir), /test.rig/);
  const record = { source: "fixture", tool: "test", date: "2026-12-19", license: "owner-licensed",
                   author_role: "character", derived_from_photos: true };
  assert.throws(() => validate(record), /likeness_release/);
  assert.throws(() => validate({ ...record, license: "unverified" }), /license/);
  assert.throws(() => validate({ ...record, derived_from_photos: "true" }), /boolean/);
  assert.throws(() => validate({ ...record, date: "2026-02-30" }), /date/);
  writeFileSync(asset + ".prov.yaml", JSON.stringify({ ...record, likeness_release: "ID-test" }));
  checkFolder(dir);
});

test("a SHA in prose cannot substitute for a patch entry", () => {
  const sha = "a".repeat(40);
  assert.throws(() => checkRows([sha], `Baseline ${sha}`));
  assert.throws(() => checkRows([sha], `| ${sha} | patch | | pending |`));
  checkRows([sha], `| ${sha} | patch | both | pending |`);
});

test("template follows shared roles and the definition of done", () => {
  const fixture = "## Roles\n```yaml\nroles: {engine: {owns: [src]}}\nshared: [{path: src, approvers: [engine]}]\n```\n## Definition of done\n- [ ] Gate\n";
  assert.match(generate(fixture), /requires engine[\s\S]*Gate/);
  assert.throws(() => generate(fixture.replace("[engine]", "[unknown]")));
});
