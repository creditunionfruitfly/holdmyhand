import assert from "node:assert/strict";
import {readFileSync} from "node:fs";

const read = id=>JSON.parse(readFileSync("data/"+id+".json"));
const {kit,rail,fish,squares,palette,mean,sections} = read("tokyo");
const {tokyo} = read("hazards");
const half=read("gi").quay.settsWidth/2;
const near=(x,y)=>assert(Math.abs(x-y)<kit.joint/2,"Electric Rain dimensions changed at "+x+" / "+y);

// Validate the player bytes themselves. No Blender or loose GLB in CI.
export function checkTokyo(bytes,gates=tokyo.crossings) {
  assert.equal(bytes.toString("ascii",0,8),"SCENE001","fetch the Electric Rain with Git LFS");
  let p=8;
  function skip(n){
    assert(n>=0 && p+n<=bytes.length,"truncated Electric Rain scene");
    p+=n;
    return p-n;
  }
  const word=()=>bytes.readInt32LE(skip(4));
  const name=()=>bytes.toString("utf8",skip(word()),p);
  const value=(p,k=0)=>bytes.readFloatLE(p+4*k);
  const [nodes,draws,materials,maps,vertices,indices]=Array.from({length:6},word);
  assert([nodes,draws,materials,maps,vertices,indices].every(n=>n>0));
  const ids=new Map();
  const roots=Array.from({length:nodes},()=>{
    const key=name();
    assert(!ids.has(key) && word()===-1,"invalid root "+key);
    const at=skip(64);
    const [x,y,z]=[12,13,14].map(k=>value(at,k));
    assert(z<=0 && z>=-kit.reach);
    const node={key,x,y,z:-z,parts:new Set(),low:[Infinity,Infinity,Infinity],
                high:[-Infinity,-Infinity,-Infinity]};
    ids.set(key,node);
    return node;
  });
  const table=skip(draws*40);
  const images=[],labels=new Set();
  const parts=Array.from({length:materials},()=>{
    const tag=name(), key=tag.slice("Rain ".length);
    assert(tag.startsWith("Rain ") && !labels.has(key) && Array.isArray(palette[key]));
    labels.add(key);
    const [tile,,emit]=palette[key];
    const at=skip(64);
    assert.equal(value(at,10),0);
    if(emit) assert(value(at,4)>0,"missing light on "+key);
    for(const [k,channel] of ["colour","normal","arm"].entries()){
      const id=bytes.readInt32LE(at+44+k*4);
      if(!tile){ assert(id<0); continue; }
      assert(id>=0 && id<maps);
      const expected=tile+"-"+channel;
      if(images[id]) assert.equal(images[id],expected);
      images[id]=expected;
    }
    return key;
  });
  assert.equal(labels.size,Object.keys(palette).length-1);
  const mesh=skip(vertices*64), tris=skip(indices*4);
  let submitted=0;
  const vertex=i=>{
    const slot=bytes.readUInt32LE(tris+4*i);
    assert(slot<vertices,"missing vertex");
    return mesh+64*slot;
  };
  for(let j=0;j<draws;j++){
    const at=table+40*j;
    const [node,id,start,size]=[0,1,2,3].map(k=>bytes.readUInt32LE(at+4*k));
    assert(node<nodes && id<materials && size && size%3===0 && start+size<=indices,"broken draw");
    const root=roots[node];
    root.parts.add(parts[id]);
    for(let i=0;i<3;i++){
      root.low[i]=Math.min(root.low[i],value(at,4+i));
      root.high[i]=Math.max(root.high[i],value(at,7+i));
    }
    submitted+=size/3;
    if(root.key.startsWith("Street-") && parts[id]==="Rain") {
      for(let k=start;k<start+size;k++){
        const v=vertex(k);
        assert(value(v,1)<=0,"raised street");
      }
    }
  }
  const count=prefix=>roots.filter(n=>n.key.startsWith(prefix+"-")).length;
  const lanes=roots.filter(n=>n.key.startsWith("Street-")).map(n=>{
    assert(n.parts.has("Rain") && n.high[0]>=half && n.low[0]<=-half);
    return [n.z-n.high[2],n.z-n.low[2]];
  }).sort(([a],[b])=>a-b);
  assert(lanes.length && lanes[0][0]<sections[0] && lanes.at(-1)[1]>=sections.at(-1));
  for(let i=1;i<lanes.length;++i) near(lanes[i-1][1],lanes[i][0]);
  assert.equal(count("Gate"),gates.length);
  for(const [i,[kind,z,x]] of gates.entries()) {
    const g=ids.get("Gate-"+i);
    near(g.z,z);
    near(g.x,x);
    const high=kind==="awning" || kind==="whisker";
    near(g.y,high?tokyo.underside:0);
    if(x) {
      const crowd=kind==="crowd";
      assert(g.parts.has(crowd?"Jacket":"Screen"));
      const edge=(crowd?tokyo.crowdSpan:tokyo.caseSpan)/2;
      assert(g.high[0]<=edge+kit.joint*2 && g.low[0]>=-edge-kit.joint*2);
      if(crowd) assert(ids.has("Foot-"+i+"-0") && ids.has("March-"+i+"-1"));
      else near(g.high[1],tokyo.caseRise);
    } else {
      assert(g.parts.has(high?"Tube":"Ray"));
      if(kind==="cans") assert(ids.has("Shop-"+i));
      assert(Math.min(g.high[0],-g.low[0])>=half-tokyo.bandDepth/2);
      if(!high) {
        assert(g.low[1]>=-kit.joint && g.high[1]<=read("hazards").barrel.small[1],"jump clearance");
        assert(Math.max(-g.low[2],g.high[2])<=tokyo.bandDepth/2+kit.joint);
      } else near(g.low[1],0);
    }
  }
  assert.equal(count("Train"),rail.cars);
  for(let k=0;k<rail.cars;k++) {
    const car=ids.get("Train-"+k);
    near(car.x,kit.viaduct);
    near(car.y,rail.deck);
    near(car.z,rail.lead+rail.pitch*(k+Number(k===rail.cars-1)));
    assert(car.x+car.low[0]>half && car.y+car.low[1]>tokyo.caseRise,"train inside corridor");
  }
  for(const [label,required] of Object.entries({Bell:1,Fin:fish.fins,Chime:fish.bells,
    Spine:fish.rings,Barbel:fish.rings*2,Fluke:2})){
    assert.equal(count(label),required);
    for(let i=0;i<required;i++) assert(ids.get(label+"-"+i)?.parts.size);
  }
  assert(ids.has("Scramble") && ids.has("Queue-1") && ids.has("Queue--1"));
  assert.equal(count("Hall"),2*(sections.at(-1)-sections[2])/read("stages").chunk_m);
  const rings=ids.get("Links");
  assert(rings.parts.has("Tube") && rings.parts.has("Ray"));
  near(rings.z,kit.arrival);
  assert(roots.some(r=>r.key.startsWith("Terminus-") && Math.abs(r.z-kit.terminal)<kit.joint));
  assert.equal(maps,3*(Object.keys(squares).length-1));
  for(let i=0;i<maps;i++){
    const key=name();
    assert.equal(key,images[i]);
    const tile=key.split("-")[0],side=squares[tile][0];
    assert(mean[tile].every(x=>x>=0&&x<=1));
    assert.deepEqual([word(),word(),word(),word()],
      [side,side,key.endsWith("-colour")?4:3,Math.log2(side)+1]);
    for(let n=side;n>=1;n/=2) skip(Math.ceil(n/4)**2*16);
  }
  assert.equal(p,bytes.length);
  return {nodes,draws,vertices,submitted,maps,train:rail.cars,
    crossings:gates.length,walkers:count("Foot")/2,plates:count("Spine")};
}
if(import.meta.main) console.log("Electric Rain",checkTokyo(readFileSync("assets/stages/tokyo.pack")));
