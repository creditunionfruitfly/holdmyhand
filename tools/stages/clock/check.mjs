import assert from "node:assert/strict";
import {readFileSync} from "node:fs";

const read = file=>JSON.parse(readFileSync("data/"+file+".json"));
const {squares,palette,mean,mechanism,kit,garden} = read("temple");
const {temple} = read("hazards");
const {settsWidth} = read("gi").quay;
const {chunk_m:chunk} = read("stages");
const {join,finish} = read("world");
const near = (a,b)=>assert(Math.abs(a-b)<kit.joint/2,"Temple dimensions changed");

export function checkTemple(data, events=temple.crossings) {
  assert.equal(data.toString("ascii",0,8),"SCENE001","fetch the temple pack with Git LFS");
  let pos=8;
  function take(n) {
    assert(n>=0 && pos+n<=data.length,"truncated stage");
    pos+=n;
    return pos-n;
  }
  const int = ()=>data.readInt32LE(take(4));
  const name = ()=>data.toString("utf8",take(int()),pos);
  const f = i=>data.readFloatLE(i);
  const [nodes,draws,surfaces,images,v,i] = Array.from({length:6},int);
  assert([nodes,draws,surfaces,images,v,i].every(n=>n>0));
  const gates = new Map(), points=[], seen = new Set();
  for(const [j,[kind,z,x]] of events.entries()) {
    const y={boulder:temple.stoneRadius,blade:temple.swingTop,floor:0,darts:temple.volleyY}[kind];
    const n=kind==="darts"?mechanism.flights:1;
    for(let k=0;k<n;k++) gates.set("Gate-"+j+(n===1?"":"-"+k),[x,y,-z]);
  }
  for(let j=0;j<nodes;j++){
    const key = name();
    assert(!seen.has(key) && int()===-1,"duplicate node or non-root transform");
    seen.add(key);
    const at=take(64);
    const p=[12,13,14].map(k=>f(at+4*k));
    if(key.startsWith("Gate-")){
      assert(gates.has(key),"extra moving node");
      gates.get(key).forEach((x,i)=>near(p[i],x));
      gates.delete(key);
    }
    points.push({key,p});
  }
  assert.equal(gates.size,0,"missing mechanism");
  const table=take(40*draws), usage=new Set(), labels=[], maps=[];
  for (let j=0;j<surfaces;j++) {
    const key=name();
    assert(key.startsWith("Clock ") && !labels.includes(key));
    labels.push(key);
    const [id,,gain] = palette[key.slice(6)];
    const at=take(64);
    assert.equal(f(at+40),0,"cutout on a solid surface");
    if(gain) assert(f(at+16)>0,key+" should emit");
    for (const [k,layer] of ["colour","normal","arm"].entries()) {
      const image=data.readInt32LE(at+44+k*4);
      if(!id){ assert(image<0); continue; }
      assert(image>=0 && image<images);
      const expected=id+"-"+layer;
      if (maps[image]) assert.equal(maps[image],expected);
      maps[image]=expected;
      usage.add(image);
    }
  }
  const road=[],falls=new Set();
  const [across,steps]=garden.sprayMesh;
  const drop=garden.drop-read("paris").set.water;
  assert(drop*(1+garden.split)/(4*steps*steps)<kit.joint,"visible chord across the lip");
  for(let j=0;j<draws;j++) {
    const off=table+40*j;
    const [node,mat,first,count]=[0,1,2,3].map(k=>data.readUInt32LE(off+4*k));
    assert(node<nodes && mat<surfaces && count && !(count%3) && first+count<=i,"invalid draw");
    const {key,p}=points[node];
    if(labels[mat]==="Clock Spill"){
      assert(key.startsWith("Fall-") || key.startsWith("Behind-"));
      assert.equal(count,6*across*steps*garden.springs*(1+garden.trickle),"missing rivulet");
      near(f(off+20),0);
      near(f(off+32),drop);
      falls.add(key);
    }
    if(key.startsWith("Path-") && labels[mat]==="Clock Copper"){
      near(f(off+20),-kit.step/2);
      near(f(off+32),kit.rail[2]);
    }
    if(key.startsWith("Path-") && labels[mat]==="Clock Dolmen"){
      near(f(off+16),-settsWidth/2);
      near(f(off+28),settsWidth/2);
      road.push([-p[2]-f(off+36),-p[2]-f(off+24)]);
    }
  }
  const curtains=[...seen].filter(k=>k.startsWith("Fall-") || k.startsWith("Behind-"));
  assert(curtains.length>2*garden.banks && curtains.every(k=>falls.has(k)),"no spillway");
  road.sort(([a],[b])=>a-b);
  assert(road.length && road[0][0]<=join[0]*chunk && road.at(-1)[1]>=finish*chunk);
  const breaks=events.filter(([type])=>type==="floor");
  let hole=0;
  for(let k=1;k<road.length;k++){
    const a=road[k-1][1], b=road[k][0];
    if(Math.abs(b-a)<kit.joint/2) continue;
    near(b-a,temple.breakDepth);
    near((a+b)/2,breaks[hole++][1]);
  }
  assert.equal(hole,breaks.length);
  take(v*64+i*4);
  assert.equal(usage.size,images);
  for(let j=0;j<images;j++){
    const key=name();
    assert.equal(key,maps[j]);
    const id=key.split("-")[0];
    const side=squares[id][0];
    assert(mean[id].every(n=>n>=0 && n<=1));
    assert.deepEqual([int(),int(),int(),int()],[side,side,key.endsWith("-colour")?4:3,1+Math.log2(side)]);
    for(let w=side;w>=1;w/=2) take(Math.ceil(w/4)**2*16);
  }
  assert.equal(pos,data.length);
  return {nodes,draws,surfaces,images,falls:falls.size,crossings:events.length,breaks:hole};
}

if(import.meta.main) console.log("Cursed Temple",checkTemple(readFileSync("assets/stages/temple.pack")));
