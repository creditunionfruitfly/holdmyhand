import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {scene} from "../scene.mjs";

const read=id=>JSON.parse(readFileSync("data/"+id+".json"));
const config=read("miami");
const {kit,boat,flora}=config;
const {miami,barrel}=read("hazards");
const {chunk_m,blockout}=read("stages");
const near=(a,b)=>assert(Math.abs(a-b)<kit.joint/2,"Miami dimensions changed at "+a+" / "+b);

// The hotel paving meets the back of the limestone strip. Inspect the
// indexed vertices, since the overall bounds also fit two overlapping boxes.
function sidewalk(root,material,positions) {
  if(!root.key.startsWith("West-")) return;
  const edge=Math.fround(-kit.reef), seam=Math.fround(-kit.reef-2*kit.kerb);
  let low=Infinity,high=-Infinity;
  for(const [x] of positions) {
    low=Math.min(low,root.x+x);
    high=Math.max(high,root.x+x);
  }
  if(material==="Pavers") {
    assert(high<=seam,"sidewalk overlaps the curb on "+root.key);
    assert.equal(high,seam,"gap behind the curb on "+root.key);
  } else {
    assert.equal(material,"Lime");
    assert.equal(low,seam,"misplaced curb seam on "+root.key);
    assert.equal(high,edge,"misplaced curb face on "+root.key);
  }
}

export function checkMiami(bytes,gates=miami.crossings) {
  const format={tag:"Tide ",runway:"Beachwalk-",paving:"Pavers",inspect:sidewalk};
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
  // Open hotel counters sit inside real recesses. The side of every
  // counter faces the running path and the stock sits above the stone.
  for(const [i,back] of kit.setback.entries()) {
    const hotel=ids.get("Hotel-"+i);
    near(hotel.x,-kit.front-back);
    assert(hotel.parts.has("Lamp") && hotel.parts.has("Glass"));
    for(const q of [-2,-1,1,2]) {
      const stand=ids.get("Counter-"+i+"-"+q);
      assert(stand?.parts.has("Lamp") && stand.parts.has("Glass"),"display missing");
      near(stand.x,hotel.x);
      near(stand.z,hotel.z+q*kit.storey);
      assert(stand.low[1]>=config.frontage.counter && stand.high[1]<kit.canopy);
      // The espresso handles project beyond the wall line, over the two-lip stone top.
      assert(stand.low[2]>=-config.frontage.depth && stand.high[2]<=2*kit.kerb);
    }
  }
  assert.equal(count("Counter"),kit.hotels.length*4);
  assert.equal(count("Cabana"),config.cabana.stations.length);
  for(const [i,[x,z]] of config.cabana.stations.entries()) {
    const shade=ids.get("Cabana-"+i);
    assert(shade?.parts.has("Canvas") && shade.parts.has("Metal"),"beach furniture missing");
    near(shade.x,x);
    near(shade.z,z);
    assert(shade.x-config.cabana.radius>kit.reef && shade.z-shade.low[2]<kit.channel);
    assert(shade.high[1]>config.cabana.rise && shade.low[1]<=0);
  }
  assert(count("Oats")>0);
  assert.equal(count("Bark"),flora.trees.length);
  assert.equal(count("Crown"),flora.trees.length);
  assert.equal(count("Rescue"),kit.towers.length);
  assert.equal(count("Flag"),kit.towers.length);
  for(const [k,[x,z]] of kit.towers.entries()){
    const station=ids.get("Rescue-"+k);
    const plate=ids.get("Post-"+k);
    assert(plate?.parts.has("Lamp") && plate.parts.has("Metal"),"number missing");
    near(plate.x,x);
    near(plate.z,z);
    near(x,station.x);
    near(z,station.z);
    assert(station.parts.has("Timber") && station.parts.has("Glass"));
    assert(station.high[1]>kit.towerDeck && ids.get("Flag-"+k).y>kit.towerDeck);
  }
  near(ids.get("SunGate").z,kit.arch);
  const {pier,sailing,look}=config;
  assert.equal(count("Landing"),pier.bays);
  const bay=chunk_m/2;
  for(let i=0;i<pier.bays;++i){
    const landing=ids.get("Landing-"+i);
    near(landing.z,pier.approach+(i+.5)*bay);
    assert(landing.z>kit.arch && landing.x+landing.low[0]>=kit.reef-kit.joint);
    assert(landing.parts.has("Timber") && landing.high[1]>=pier.rail);
  }
  assert.equal(count("Lookout"),pier.sunshades.length);
  for(const [i] of pier.sunshades.entries()){
    const shade=ids.get("Lookout-"+i);
    assert(shade.parts.has("Canvas") && shade.parts.has("Timber") && shade.high[1]>kit.canopy);
    for (const [bank,z] of pier.palms)
      if(bank) assert(Math.abs(z-shade.z)>=bay,"palm inside a shade sail");
  }
  assert.equal(count("Vista"),pier.stacks.length);
  const bridge=ids.get("SkyBridge");
  assert(bridge?.low[1]>kit.towerDeck && bridge.parts.has("Glass"),"missing elevated crossing");
  assert.equal(count("Reef"),sailing.anchorage.length,"incomplete sailing fleet");
  for(const [i,[x,z]] of sailing.anchorage.entries()){
    const boat=ids.get("Reef-"+i);
    near(boat.x,x);
    near(boat.z,z);
    near(boat.y,look.waterLine);
    near(boat.high[1],sailing.mast);
    assert(boat.low[1]<0 && x>kit.ocean+config.boat.length);
    assert(boat.parts.has("Canvas") && boat.parts.has("Metal") && boat.parts.has("Glass"));
    for(const [x1,z1] of sailing.anchorage.slice(i+1))
      assert(Math.hypot(x1-x,z1-z)>config.boat.length,"overlapping keels");
  }
  const chunks=Math.ceil((kit.reach-kit.ground)/chunk_m);
  assert.equal(count("Beachwalk"),chunks);
  assert.equal(count("West"),chunks);
  for(let i=0;i<chunks;i++) {
    const side=ids.get("West-"+i);
    assert(side?.parts.has("Pavers") && side.parts.has("Lime"),"missing sidewalk or curb");
    near(side.z,ids.get("Beachwalk-"+i).z);
  }
  return {...stats,boats,sails:count("Reef"),lookouts:count("Lookout"),counters:count("Counter"),canopies:count("Cabana"),towers:count("Rescue"),crossings:gates.length};
}
if(import.meta.main) console.log("Riptide Radio",checkMiami(readFileSync("assets/stages/miami.pack")));
