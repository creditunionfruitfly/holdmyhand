import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { checkFolder } from "../provenance/check.mjs";

const config = JSON.parse(readFileSync("data/hair.json", "utf8"));
const inRange = (v, [min, max]) => min <= v && v <= max;
const roundoff = 2 ** -23; // binary32 precision at one

export function inspectGroom(bytes) {
  const u32 = at => bytes.readUInt32LE(at);
  const f32 = at => bytes.readFloatLE(at);
  const vec = at => [f32(at), f32(at + 4), f32(at + 8)];
  assert.equal(bytes.subarray(0, 8).toString(), "HMHHAIR\0", "missing HMHHAIR header. Fetch assets/** with Git LFS");
  assert.equal(u32(8), 1, "unknown groom version");
  const vertices = u32(12), faces = u32(16), guides = u32(20), points = u32(24), strands = u32(28);
  assert.deepEqual([guides, points, strands, u32(32), u32(36)],
    [config.guides, config.points_per_guide, config.strands, config.interpolation_guides, 32]);
  const facesAt = 40 + vertices * 12;
  const guidesAt = facesAt + faces * 12;
  const rootsAt = guidesAt + guides * points * 12;
  assert.equal(bytes.length, rootsAt + strands * 32, "wrong groom length");
  const scalp = Array.from({ length: vertices }, (_, i) => vec(40 + 12 * i));
  const triangles = Array.from({ length: faces }, (_, i) => {
    const indices = [0, 4, 8].map(offset => u32(facesAt + 12 * i + offset));
    assert(indices.every(j => j < vertices) && new Set(indices).size === 3, "invalid scalp face");
    const [a, b, c] = indices.map(j => scalp[j]);
    const e = b.map((x, j) => x - a[j]), f = c.map((x, j) => x - a[j]);
    const normal = e.map((_, j) => {
      const u = (j + 1) % 3, v = (j + 2) % 3;
      return e[u] * f[v] - e[v] * f[u];
    });
    assert(Math.hypot(...normal) > 0, "degenerate scalp face");
    return { a, e, f, normal };
  });
  const samples = [];
  let rootError = 0;
  for (let g = 0; g < guides; ++g) {
    const start = guidesAt + g * points * 12;
    const root = vec(start);
    let prev = root, length = 0;
    for (let k = 1; k < points; ++k) {
      const next = vec(start + k * 12);
      const segment = Math.hypot(...next.map((x, j) => x - prev[j]));
      assert(inRange(segment, config.segment_range_m), `bad segment in guide ${g}`);
      length += segment;
      prev = next;
    }
    assert(inRange(length, config.guide_range_m), `bad length for guide ${g}`);
    samples.push({ root, next: vec(start + 12), region: bytes.readUInt16LE(rootsAt + g * 32 + 18) });
  }
  const locations = new Set(), seeds = new Set();
  const inside = (u, v) => u >= 0 && v >= 0 && u + v <= 1 + roundoff;
  for (let k = 0, at = rootsAt; k < strands; ++k, at += 32) {
    const face = u32(at), u = f32(at + 4), v = f32(at + 8);
    assert(face < faces && inside(u, v), `root ${k} is off the scalp`);
    const ids = [12, 14, 16].map(i => bytes.readUInt16LE(at + i));
    const region = bytes.readUInt16LE(at + 18);
    assert(new Set(ids).size === 3 && ids.every(i => samples[i]?.region === region),
      `strand ${k} has invalid guides`);
    assert(inside(f32(at + 20), f32(at + 24)), `invalid weights for strand ${k}`);
    if (k < guides) {
      assert.equal(ids[0], k, "guide binding out of order");
      const { a, e, f, normal } = triangles[face];
      const error = Math.hypot(...samples[k].root.map((x, j) => x - a[j] - u * e[j] - v * f[j]));
      assert(error <= config.root_tolerance_m, `detached guide ${k}`);
      const { root, next } = samples[k];
      const outward = normal.reduce((d, x, j) => d + x * (next[j] - root[j]), 0);
      assert(outward > 0, `guide ${k} points into the scalp`);
      rootError = Math.max(error, rootError);
    }
    locations.add(bytes.toString("hex", at, at + 12));
    seeds.add(u32(at + 28));
  }
  assert.equal(locations.size, strands, "duplicate root coordinates");
  assert.equal(seeds.size, strands, "reused strand seed");
  return { guides, points, strands, rootError };
}

export function checkGroom() {
  checkFolder("assets/character");
  return inspectGroom(readFileSync("assets/character/her.hair.bin"));
}

if (import.meta.main) console.log("Validated groom", checkGroom());
