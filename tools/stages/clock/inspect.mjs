// Check the authored spans after the Blender to glTF axis conversion.
import {NodeIO} from "@gltf-transform/core";
import {ALL_EXTENSIONS} from "@gltf-transform/extensions";
import {readFileSync} from "node:fs";
import assert from "node:assert/strict";

const read = file=>JSON.parse(readFileSync("data/"+file+".json"));
const {temple} = read("hazards");
const {chunk_m:chunk} = read("stages");
const {join,finish} = read("world");
const {joint} = read("temple").kit;
const edge = read("gi").quay.settsWidth/2;
const doc = await new NodeIO().registerExtensions(ALL_EXTENSIONS).read("out/stages/clock/temple.glb");
const deck = [];
const near = (x,y)=>assert(Math.abs(x-y)<joint/2,`${x} differs from ${y}`);
for (const node of doc.getRoot().listNodes()) {
  assert(!node.getParentNode() && node.getScale().every(v=>v>0));
  const [x,y,z] = node.getTranslation();
  if (node.getName().startsWith("Canal-")) near(y,read("paris").set.water);
  if (!node.getName().startsWith("Path-")) continue;
  const parts = node.getMesh().listPrimitives();
  const get = name=>parts.find(p=>p.getMaterial().getName()==="Clock "+name).getAttribute("POSITION");
  const bed = get("Dolmen");
  near(x+bed.getMin([])[0],-edge);
  near(x+bed.getMax([])[0],edge);
  near(y+get("Steps").getMax([])[1],0);
  deck.push([-z-bed.getMax([])[2],-z-bed.getMin([])[2]]);
}
deck.sort(([a],[b])=>a-b);
assert(deck[0][0]<=join[0]*chunk && deck.at(-1)[1]>=finish*chunk);
const holes = temple.crossings.filter(([k])=>k==="floor");
let index=0;
for (const [i,[a,end]] of deck.entries()) {
  assert(end>a);
  if (!i) continue;
  const past = deck[i-1][1];
  if (Math.abs(a-past)<joint/2) continue;
  near(a-past,temple.breakDepth);
  near((past+a)/2,holes[index++][1]);
}
assert.equal(index,holes.length);
console.log("Checked",deck.length,"spans with",index,"collapsing joints");

const {mechanism} = read("temple");
const nodes = new Map(doc.getRoot().listNodes().map(n=>[n.getName(),n]));
for (const [i,[type,at,x]] of temple.crossings.entries()) {
  const y = {blade:temple.swingTop,floor:0,boulder:temple.stoneRadius,darts:temple.volleyY}[type];
  const copies = type==="darts"?mechanism.flights:1;
  for (let j=0;j<copies;j++) {
    const part = nodes.get("Gate-"+i+(copies===1?"":"-"+j));
    assert(part,"Missing mechanism "+i);
    part.getTranslation().forEach((v,k)=>near(v,[x,y,-at][k]));
    const bottoms = part.getMesh().listPrimitives().map(p=>p.getAttribute("POSITION").getMin([])[1]);
    if (type==="blade") near(y+Math.min(...bottoms),temple.bladeLow);
    if (type==="boulder") assert(Math.abs(y+Math.min(...bottoms))<=mechanism.dartRadius);
  }
}
console.log("Verified the anchors and clearance geometry of",temple.crossings.length,"gates");
