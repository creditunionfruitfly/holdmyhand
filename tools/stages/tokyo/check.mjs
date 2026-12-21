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

export function checkMarket({count,ids}) {
  const {late,pavement,utilities}=config;
  const bay=2*late.inside;
  let total=0,kerbs=0;
  for(const [row,side] of [-1,1].entries()) {
    const street=late.street[row];
    assert.equal(street.length*bay,sections[2]-kit.ground);
    assert.equal(street.length,pavement.parking[row].length);
    assert.equal(new Set(street).size,late.units.length);
    for(const [i,k] of street.entries()) {
      const [slot]=late.units[k];
      const id=ids.get(`Unit-${slot}-${side}-${i}`);
      const at=kit.ground+i*bay;
      near(id.z,at+bay/2);
      near(id.x,side*(side<0 || at<sections[1]-bay*2 ? kit.front : kit.far));
      assert(Math.abs(id.x)-id.high[2]>kit.walk);
      assert(Math.max(-id.low[0],id.high[0])<=bay/2);
      assert(id.high[1]>kit.awning && id.low[2]<=-late.inside);
      if(slot==="Noodles" || slot==="Roast") assert(id.parts.has("Cedar"));
      for(const part of ["Screen","Metal","Office","Ray","Tube"]) assert(id.parts.has(part),slot+" lacks "+part);
      ++total;
      if(pavement.parking[row][i]!=="gap") ++kerbs;
    }
  }
  assert.equal(count("Unit"),total);
  assert.equal(count("Kerb"),kerbs);
  for(const label of ["Wire","Iron","Guide"]) assert.equal(count(label),total/2);
  for(const r of ids.values()) {
    if(!r.key.startsWith("Iron-")) continue;
    near(Math.abs(r.x),utilities.line);
    assert(Math.abs(r.x)+r.low[0]>half,"raised cover in running lane");
    assert(Math.abs(r.x)+r.high[0]<kit.walk-kit.curb*6-kit.curb/2,"covered marking");
  }
  for(const [i,[type]] of tokyo.crossings.entries()) {
    if(type!=="arcade" && type!=="vend") continue;
    const id=ids.get("Gate-"+i);
    for(const [axis,d] of [[0,tokyo.caseSpan],[2,tokyo.caseDepth]]) {
      near(id.high[axis],d/2);
      near(id.low[axis],-d/2);
    }
    near(id.low[1],0);
  }
  const {station,passengers}=config;
  assert.equal(count("Station"),station.run.length);
  assert.equal(count("Arcade"),station.platform.flat().length);
  assert.equal(count("Entry"),2*station.hold.length);
  const waiting=count("Stand")+count("Queue");
  assert.equal(waiting,passengers.stand.length+passengers.other.length);
  for(const [side,line] of [[-1,passengers.stand],[1,passengers.other]]) {
    for(const [i,[k,y,x]] of line.entries()){
      const node=ids.get(i ? `Stand-${side}-${i}` : "Queue-"+side);
      near(node.x,side*x);
      near(node.z,y);
      assert(node.parts.has("Jacket"));
      assert(y>sections[2] && y<sections[3]);
      assert(x>tokyo.crowdSpan*(config.motion.walkers+2));
      assert(passengers.samples[k]);
    }
  }
  return {stores:total,props:kerbs,waiting};
}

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
  const market=checkMarket({count,ids});
  return {...stats,...market,train:rail.cars,
    crossings:gates.length,walkers:count("Foot")/2,plates:count("Spine")};
}
if(import.meta.main) {
  console.log("Electric Rain",checkTokyo(readFileSync("assets/stages/tokyo.pack")));
  for(const [i,name] of streams.entries()) console.log(name,inspect(readFileSync(path(name)),i));
}
