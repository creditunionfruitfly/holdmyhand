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


test("rotated coverage reconstructs fully shaded pixels without a colour or phase shift", () => {
  const text = readFileSync("shaders/coverage.slang", "utf8");
  const { finish: { sampleUnit } } = JSON.parse(readFileSync("data/portrait.json", "utf8"));
  const pattern = /grid\[4\] = \{(.*)\}/.exec(text)[1];
  const samples = [...pattern.matchAll(/float2\((-?\d+),(-?\d+)\)/g)]
    .map(([, x, y]) => [+x * sampleUnit, +y * sampleUnit]);
  assert.equal(samples.length, 4);
  for (const axis of [0, 1]) {
    const offsets = samples.map(s => s[axis]).sort((a,b) => a-b);
    assert.deepEqual(offsets, offsets.map((_, i) => (i+.5)/samples.length-.5));
  }
  const mean = fn => samples.reduce((total,[x,y]) => total + fn(x,y), 0) / samples.length;
  assert.equal(mean((x,y) => x*y), 0);
  const blend = (x,y) => (1-x)*(1-y)*2 + x*(1-y)*5 + (1-x)*y*7 + x*y*11;
  for (let j=-4; j<=4; ++j) for (let i=-4; i<=4; ++i) {
    const f = i/8, g = j/8;
    // Independent slopes also cover the negative and zero jitter cases.
    assert.equal(mean((x,y) => blend(f-x*i,g-y*j)), blend(f,g));
  }
});
