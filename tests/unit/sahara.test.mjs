import {current,validate} from "../../tools/bake/sahara.mjs";
import test from "node:test";
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {checkSahara} from "../../tools/stages/sahara/check.mjs";

const bytes=readFileSync("assets/stages/sahara.pack");
const {crossings}=JSON.parse(readFileSync("data/hazards.json")).sahara;

test("the Salt Road has a continuous bed through the second dissolve",()=>{
  const report=checkSahara(bytes);
  assert.equal(report.crossings,crossings.length);
  assert.equal(report.wet,crossings.filter(([kind])=>kind==="silt").length);
});

test("reject a stale roller, sail, wet band or final mip",()=>{
  for(const kind of ["tumble","squall","silt"]){
    const copy=structuredClone(crossings);
    copy.find(([k])=>k===kind)[1]+=1;
    assert.throws(()=>checkSahara(bytes,copy),/dimensions/);
  }
  assert.throws(()=>checkSahara(bytes.subarray(0,-1)),/truncated/);
});
test("the Salt Road field identifies its geometry, sky and earlier projections",()=>{
  const {probes,paths,depths}=current();
  assert(depths>probes);
  assert.equal(paths,probes*JSON.parse(readFileSync("data/gi.json")).paths);
  const block=readFileSync("assets/stages/sahara-light.pack");
  const tail=block.subarray(-2*depths);
  assert.throws(()=>validate(block.subarray(0,-2)),/size/);
  block[24]^=1;
  assert.throws(()=>validate(block),/damaged desert light/);
  block[24]^=1;
  tail[tail.length-1]^=1;
  assert.throws(()=>validate(block),/damaged/);
});
