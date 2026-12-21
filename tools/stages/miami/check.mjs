import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {scene} from "../scene.mjs";

const read=id=>JSON.parse(readFileSync("data/"+id+".json"));
const config=read("miami");
const {kit,boat,flora}=config;
const {miami,barrel}=read("hazards");
const {chunk_m,blockout}=read("stages");
const near=(a,b)=>assert(Math.abs(a-b)<kit.joint/2,"Miami dimensions changed at "+a+" / "+b);

export function checkMiami(bytes,gates=miami.crossings) {
  const format={tag:"Tide ",runway:"Beachwalk-",paving:"Pavers"};
  const {count,ids,stats}=scene(bytes,config,format,kit.promenade/2,near);
  assert.equal(count("Gate"),gates.length);
  let boats=0;
  for (const [i,[kind,z,x]] of gates.entries()) {
    const g=ids.get("Gate-"+i);
    near(g.z,z);
    near(g.x,x);
    near(g.y,kind==="banner"?miami.underside:0);
    assert(g.low[1]>=-kit.joint);
    if (x) {
      const d=kind==="cooler"?miami.chestDepth:miami.parasolDepth;
      assert(g.parts.has(kind==="cooler"?"Leather":"Canvas"));
      assert(Math.max(g.high[0],-g.low[0])<=Math.abs(x)+kit.joint);
      assert(Math.max(g.high[2],-g.low[2])<=d/2+kit.joint);
      continue;
    }
    assert(Math.min(-g.low[0],g.high[0])>=blockout.trackWidth/2-kit.joint);
    if(kind==="banner") {
      near(g.low[1],0);
      assert(g.parts.has("Canvas"));
    } else {
      assert(g.high[1]<=barrel.small[1],"Jump exceeds the recorded clearance");
      assert(Math.max(g.high[2],-g.low[2])<=miami.bandDepth/2+kit.joint);
    }
    if(kind==="breaker") {
      const boatNode=ids.get("Boat-"+boats),wake=ids.get("Spray-"+boats++);
      near(boatNode.z,z-boat.runup);
      near(boatNode.x,boat.abscissa);
      near(wake.z,boatNode.z);
      near(wake.x,boatNode.x);
      assert(boatNode.parts.has("Glass") && wake.parts.has("Foam"));
      assert(boatNode.low[0]+boatNode.x>kit.reef && boatNode.z-boatNode.high[2]>kit.channel);
      assert(boatNode.high[2]-boatNode.low[2]>boat.length);
    }
  }
  assert.equal(count("Boat"),boats);
  assert.equal(count("Spray"),boats);
  assert.equal(count("Hotel"),kit.hotels.length);
  assert.equal(count("Bark"),flora.trees.length);
  assert.equal(count("Crown"),flora.trees.length);
  assert.equal(count("Rescue"),kit.towers.length);
  assert.equal(count("Flag"),kit.towers.length);
  for(const [k,[x,z]] of kit.towers.entries()){
    const station=ids.get("Rescue-"+k);
    near(x,station.x);
    near(z,station.z);
    assert(station.parts.has("Timber") && station.parts.has("Glass"));
    assert(station.high[1]>kit.towerDeck && ids.get("Flag-"+k).y>kit.towerDeck);
  }
  near(ids.get("SunGate").z,kit.arch);
  assert.equal(count("Beachwalk"),Math.ceil((kit.reach-kit.ground)/chunk_m));
  return {...stats,boats,towers:count("Rescue"),crossings:gates.length};
}
if(import.meta.main) console.log("Riptide Radio",checkMiami(readFileSync("assets/stages/miami.pack")));
