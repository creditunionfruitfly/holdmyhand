import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import test from "node:test";
import {checkMiami} from "../../tools/stages/miami/check.mjs";

const stage=readFileSync("assets/stages/miami.pack");
const {miami}=JSON.parse(readFileSync("data/hazards.json"));
test("Riptide Radio reads back both boats, the lifeguard decks and ten gates",()=>{
  const {crossings,towers,boats}=checkMiami(stage);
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
