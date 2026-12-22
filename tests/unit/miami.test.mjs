import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import test from "node:test";
import {checkMiami} from "../../tools/stages/miami/check.mjs";

const stage=readFileSync("assets/stages/miami.pack");
const {miami}=JSON.parse(readFileSync("data/hazards.json"));
test("Riptide Radio reads back both boats, the lifeguard decks and ten gates",()=>{
  const {crossings,towers,boats,sails,lookouts}=checkMiami(stage);
  const {pier,sailing}=JSON.parse(readFileSync("data/miami.json"));
  assert.equal(lookouts,pier.sunshades.length);
  assert.equal(sails,sailing.anchorage.length);
  assert.equal(crossings,miami.crossings.length);
  assert.equal(boats,miami.crossings.filter(([k])=>k==="breaker").length);
  assert(towers>boats);
});
test("reject an offset gate, damaged hull or incomplete material",()=>{
  const gates=structuredClone(miami.crossings);
  gates.at(-1)[1]-=miami.bandDepth;
  assert.throws(()=>checkMiami(stage,gates),/dimensions/);
  const broken=Buffer.from(stage);
  const bow=broken.indexOf("Boat-0");
  assert(bow>0);
  broken[bow]^=1;
  assert.throws(()=>checkMiami(broken));
  assert.throws(()=>checkMiami(stage.subarray(0,-1)),/truncated/);
});

test("read back the lobby counters, shade pairs and distinct lookout plates",()=>{
  const {kit,cabana}=JSON.parse(readFileSync("data/miami.json"));
  const {counters,canopies}=checkMiami(stage);
  assert.equal(counters,4*kit.hotels.length);
  assert.equal(canopies,cabana.stations.length);
  for(const [name,problem] of [["Counter-0--1",/display/],["Cabana-1",/furniture|Expected/],["Post-2",/number/],
    ["SkyBridge",/elevated/],["Reef-4",/sailing/]]) {
    const copy=Buffer.from(stage);
    // A suffix alone also matches LinePost-2. Locate the full node name.
    const key=Buffer.alloc(4+name.length);
    key.writeUInt32LE(name.length);
    key.write(name,4);
    const at=copy.indexOf(key);
    assert(at>0);
    copy[at+4]^=1;
    assert.throws(()=>checkMiami(copy),problem);
  }
});

test("the hotel paving cannot extend into the limestone curb",()=>{
  const {kit}=JSON.parse(readFileSync("data/miami.json"));
  const {chunk_m}=JSON.parse(readFileSync("data/stages.json"));
  // Move the up-facing edge back to the old overlapping position. Leave
  // the draw bounds intact so this exercises the actual indexed mesh.
  const copy=Buffer.from(stage);
  for(const end of [-1,1]) {
    const point=[-kit.reef-2*kit.kerb,kit.kerb,end*chunk_m/2,0,1,0];
    const key=Buffer.alloc(point.length*4);
    point.forEach((v,i)=>key.writeFloatLE(v,i*4));
    const at=copy.indexOf(key);
    assert(at>=0);
    copy.writeFloatLE(-kit.reef,at);
  }
  assert.throws(()=>checkMiami(copy),/sidewalk overlaps the curb/);
});
