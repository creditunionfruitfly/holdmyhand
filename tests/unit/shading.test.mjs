import { test } from "node:test";
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

test("the host and shader use identical material codes and measured positive widths", t => {
  const folder = mkdtempSync(join(tmpdir(), "hmh-shading-"));
  t.after(() => rmSync(folder, { recursive: true }));
  execFileSync(process.execPath, ["tools/configure.mjs", folder]);
  const cpp = readFileSync(join(folder, "programs.hpp"), "utf8");
  const slang = readFileSync(join(folder, "portrait.slang"), "utf8");
  const { programs, finish } = JSON.parse(readFileSync("data/portrait.json", "utf8"));
  assert.equal(programs[0], "ordinary");
  assert.deepEqual(/Program \{ ([a-z, ]+) \}/.exec(cpp)[1].split(", "), programs);
  for (const [index, name] of programs.entries())
    assert(slang.includes(`uint SURFACE_${name} = ${index};`));
  for (const [key, value] of Object.entries(finish)) {
    if (key === "_source") continue;
    if (!Array.isArray(value)) assert(value > 0, key);
    else assert.equal(value.length, 3, key);
  }
});
