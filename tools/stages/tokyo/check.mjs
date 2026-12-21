import assert from "node:assert/strict";
import {readFileSync} from "node:fs";

const read = id=>JSON.parse(readFileSync("data/"+id+".json"));
import {inspect,path,streams} from "./actors.mjs";
import {scene} from "../scene.mjs";
const config=read("tokyo");
const {kit,rail,fish,sections}=config;
const {tokyo} = read("hazards");
const half=read("gi").quay.settsWidth/2;
const near=(x,y)=>assert(Math.abs(x-y)<kit.joint/2,"Electric Rain dimensions changed at "+x+" / "+y);

// Validate the player bytes themselves. No Blender or loose GLB in CI.
export function checkTokyo(bytes,gates=tokyo.crossings) {
  const {roots,ids,count,stats}=scene(bytes,config,{tag:"Rain ",runway:"Street-",paving:"Rain"},half,near);
  assert.equal(count("Gate"),gates.length);
  for(const [i,[kind,z,x]] of gates.entries()) {
    const g=ids.get("Gate-"+i);
    near(g.z,z);
    near(g.x,x);
    const high=kind==="awning" || kind==="whisker";
    near(g.y,high?tokyo.underside:0);
    if(x) {
      const crowd=kind==="crowd";
      assert(g.parts.has(crowd?"Jacket":"Screen"));
      const edge=(crowd?tokyo.crowdSpan:tokyo.caseSpan)/2;
      assert(g.high[0]<=edge+kit.joint*2 && g.low[0]>=-edge-kit.joint*2);
      if(crowd) assert(ids.has("Foot-"+i+"-0") && ids.has("March-"+i+"-1"));
      else near(g.high[1],tokyo.caseRise);
    } else {
      assert(g.parts.has(high?"Tube":"Ray"));
      if(kind==="cans") assert(ids.has("Shop-"+i));
      assert(Math.min(g.high[0],-g.low[0])>=half-tokyo.bandDepth/2);
      if(!high) {
        assert(g.low[1]>=-kit.joint && g.high[1]<=read("hazards").barrel.small[1],"jump clearance");
        assert(Math.max(-g.low[2],g.high[2])<=tokyo.bandDepth/2+kit.joint);
      } else near(g.low[1],0);
    }
  }
  assert.equal(count("Train"),rail.cars);
  for(let k=0;k<rail.cars;k++) {
    const car=ids.get("Train-"+k);
    near(car.x,kit.viaduct);
    near(car.y,rail.deck);
    near(car.z,rail.lead+rail.pitch*(k+Number(k===rail.cars-1)));
    assert(car.x+car.low[0]>half && car.y+car.low[1]>tokyo.caseRise,"train inside corridor");
  }
  for(const [label,required] of Object.entries({Bell:1,Fin:fish.fins,Chime:fish.bells,
    Spine:fish.rings,Barbel:fish.rings*2,Fluke:2})){
    assert.equal(count(label),required);
    for(let i=0;i<required;i++) assert(ids.get(label+"-"+i)?.parts.size);
  }
  assert(ids.has("Scramble") && ids.has("Queue-1") && ids.has("Queue--1"));
  assert.equal(count("Hall"),2*(sections.at(-1)-sections[2])/read("stages").chunk_m);
  const rings=ids.get("Links");
  assert(rings.parts.has("Tube") && rings.parts.has("Ray"));
  near(rings.z,kit.arrival);
  assert(roots.some(r=>r.key.startsWith("Terminus-") && Math.abs(r.z-kit.terminal)<kit.joint));
  return {...stats,train:rail.cars,
    crossings:gates.length,walkers:count("Foot")/2,plates:count("Spine")};
}
if(import.meta.main) {
  console.log("Electric Rain",checkTokyo(readFileSync("assets/stages/tokyo.pack")));
  for(const [i,name] of streams.entries()) console.log(name,inspect(readFileSync(path(name)),i));
}
