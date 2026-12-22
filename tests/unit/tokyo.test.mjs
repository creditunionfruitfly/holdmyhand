import {readFileSync} from "node:fs";
import test from "node:test";
import assert from "node:assert/strict";
import {checkTokyo} from "../../tools/stages/tokyo/check.mjs";

const stage=readFileSync("assets/stages/tokyo.pack");
const {tokyo}=JSON.parse(readFileSync("data/hazards.json"));

test("Electric Rain checks a continuous street, separated train and complete animal",()=>{
  const result=checkTokyo(stage);
  assert.equal(result.crossings,tokyo.crossings.length);
  assert(result.train && result.walkers && result.plates);
});
test("a stale pivot, incomplete tail or missing final mip fails",()=>{
  const changed=structuredClone(tokyo.crossings);
  changed.at(-2)[1]-=tokyo.bandDepth;
  assert.throws(()=>checkTokyo(stage,changed),/dimensions/);
  const broken=Buffer.from(stage);
  const where=broken.indexOf("Fluke-1");
  assert(where>0);
  broken[where]^=1;
  assert.throws(()=>checkTokyo(broken));
  assert.throws(()=>checkTokyo(stage.subarray(0,-1)),/truncated/);
});
