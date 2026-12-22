import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync, writeFileSync } from "node:fs";
import { inspect } from "./rig.mjs";

const path = "assets/character/hands.pack";
const tag = Buffer.from("HMHMSK01");

// The scene pack duplicates vertices along UV islands. Recover the same
// material attributes for every duplicate using the exact float position.
function source(actor) {
  const input = readFileSync("out/character/" + actor + ".hands");
  assert.equal(input.length % 20, 0);
  const lookup = new Map();
  for (let p = 0; p < input.length; p += 20) {
    const key = input.toString("hex", p, p + 12);
    const pair = [12, 16].map(offset => {
      const value = input.readFloatLE(p + offset);
      assert(value >= 0 && value <= 1, "mask outside unit interval");
      return Math.round(value * 255);
    });
    if (lookup.has(key)) assert.deepEqual(lookup.get(key), pair, "conflicting mask values");
    lookup.set(key, pair);
  }
  return lookup;
}

function processHands(input) {
  let offset = tag.length;
  const result = [tag], digest = createHash("sha256");
  if (input) assert(input.subarray(0, offset).equals(tag), "hand mask header");
  for (const actor of ["her", "runner"]) {
    const rig = readFileSync("assets/character/" + actor + ".rig");
    const lookup = input ? undefined : source(actor);
    inspect(actor, rig, ({ vertices, draws, surfaces, geometry, elements }) => {
      const data = Buffer.alloc(vertices * 2);
      const hand = new Set();
      for (const draw of draws) {
        if (!/^(palm|forearm)-[lr]$/.test(surfaces[draw.material].name)) continue;
        let nail = false, volar = false, dorsal = false;
        for (let j = draw.first; j < draw.first + draw.size; ++j) {
          const i = rig.readUInt32LE(elements + j * 4);
          const p = geometry + i * 64;
          const key = rig.toString("hex", p, p + 12);
          const pair = input ? input.subarray(offset + 2*i, offset + 2*i + 2) : lookup.get(key);
          assert(pair?.length === 2, "missing " + actor + " hand vertex");
          hand.add(i);
          data.set(pair, i * 2);
          nail ||= pair[0] === 255;
          volar ||= pair[1] === 255;
          dorsal ||= pair[1] === 0;
        }
        assert(nail && volar && dorsal, "incomplete hand masks");
      }
      assert(hand.size);
      digest.update(rig.subarray(geometry, elements)).update(data);
      result.push(data);
      offset += data.length;
    });
  }
  result.push(digest.digest());
  const output = Buffer.concat(result);
  if (input) assert(input.equals(output), "stale or damaged hand masks");
  return output;
}

export function checkHands(input = readFileSync(path)) { processHands(input); }
export function bakeHands() { writeFileSync(path, processHands()); }
if (import.meta.main) bakeHands();
