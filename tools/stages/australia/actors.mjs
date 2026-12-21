import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {compileRig} from "../../../extern/raysynapse/engine/animation/gltf.mjs";
import {readAction} from "../clock/cast.mjs";

const read=id=>JSON.parse(readFileSync("data/"+id+".json"));
const {hop,kit}=read("australia");
const {hz}=read("run");
const {gravity_mps2:g}=read("gait");
const stride=hop.ticks*hop.speed/hz;
const reach=hop.planted*hop.speed/(2*hz);
const last=hop.hold+Math.max(...hop.mobs[0].map(([,,,,,f,n])=>f+n*hop.ticks+hop.planted));
export const groups=["east","west"];
export const path=name=>"assets/stages/mob-"+name+".rig";
const near=(v,w)=>assert(Math.abs(v-w)<kit.joint/100,"bad landing "+v+" / "+w);

export function inspect(bytes,index) {
  const {u,word,take,many,keys,linked,blended,vertices,bindings,position}=
    readAction(bytes,"Bound "+index,hz,last);
  const group=hop.mobs[index];
  for(const [name,,,offset,plane,first,hops] of group) {
    const root=keys.get("0/"+name+".Pelvis");
    assert(root,"missing locomotion");
    const point=(tick,lane)=>bytes.readFloatLE(root+tick*16+lane*4);
    for(const joint of ["Head","Pelvis","Back","Neck","Tail0","Tail1","Tail2","Tail3",
        ...["L","R"].flatMap(side=>["Thigh","Crus","Foot","Arm","Wrist","Paw","Ear"].map(n=>n+side))]) {
      const key=name+"."+joint;
      assert(linked.has(key) && keys.has("1/"+key),"unbound or still "+key);
      if(!joint.startsWith("Ear")) assert(blended.has(key),"missing blend "+key);
    }
    for(let t=0;t<=last;++t) {
      near(point(t,0),plane);
      if(t<=first) near(point(t,2),hops*stride-offset);
      if(t>=first+hops*hop.ticks+hop.planted) near(point(t,2),-offset);
    }
    for(let n=0;n<hops;++n) {
      const tick=first+n*hop.ticks+hop.planted;
      const landing=first+(n+1)*hop.ticks;
      const x=(hops-n)*stride-offset;
      near(point(tick,2),x-reach);
      near(point(landing,2),x-stride+reach);
      for(let t=tick+1;t<landing;++t)
        near(point(t,2)-point(t-1,2),-hop.speed/hz);
      // Even on the sloping shoulder, acceleration in world metres
      // must not change with the scale of the animal.
      const z=point(tick,1),rise=point(landing,1)-z;
      for(let t=tick;t<=landing;++t)
        near(point(t,1),z+rise*(t-tick)/(landing-tick)+g*(t-tick)*(landing-t)/(2*hz*hz));
    }
  }
  assert.equal(word(8),"SCENE001");
  const [nodes,draws,surfaces,maps,count,indices]=many(6,u);
  assert.deepEqual([nodes,draws,surfaces,maps,count],[1,hop.finish.length,hop.finish.length,0,vertices]);
  word();
  take(68+40*draws);
  const names=many(surfaces,()=>{const k=word();take(64);return k;});
  assert.deepEqual(names.sort(),hop.finish.map(([n])=>"Mob "+n).sort());
  // UVs sample the already resident coat maps in the scene pack.
  const base=take(64*vertices);
  let covered=false;
  for(let k=0;k<vertices;++k) {
    const s=bytes.readFloatLE(base+64*k+24),t=bytes.readFloatLE(base+64*k+28);
    assert(Number.isFinite(s) && Number.isFinite(t));
    covered ||= s>0 && t>0;
  }
  assert(covered,"unmapped coat");
  take(4*indices);
  assert.equal(position(),bytes.length);
  return {animals:group.length,vertices,bindings,triangles:indices/3,frames:last+1};
}

if(import.meta.main) {
  for(const [i,name] of groups.entries()) {
    if(!process.argv.includes("--check")) await compileRig("out/stages/australia/mob-"+name+".glb",path(name));
    console.log("Ember Creek",name,inspect(readFileSync(path(name)),i));
  }
}
