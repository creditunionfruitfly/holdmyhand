import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

// Independent integer reference. All three CTest presets check this same committed golden.
test("sfc32 stream and route checksum agree with the golden replay", () => {
  const run = JSON.parse(readFileSync("data/run.json", "utf8"));
  const { chunk_m } = JSON.parse(readFileSync("data/stages.json", "utf8"));
  let a = 0, b = run.seed, c = 0, counter = 1;
  const { shiftRight, shiftLeft, rotation, warmup } = run.sfc32;
  function next() {
    const sum = (a + b + counter++) >>> 0;
    a = b ^ (b >>> shiftRight);
    b = (c + (c << shiftLeft)) >>> 0;
    c = ((c << rotation | c >>> (32 - rotation)) + sum) >>> 0;
    return sum;
  }
  for (let i = 0; i < warmup; ++i) next();
  const variants = [];
  const row = Buffer.alloc(28); // u64 tick, IEEE-754 double metres, u64 chunk, u32 variant
  let hash = run.replay.offsetBasis;
  for (let tick = 1; tick <= run.hz * run.autoplay_seconds; ++tick) {
    const metres = tick * run.speed_mps / run.hz;
    const chunk = Math.floor(metres / chunk_m);
    while (chunk >= variants.length) variants.push(next());
    row.writeBigUInt64LE(BigInt(tick));
    row.writeDoubleLE(metres, 8);
    row.writeBigUInt64LE(BigInt(chunk), 16);
    row.writeUInt32LE(variants[chunk], 24);
    for (const byte of row) hash = Math.imul(hash ^ byte, run.replay.prime) >>> 0;
  }
  assert.equal(hash.toString(16).padStart(8, "0"), readFileSync("tests/sim/route.hash", "utf8").trim());
});
