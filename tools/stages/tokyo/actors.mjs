import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {compileRig} from "../../../extern/raysynapse/engine/animation/gltf.mjs";

const read=id=>JSON.parse(readFileSync("data/"+id+".json"));
const city=read("tokyo");
const {commuters:cast,motion,kit}=city;
const {tokyo:{crowdSpan}}=read("hazards");
const {hz}=read("run");
const step=motion.step/2;
const walk=cast.steps*Math.round(step*hz/cast.speed);
const last=walk+Math.max(...cast.lead)+hz;
export const streams=["red","gold"];
export const path=name=>"assets/stages/scramble-"+name+".rig";

// Inspect the same SKIN0001 prefix and SCENE001 geometry the two players load.
// In particular a rig can be valid but point the entire queue away from the road.
export function inspect(bytes,line) {
  let pos=0;
  const take=size=>{
    const start=pos;
    pos+=size;
    assert(pos<=bytes.length,"truncated crossing");
    return start;
  };
  const u=()=>bytes.readUInt32LE(take(4));
  const f=()=>bytes.readFloatLE(take(4));
  const many=(n,fn)=>Array.from({length:n},()=>fn());
  const word=(n=u())=>bytes.toString("utf8",take(n),pos);
  assert.equal(word(8),"SKIN0001");
  const [nodes,bindings,vertices,morphs,clips]=many(5,u);
  assert.equal(clips,1);
  assert.equal(morphs,0);
  const names=many(nodes,()=>{const key=word();take(44);return key});
  const joints=many(bindings,()=>names[bytes.readUInt32LE(take(68))]);
  const linked=new Set(),blended=new Set();
  for(let k=0;k<vertices;++k) {
    const start=take(64);
    let sum=0;
    for(let j=0;j<8;++j) {
      const weight=bytes.readFloatLE(start+32+4*j);
      if(!weight) continue;
      const bone=joints[bytes.readUInt32LE(start+4*j)];
      assert(bone && weight>0 && weight<=1,"broken joint index or weight");
      linked.add(bone);
      if(weight<1) blended.add(bone);
      sum+=weight;
    }
    assert(Math.abs(sum-1)<=2**-23,"incomplete weights");
  }
  assert.equal(word(),"Cross "+line,"misdirected crossing");
  assert.equal(f(),Math.fround(last/hz));
  const tracks=u(),keys=new Map();
  for(let k=0;k<tracks;++k) {
    const [kind,idx,mode,size]=many(4,u);
    assert(mode<=1);
    if(size===last+1) {
      for(let t=0;t<size;++t) assert.equal(f(),Math.fround(t/hz),"misaligned key");
      keys.set(kind+"/"+names[idx],take(16*size));
    } else take(20*size);
  }
  const group=cast.cast[line];
  assert.equal(group.length,motion.walkers);
  for(const [slot,[id,,,,,,,,roof]] of group.entries()) {
    const prefix=id+".";
    for(const limb of ["Thigh","Shin","Foot","Toe","Arm","Sleeve"])
      for(const hand of ["L","R"]) assert(blended.has(prefix+limb+hand),"missing bend "+prefix+limb+hand);
    for(const joint of ["Hip","Spine","Chest","Neck","ThighL","ThighR","ShinL","ShinR","ArmL","ArmR"])
      assert(keys.has("1/"+prefix+joint),"missing animation "+prefix+joint);
    for(const joint of ["Face","HandL","HandR",...(roof==="hood"?[]:["Grip"])])
      assert(linked.has(prefix+joint),"detached "+prefix+joint);
    const hip=keys.get("0/"+prefix+"Hip");
    assert(hip,"missing travel");
    const depth=tick=>bytes.readFloatLE(hip+16*tick+8);
    const landing=-crowdSpan*slot;
    const near=(actual,want)=>assert(Math.abs(actual-want)<kit.joint/100,"off course "+prefix+"Hip");
    near(depth(cast.lead[slot]),landing-step*(cast.steps-1));
    for(let t=walk+cast.lead[slot];t<=last;++t) near(depth(t),landing);
  }
  assert.equal(word(8),"SCENE001");
  const [objects,batches,materials,maps,count,indices]=many(6,u);
  assert.deepEqual([objects,batches,materials,maps,count],[1,cast.materials.length,cast.materials.length,0,vertices]);
  word();
  take(68+batches*40);
  const fabrics=many(materials,()=>{const key=word();take(64);return key});
  assert.deepEqual(fabrics.sort(),cast.materials.map(([name])=>"Cross "+name).sort());
  const start=take(64*vertices);
  for(const [id,,,,tint] of group) {
    const rgb=city.ink[tint];
    let match=false;
    for(let n=0;n<count && !match;++n)
      match=rgb.every((c,j)=>Math.abs(bytes.readFloatLE(start+64*n+48+4*j)-c)<=1/255);
    assert(match,"missing coat dye for "+id);
  }
  take(4*indices);
  assert.equal(pos,bytes.length);
  return {walkers:group.length,vertices,bindings,triangles:indices/3,frames:last+1};
}

if(import.meta.main) {
  for(const [i,name] of streams.entries()) {
    await compileRig("out/stages/tokyo/scramble-"+name+".glb",path(name));
    console.log(name,inspect(readFileSync(path(name)),i));
  }
}
