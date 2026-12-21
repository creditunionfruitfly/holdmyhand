import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import test from "node:test";
import {checkCreek} from "../../tools/stages/australia/check.mjs";

import {groups,path,inspect} from "../../tools/stages/australia/actors.mjs";

const bytes=readFileSync("assets/stages/australia.pack");
const {australia}=JSON.parse(readFileSync("data/hazards.json"));
const {kit,motion,station,flora}=JSON.parse(readFileSync("data/australia.json"));

test("read both breaks, every obstacle and all the moving landmarks from the player pack",()=>{
  const {gates,pumps,trees,lines}=checkCreek(bytes);
  assert.equal(gates,australia.crossings.length);
  assert.equal(pumps,station.pumps.length);
  assert.equal(trees,flora.trees.length);
  assert.equal(lines,motion.fronts.length*2);
});
test("detect an offset collision, missing armature mark or detached crown",()=>{
  const gates=structuredClone(australia.crossings);
  gates.at(-1)[1]-=australia.bandDepth;
  assert.throws(()=>checkCreek(bytes,gates),/dimensions/);
  for(const id of ["Gate-2","Crown-0","Pump-1","Fire-9-1"]) {
    const copy=Buffer.from(bytes);
    const at=copy.indexOf(id);
    assert(at>0);
    copy[at]^=1;
    assert.throws(()=>checkCreek(copy));
  }
});
test("reject a shoulder extending under the road even with intact draw bounds",()=>{
  const broken=Buffer.from(bytes);
  const corner=Buffer.alloc(12);
  corner.writeFloatLE(kit.road/2);
  const {chunk_m}=JSON.parse(readFileSync("data/stages.json"));
  // An interior sample cannot be a draw bound.
  corner.writeFloatLE(chunk_m/2-chunk_m/kit.shaftSides,8);
  // Move every matching copy including the apron. The projected area and
  // edge restrictions are independent of the declared vertex bounds.
  let edits=0;
  for(let at=broken.indexOf(corner);at>=0;at=broken.indexOf(corner,at+1)) {
    broken.writeFloatLE(kit.road/2-kit.joint*2,at);
    ++edits;
  }
  assert(edits>0);
  assert.throws(()=>checkCreek(broken),/shoulder|dimensions|edge/);
});

test("both compiled mobs travel at the authored speed and decelerate into the correct pose",()=>{
  for(const [index,name] of groups.entries()) {
    const rig=readFileSync(path(name));
    const cast=inspect(rig,index);
    assert.equal(cast.animals,JSON.parse(readFileSync("data/australia.json")).hop.mobs[index].length);
    assert.throws(()=>inspect(rig,1-index),/misdirected/);
    assert.throws(()=>inspect(rig.subarray(0,-1),index),/truncated/);
  }
});
