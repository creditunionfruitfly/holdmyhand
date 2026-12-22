import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {scene} from "../scene.mjs";

const read=id=>JSON.parse(readFileSync("data/"+id+".json"));
const config=read("australia");
const {kit,station,flora,motion}=config;
const {australia:a,girder,barrel}=read("hazards");
const {chunk_m,blockout}=read("stages");
const near=(x,y)=>assert(Math.abs(x-y)<kit.joint/2,"Ember Creek dimensions "+x+" / "+y);
const half=Math.fround(kit.road/2);

// Check the indexed surfaces. A buried or duplicated plane can have the
// same advertised draw bounds as an uninterrupted gravel strip.
function ground(root,material,positions) {
  const lane=root.key.startsWith("Gravel-");
  if(!lane && !root.key.startsWith("Plain-")) return;
  assert.equal(material,"Clay");
  const hand=root.key.startsWith("Plain--")?-1:1;
  let area=0,edge=false;
  for(;;) {
    const a=positions.next().value;
    if(!a) break;
    const b=positions.next().value,c=positions.next().value;
    for(const [x,y,z] of [a,b,c]) {
      if(lane) assert(Math.abs(x)<=half && y===0,"gravel rises outside the surveyed road");
      else assert(x*hand>=half,"shoulder overlaps road");
      assert(Math.abs(z)<=chunk_m/2,"overlapping chunk");
      if(Math.abs(x)===half) {assert.equal(Math.abs(y),0); edge=true;}
    }
    const twice=(b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2]);
    assert(twice>0,"folded gravel");
    area+=twice/2;
  }
  assert(edge,"missing edge");
  near(area,chunk_m*(lane?kit.road:kit.plain-half));
}

export function checkCreek(bytes,gates=a.crossings) {
  const format={tag:"Ember ",runway:"Gravel-",paving:"Clay",inspect:ground};
  const {ids,count,stats}=scene(bytes,config,format,half,near);
  assert.equal(count("Gate"),gates.length);
  assert.equal(count("Plain"),2*count("Gravel"));
  near(count("Gravel")*chunk_m,kit.reach-kit.ground);
  for(const [i,[type,z,x]] of gates.entries()) {
    const g=ids.get("Gate-"+i);
    near(g.z,z);
    near(g.x,x);
    const span=Math.max(Math.abs(g.low[2]),Math.abs(g.high[2]));
    if(type==="stone") {
      near(g.y,a.stoneRadius);
      for(let k=0;k<3;++k) {
        near(-g.low[k],g.y);
        near(g.high[k],g.y);
      }
      assert(g.parts.has("Gibber"));
    } else if(type==="fire") {
      near(g.y+g.low[1],0);
      for(const side of [-1,1]) {
        const outer=ids.get("Fire-"+i+"-"+side);
        assert(outer.parts.has("Wick") && g.parts.has("Wick"));
        near(outer.z,z);
        near(g.high[0]-g.low[0],a.flameSpan);
        near(Math.abs(outer.x)-outer.high[0],a.flameSpan);
        near(Math.abs(outer.x)+outer.high[0],motion.fireline);
      }
      assert(span<=a.bandDepth/2 && g.high[1]>a.underside);
    } else if(type==="mob") {
      assert(g.parts.has("Coat") && span<=a.mobDepth/2);
      assert(Math.max(-g.low[0],g.high[0])<=a.mobSpan/2);
    } else {
      assert(g.parts.has("Trunk") && Math.min(-g.low[0],g.high[0])>=blockout.trackWidth/2);
      near(g.y+g.low[1],type==="bough"?a.underside:0);
      if(type==="log") assert(g.high[1]<=barrel.small[1] && span<=a.bandDepth/2);
      else assert(type==="bough" && span<=girder.width/2);
    }
  }
  for(const [part,row] of [["Pump","pumps"],["Derrick","pumps"],["Cistern","tanks"],
      ["Sign","boards"],["Shed","sheds"],["Flywheel","engine"]]) assert.equal(count(part),station[row].length,part);
  for(const i of flora.trees.keys()) {
    const trunk=ids.get("Gum-"+i), leaves=ids.get("Crown-"+i);
    assert(trunk?.parts.has("Trunk") && leaves?.parts.has("Leaf"),"missing gum");
    for(const k of ["x","y","z"]) near(trunk[k],leaves[k]);
  }
  return {...stats,gates:gates.length,pumps:count("Pump"),trees:count("Gum"),lines:count("Fire")};
}

if(import.meta.main) console.log("Ember Creek",checkCreek(readFileSync("assets/stages/australia.pack")));
