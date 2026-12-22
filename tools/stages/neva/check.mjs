import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {scene} from "../scene.mjs";

const read=key=>JSON.parse(readFileSync("data/"+key+".json"));
const cfg=read("neva");
const {kit,pier,bridge,sections,lion,quay,harbour,audience,action,strike,surge,props}=cfg;
const {neva:g}=read("hazards");
const [enter,stairs,landing,tangent]=sections;
const half=kit.road/2,turn=kit.bend*Math.PI/180,R=(tangent-landing)/turn;
const near=(a,b,why="Neva")=>assert(Math.abs(a-b)<kit.joint/8,why+" · "+a+" / "+b);
const floor=s=>{
  const t=Math.min(1,Math.max(0,(s-stairs)/(landing-stairs)));
  return kit.landing*t*t*(3-2*t);
};

// Unbend each indexed position. The top of each wet cassette must
// meet the adjacent pair of edges at constant road width, even where
// the tessellation changes on the stair approach and at the tangent.
export function course([x,h,z]) {
  const a=Math.min(turn,Math.max(0,Math.atan2(z-landing,R+x)));
  const after=a===turn ? (z-landing)*Math.cos(a)-(R+x)*Math.sin(a) : 0;
  const s=z<=landing?z:landing+R*a+after;
  return [(R+x)*Math.cos(a)+(z-landing)*Math.sin(a)-R,h-floor(s),s];
}

function inspect(root,material,vertices) {
  const deck=/^Deck-/.test(root.key);
  const approach=/^Promenade-/.test(root.key);
  const curve=/^Curve-/.test(root.key);
  if(!(approach || curve || deck || root.key==="Descent-0")) return;
  if(material!==((curve||deck)?"Oak":"Flags")) return;
  const left=approach?-kit.edge+pier.cap+pier.slab/4:-half;
  const right=approach?half+pier.wing:half;
  const edges=[[],[]];
  let area=0;
  for(;;) {
    const p=vertices.next().value;
    if(!p) break;
    const tri=[p,vertices.next().value,vertices.next().value];
    if(deck && tri.some(v=>v[1]<-kit.joint)) continue;
    const [a,b,c]=tri.map(v=>course(root.point(v)));
    for(const [x,h,s] of [a,b,c]) {
      near(h,0,root.key);
      const side=Number(x>0);
      near(x,side?right:left,root.key);
      edges[side].push(s);
    }
    const twice=(b[0]-a[0])*(c[2]-a[2])-(b[2]-a[2])*(c[0]-a[0]);
    assert(twice>0,"reversed paving · "+root.key);
    area+=twice/2;
  }
  const [a,b]=[Math.min(...edges[0]),Math.max(...edges[0])];
  near(a,Math.min(...edges[1]));
  near(b,Math.max(...edges[1]));
  near(area/(right-left),b-a,"overlaid or missing top · "+root.key);
  assert(!root.lane,"duplicate lane");
  root.lane=[a,b];
}

function route(roots) {
  const slabs=roots.filter(n=>/^(Promenade|Descent|Curve|Deck)-/.test(n.key));
  const lane=slabs.map(n=>n.lane).sort(([a],[b])=>a-b);
  assert(lane.length && lane.every(Boolean));
  near(lane[0][0],kit.ground);
  near(lane.at(-1)[1],pier.runout);
  assert(kit.ground<enter && pier.runout>sections.at(-1));
  for(let i=1;i<lane.length;i++) near(lane[i-1][1],lane[i][0],"seam "+i);
}

export function checkNeva(bytes,gates=g.crossings) {
  const {count,ids,stats}=scene(bytes,cfg,{tag:"Neva ",inspect,route},half,near);
  for(const [key,n] of Object.entries({
    Gate:gates.length,Lamp:quay.lights.length+quay.second.length,Tree:quay.trees.length,
    Leaf:2,Span:4,Guardian:2,Paw:2,Camera:2,Rostrum:2,Portico:cfg.city.columns*2,
    Watcher:audience.poses.length,Glance:audience.poses.length,Phone:audience.poses.length,
    Launch:harbour.skiffs.length,Asteroid:1,Tail:1,Jet:surge.plumes,Burst:surge.plumes,
    Water:1,Wash:1,Dimple:1,Comb:2,Spray:2
  })) assert.equal(count(key),n,key);
  for(const [i,[kind,s,x]] of gates.entries()) {
    const mark=ids.get("Gate-"+i);
    const [u,h,d]=course(mark.point([0,0,0]));
    near(d,s,kind);
    near(u,kind==="ball"?lion.seat:x,kind);
    near(h,kind==="ball"?lion.stand+lion.plinth+lion.ball:kind==="hinge"?props.sole:0,kind);
    if(kind==="ball") {
      assert(mark.parts.has("Copper"));
      for(let a=0;a<3;a++) {near(mark.high[a],lion.ball); near(-mark.low[a],lion.ball);}
    }
    if(kind==="tripod") {
      near(mark.high[0]*2,g.tripodSpan);
      near(-mark.low[2]*2,g.tripodDepth);
      const camera=ids.get("Camera-"+i);
      for(const part of ["Glass","Metal","Pane"]) assert(camera.parts.has(part),camera.key+" "+part);
      assert(camera.low[0]>=mark.low[0] && camera.high[0]<=mark.high[0],"finder outside the tripod");
    }
    if(kind==="bitts" || kind==="casework" || kind==="fenders") {
      const f=kind==="fenders";
      for(const extent of [mark.high[0],-mark.low[0]]) near(extent,(f?g.tripodSpan:g.chestSpan)/2,kind);
      for(const extent of [mark.high[2],-mark.low[2]]) near(extent,(f?g.tripodDepth:g.chestDepth)/2,kind);
    }
    if(kind==="canopy" || kind==="banner") assert(mark.low[0]<-half && mark.high[0]>half);
    if(kind==="hinge") {
      near(d,action.crest);
      assert(ids.has("Deck-"+action.crest) && ids.has("Deck-"+(action.crest-pier.raft)));
    }
  }
  const leaves=[0,1].map(i=>ids.get("Leaf-"+i));
  const tips=leaves.map(l=>l.point([bridge.opening/2,0,0]));
  near(Math.hypot(leaves[0].x-leaves[1].x,leaves[0].z-leaves[1].z),bridge.opening);
  near(tips[0][1],bridge.elevation+Math.sin(bridge.openingAngle*Math.PI/180)*bridge.opening/2);
  near(tips[1][1],tips[0][1]);
  assert(tips[0][0]>tips[1][0]);
  for(const [k,[,x,s]] of audience.poses.entries()) {
    for(const tag of ["Watcher","Phone","Glance"]) {
      const head=ids.get(tag+"-"+k);
      near(head.x,x); near(head.z,s);
    }
  }
  for(const [k,[x,z,,scale]] of harbour.skiffs.entries()) {
    const n=ids.get("Launch-"+k);
    near(n.x,x); near(n.z,z); near(n.y,kit.water);
    assert(Math.hypot(x-strike.x,z-strike.y)>surge.collar*2+harbour.motor[0]*scale/2);
  }
  // Keep the flight axis over open water. The launched tail follows
  // the rock, and its tip is allowed past the bridge only above it.
  const [lateral,forward,height]=strike.drift;
  assert(lateral<0 && height>strike.radius && forward>0);
  const delta=bridge.centre+Math.tan(bridge.skew*Math.PI/180)*(strike.x+lateral+bridge.length/2)-
              bridge.width/(2*Math.cos(bridge.skew*Math.PI/180));
  assert(strike.y+forward+strike.radius<delta,"flight crosses Palace Bridge");
  for(const tag of ["Asteroid","Tail","Wash","Jet","Burst"]) {
    const obj=ids.get(tag+"-0");
    near(obj.x,strike.x); near(obj.z,strike.y);
    near(obj.y,kit.water+(tag==="Asteroid"||tag==="Tail"?strike.radius:0));
  }
  const water=ids.get("Water-0"),bank=ids.get("Skyline-0"),wall=ids.get("Parapet-"+landing);
  near(water.y,kit.water);
  near(bank.y+bank.high[1],kit.water+cfg.city.needle[2],"spire height");
  // The near return wall is on the city side. Cover the entire far
  // silhouette behind the leaves, including the Little Neva shore.
  assert(wall.low[0]>half+pier.rim && wall.parts.has("Metal") && wall.parts.has("Oak"),
         "quay fitting crosses the deck");
  for(const edge of [bank,ids.get("Landing-0")]) {
    assert(water.x+water.low[0]<edge.x+edge.low[0],"western river edge visible");
    assert(water.z-water.low[2]>edge.z-edge.low[2],"northern river edge visible");
  }
  return {...stats,gates:gates.length,watchers:count("Watcher"),boats:count("Launch")};
}

if(import.meta.main) console.log("White Night",checkNeva(readFileSync("assets/stages/neva.pack")));
