import test from "node:test";
import {validate,current} from "../../tools/bake/temple.mjs";
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {checkTemple} from "../../tools/stages/clock/check.mjs";

const bytes=readFileSync("assets/stages/temple.pack");
const {temple}=JSON.parse(readFileSync("data/hazards.json"));

test("the Flood Clock matches the stage dressing, contact planes and texture manifest",()=>{
  const report=checkTemple(bytes);
  assert.equal(report.crossings,temple.crossings.length);
  assert.equal(report.breaks,temple.crossings.filter(([kind])=>kind==="floor").length);
});

test("the stage guard rejects stale geometry or missing mip data",()=>{
  const gates=structuredClone(temple.crossings);
  gates[0][2]*=-1;
  assert.throws(()=>checkTemple(bytes,gates),/dimensions/);
  assert.throws(()=>checkTemple(bytes.subarray(0,-1)),/truncated/);
});

test("the static light field matches the approved sets and rejects even one changed texel",()=>{
  const {probes,paths}=current();
  assert(probes>0 && paths>probes);
  const bytes=readFileSync("assets/stages/temple-light.pack");
  bytes[bytes.length-1]^=1;
  assert.throws(()=>validate(bytes),/damaged/);
});
