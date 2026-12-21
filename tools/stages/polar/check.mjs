import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {scene} from "../scene.mjs";

const read=name=>JSON.parse(readFileSync("data/"+name+".json"));
const cfg=read("polar");
const {kit,arc,apron,sections,icefalls,tongues,range,rookery,fall,calve}=cfg;
const {polar:g,play}=read("hazards");
const {kerb}=read("stages").blockout;
const link=read("tether").link_m;
const [,entry,deep,climb,mouth]=sections;
const half=kit.road/2,angle=arc.degrees*Math.PI/180,R=(arc.end-arc.begin)/angle;
const cell=kit.road/apron.columns;
const near=(a,b,why="ice")=>assert(Math.abs(a-b)<kit.joint/8,why+" · "+a+" / "+b);

function ease(a,b,v) {
  const u=Math.max(0,Math.min(1,(v-a)/(b-a)));
  return u*u*(3-2*u);
}

// Invert the exported XZ sweep. End sections use their tangent, so
// length and height are both measured in the local running frame.
export function course([x,y,z]){
  const u=x+R,v=z-arc.begin,t=Math.max(0,Math.min(angle,Math.atan2(v,u)));
  const s=v<0?z:arc.begin+R*t+Math.max(0,v*Math.cos(angle)-u*Math.sin(angle));
  const h=kit.drop*(ease(entry,deep,s)-ease(climb,mouth,s));
  return [u*Math.cos(t)+v*Math.sin(t)-R,y-h,s];
}

function inspect(root,material,vertices) {
  if(root.key.startsWith("Snow-")) {
    for(;;) {
      const p=vertices.next().value;
      if(!p) break;
      const tri=[p,vertices.next().value,vertices.next().value];
      const bound=kerb*2;
      for(const v of tri) assert(Math.hypot(...v.map((x,i)=>x-p[i]))<=bound,
        "oversized airborne grain "+root.key);
    }
    return;
  }
  if(!root.key.startsWith("Sheet-")) {
    // Inspect actual submitted points in the playable corridor. Exclude
    // the moving cast, intentional contacts and below-surface water.
    if(!/^(Shell|Fold|Fallout|Eaves|Flute|Face|Ridge|Mantle|Island|Staff|Fly|Drift|Berg)-/.test(root.key)) return;
    for(const p of vertices) {
      const [x,h,s]=course(root.point(p));
      if(s<sections[0] || s>sections.at(-1) || h<=-kit.joint || h>2*link) continue;
      assert(Math.abs(x)>=half-kit.joint,root.key+" in the running lane at "+[x,h,s]);
    }
    return;
  }
  if(material!=="Firn" && material!=="Glaze") return;
  root.strips??=Array.from({length:apron.columns+1},()=>[Infinity,-Infinity]);
  root.area??=0;
  for(;;) {
    const p=vertices.next().value;
    if(!p) break;
    const tri=[p,vertices.next().value,vertices.next().value].map(v=>course(root.point(v)));
    if(tri.some(([x])=>Math.abs(x)>half+kit.joint)) continue;
    for(const [x,h,s] of tri) {
      const k=Math.round((x+half)/cell);
      near(h,0,root.key+" height");
      near(x+half,k*cell,root.key+" width");
      const row=root.strips[k];
      row[0]=Math.min(row[0],s);
      row[1]=Math.max(row[1],s);
    }
    const [a,b,c]=tri;
    const area=((b[0]-a[0])*(c[2]-a[2])-(b[2]-a[2])*(c[0]-a[0]))/2;
    assert(area>0,root.key+" winding");
    root.area+=area;
  }
}

function route(roots) {
  const sheets=roots.filter(n=>n.strips).sort((a,b)=>a.strips[0][0]-b.strips[0][0]);
  const jumps=g.crossings.filter(([kind])=>kind==="slot" || kind==="fracture");
  for(const sheet of sheets) {
    // Integrate with trapezoids. At a fissure each column ends at
    // a different station. Every other seam must match exactly.
    let area=0;
    for(let j=0;j<=apron.columns;j++) {
      const [a,b]=sheet.strips[j];
      area+=(b-a)*cell*(j===0 || j===apron.columns ? .5 : 1);
    }
    near(sheet.area/kit.road,area/kit.road,sheet.key+" hole or doubled face");
  }
  for(let j=0;j<=apron.columns;j++) {
    let at=kit.ground,index=0;
    for(const sheet of sheets) {
      const [a,b]=sheet.strips[j];
      if(a-at>kit.joint) {
        const [,s]=jumps[index++];
        const band=g.bandDepth/2;
        assert(at<s && s<a && a<=s+band+kit.joint && at>=s-band-kit.joint,"bad jump band");
      } else near(at,a,sheet.key+" seam");
      at=b;
    }
    near(at,kit.reach);
    assert.equal(index,jumps.length);
  }
}

export function checkPolar(bytes,gates=g.crossings) {
  const {stats,count,ids,roots}=scene(bytes,cfg,{tag:"Polar ",inspect,route},half,near);
  const slides=gates.filter(([k])=>k==="powder").length;
  for(const [name,n] of Object.entries({
    Gate:gates.length,Fjord:1,Shell:1,Face:tongues.fronts.length,Berg:tongues.drift.length,
    Ridge:range.curtains.length,Fold:icefalls.runs.length,Staff:apron.poles.length*2,Fly:apron.poles.length*2,
    Bird:rookery.birds.length,Bank:slides,Puff:slides*fall.plumes,Snow:slides*fall.plumes,Tumble:slides*fall.rollers,
    Tower:calve.pieces,Splinter:calve.pieces,Punch:calve.jets,Wall:calve.jets,Swash:1,Lace:1
  })) assert.equal(count(name),n,name);
  const mark=(root,x,h,s)=>{
    const [u,v,w]=course(root.point([0,0,0]));
    near(x,u,root.key);near(h,v,root.key);near(s,w,root.key);
  };
  for(const [i,[kind,s,x]] of gates.entries()) {
    const r=ids.get("Gate-"+i);
    mark(r,x,0,s);
    if(x) {
      const w=(kind==="powder"?g.fanSpan:g.bladeSpan)/2;
      const d=(kind==="powder"?g.fanDepth:g.bladeDepth)/2;
      assert(Math.max(-r.low[0],r.high[0])<=w+kit.joint && Math.max(-r.low[2],r.high[2])<=d+kit.joint,
        "ice outside contact "+i);
      assert(r.high[1]>g.underside && r.low[1]<=0);
    } else if(kind==="arch") {
      assert(r.low[1]>=g.underside-kit.joint && r.low[1]<g.underside+play.front/4 &&
        r.low[0]<-half && r.high[0]>half,"bad arch");
    } else if(kind==="fracture") {
      near(r.low[0],-half);near(r.high[0],half);near(r.high[1],0);
    } else {
      assert(r.low[1]<-link && r.high[1]<=apron.flank,"slot");
    }
  }
  for(const root of roots) {
    if(root.key.startsWith("Fly-")) {
      const [x]=course(root.point([0,0,0]));
      const r=Math.hypot(Math.max(-root.low[0],root.high[0]),Math.max(-root.low[2],root.high[2]));
      assert(Math.abs(x)-r>=half,"a full swing must clear the track");
    }
    if(root.key.startsWith("Snow-"))
      assert([...root.low,...root.high].every(v=>Math.abs(v)<fall.fan),"oversized snow spray");
    if(/^(Tower|Splinter)-/.test(root.key)) mark(root,calve.hinge[0],kit.water,calve.hinge[1]);
    if(/^(Punch|Wall|Swash)-/.test(root.key)) mark(root,calve.contact[0],kit.water,calve.contact[1]);
  }
  for(const [i,[x,y,yaw,size,walk]] of rookery.birds.entries()) {
    for(const group of ["Bird","Look","FootL","FootR","WingL","WingR"]) assert(ids.has(group+"-"+i));
    const [u,s,h]=rookery.ledge;
    const r=ids.get("Bird-"+i);
    mark(r,u+x,h,s+y);
    near(Math.abs(r.point([0,1,0])[1]-h),size*rookery.height);
    const travel=walk*rookery.steps*rookery.stride;
    assert(u+x+Math.abs(Math.sin(yaw*Math.PI/180))*travel+size*rookery.height<-kit.edge,"bird in lane");
  }
  return {...stats,gates:gates.length,gentoos:count("Bird"),towers:count("Tower")};
}

if(import.meta.main) console.log("Blue Passage",checkPolar(readFileSync(process.argv[2]??"assets/stages/polar.pack")));
