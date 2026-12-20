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
