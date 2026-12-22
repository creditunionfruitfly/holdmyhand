import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {scene} from "../scene.mjs";

const read=name=>JSON.parse(readFileSync("data/"+name+".json"));
const cfg=read("flight");
const {kit,collar:[,orbit],shield:[entry]}=cfg;
const {suit,load,marker,outbound,encore}=read("formation");
const {skeleton,lab,collar}=read("orrery");
const {flight:{crossings,span,depth,underside}}=read("hazards");
const near=(u,v,why)=>assert(Math.abs(u-v)<kit.joint,why+" · "+u+" / "+v);

function at(root,x,m,y) {
  assert(root,"missing flight root");
  const p=root.point([0,0,0]);
  near(x,p[0],root.key);near(y,p[1],root.key);near(m,p[2],root.key);
}

// Check the surfaces submitted by the two backends. The authored
// collider includes the door, porthole and latch on the nearest face.
// Fabric above a suspended load only enters the far overhead volume.
function inspect(root,material,points) {
  const [part,i]=root.key.split("-");
  const moving=/^(Lift|Boot[LR]|Glove[LR]|Mask|Flake)$/.test(part);
  const [kind,m,lane]=moving ? crossings[i] : [];
  if (!moving) {
    let r2=Infinity;
    for(const v of points) {
      const [x,y]=root.point(v);
      r2=Math.min(r2,x*x+(y-kit.head)**2);
    }
    assert(r2>(marker.span/2)**2,"equipment inside the formation "+root.key);
    return;
  }
  for (const v of points) {
    const [x,y,z]=root.point(v);
    if (!lane) {
      if (Math.abs(x)>=marker.span/2-span/2) continue;
      if (kind==="tow"||kind==="boom") assert(y<=kit.low+kit.joint,"low wire above approach");
      else assert(y>=underside-kit.joint,"overhead intrusion");
    } else {
      if (kind==="drop" && y>kit.head+depth) continue;
      assert(Math.abs(x-lane)<=span/2+kit.joint,"overwide "+root.key);
      if (part==="Lift") assert(Math.abs(z-m)<=depth/2+kit.joint,"too deep "+root.key+" "+material);
    }
  }
}

export function checkFlight(bytes) {
  const {ids,count,stats}=scene(bytes,cfg,{tag:"Flight ",route(){},inspect});
  const bundles=[...outbound.chutes,...encore.chutes];
  const stars=[...outbound.groups,...encore.groups];
  const people=crossings.filter(([k])=>k==="flyer").length;
  const flakes=crossings.filter(([k])=>k==="vent"||k==="panel").length;
  const locks=collar.centres.length,cores=lab.drums.length,rails=skeleton.cross.length;
  const expected={
    Iris:1,Cradle:1,Bearing:locks,Collar:locks,Crown:locks,Frame:rails,Rail:rails,
    Service:skeleton.starts.length*2,Wing:skeleton.positions.length,Ear:rails*2,Drum:cores,Dish:cores,
    Compass:stars.length,Shuttle:bundles.length,Lift:crossings.length,
    BootL:people,BootR:people,GloveL:people,GloveR:people,Mask:people,Flake:flakes
  };
  for(const [tag,n] of Object.entries(expected)) assert.equal(count(tag),n,tag);
  assert.equal(Object.values(expected).reduce((a,b)=>a+b),stats.nodes);
  for(const [i,[kind,m,x]] of crossings.entries()) {
    const y=kind==="drop" ? load.level : kind==="flyer" ? suit.belt :
      x ? kit.head : (kind==="silk"||kind==="spar") ? underside : kit.low;
    const root=ids.get("Lift-"+i);
    at(root,x,m,y);
    if (!x) assert(root.low[0]<=-marker.span/2 && root.high[0]>=marker.span/2,kind);
    if (kind==="flyer") {
      for(const [socket,limb] of [["head","Mask"],["hip","Boot"],["shoulder","Glove"]]){
        const [u,v,w]=suit[socket];
        for(const sign of [-1,1]) {
          const tag=u ? limb+(sign<0?"L":"R") : limb;
          at(ids.get(tag+"-"+i),x+sign*u,m+v,y+w);
        }
      }
    }
    if(kind==="vent"||kind==="panel") at(ids.get("Flake-"+i),x,m,y);
  }
  for(const [tag,list] of [["Compass",stars],["Shuttle",bundles]]) {
    for(const [i,[x,m,y,...extra]] of list.entries()){
      const n=ids.get(tag+"-"+i);
      at(n,x,m,y);
      const p=n.point([0,0,1]);
      near(Math.hypot(p[0]-x,p[1]-y,p[2]-m),extra.at(-1),tag+" size");
      assert(m<orbit || m>entry);
    }
  }
  for(const [i,m] of collar.centres.entries())
    for(const part of ["Bearing","Crown","Collar"]) at(ids.get(part+"-"+i),0,m,kit.head);
  at(ids.get("Iris-0"),0,collar.opening,kit.head);
  for(const [tag,list] of [["Wing",skeleton.positions],["Drum",lab.drums]])
    for(const [i,[x,m,y]] of list.entries()) at(ids.get(tag+"-"+i),x,m,y+kit.head);
  for(const [i,[m,y]] of skeleton.cross.entries()) {
    at(ids.get("Rail-"+i),0,m,y+kit.head);
    at(ids.get("Frame-"+i),0,m,kit.head);
  }
  return {...stats,gates:crossings.length,flyers:people+suit.people*stars.length,locks};
}
if (import.meta.main) console.log("The Long Way Home",checkFlight(
  readFileSync(process.argv[2]??"assets/stages/flight.pack")));
