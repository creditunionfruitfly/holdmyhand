import assert from "node:assert/strict";
import {readFileSync} from "node:fs";

const read = id=>JSON.parse(readFileSync("data/"+id+".json"));
const {kit,sail,grove,squares,palette,mean,sections} = read("sahara");
const {sahara} = read("hazards");
const half=read("gi").quay.settsWidth/2;
const near=(x,y)=>assert(Math.abs(x-y)<kit.joint/2,"Salt Road dimensions changed at "+x+" / "+y);

// Validate the player bytes themselves. No Blender or loose GLB in CI.
export function checkSahara(bytes,gates=sahara.crossings) {
  assert.equal(bytes.toString("ascii",0,8),"SCENE001","fetch the Salt Road with Git LFS");
  let p=8;
  function skip(n){
    assert(n>=0 && p+n<=bytes.length,"truncated Salt Road scene");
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
    const tag=name(), key=tag.slice("Salt ".length);
    assert(tag.startsWith("Salt ") && !labels.has(key) && Array.isArray(palette[key]));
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
  let submitted=0,steepest=0;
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
    if(root.key.startsWith("Sea-") && parts[id]==="Dune"){
      // Vertical Y in the exported vertices. Bound the triangle itself,
      // independently of the interpolated vertex normals or normal map.
      for(let k=start;k<start+size;k+=3) {
        const a=vertex(k), b=vertex(k+1), c=vertex(k+2);
        const edge=(q,i)=>value(q,i)-value(a,i);
        const nx=edge(b,1)*edge(c,2)-edge(b,2)*edge(c,1);
        const ny=edge(b,2)*edge(c,0)-edge(b,0)*edge(c,2);
        const nz=edge(b,0)*edge(c,1)-edge(b,1)*edge(c,0);
        assert(ny>0,"flipped dune triangle");
        steepest=Math.max(steepest,Math.atan2(Math.hypot(nx,nz),ny)*180/Math.PI);
      }
    }
    if(root.key.startsWith("Debris-")) {
      for(let k=start;k<start+size;k+=3) {
        const side=Math.sign(value(vertex(k))+root.x);
        for(let i=k;i<k+3;i++)
          assert(side*(value(vertex(i))+root.x)>=half,"talus inside the running bed");
      }
    }
    if(root.key.startsWith("Bed-") || root.key.startsWith("Gate-")){
      for(let k=start;k<start+size;k++){
        const v=vertex(k);
        const x=value(v), y=value(v,1), z=value(v,2);
        if(root.key.startsWith("Bed-")){
          if(root.z-z<=sections.at(-1)) near(root.y+y,0);
        } else if(root.y===Math.fround(sahara.stoneRadius)){
          assert(Math.hypot(x,y,z)<=sahara.stoneRadius+kit.joint);
        }
      }
    }
  }
  const count=prefix=>roots.filter(n=>n.key.startsWith(prefix)).length;
  const bands=roots.filter(n=>n.key.startsWith("Bed-")).map(n=>{
    near(n.low[0],-half);
    near(n.high[0],half);
    assert(n.parts.has("Road"));
    return [n.z-n.high[2],n.z-n.low[2]];
  }).sort(([a],[b])=>a-b);
  assert(bands.length && bands[0][0]<=sections[0] && bands.at(-1)[1]>=sections.at(-1));
  let wet=0;
  assert.equal(count("Gate-"),gates.length);
  for(const [j,[kind,station,x]] of gates.entries()){
    const node=ids.get("Gate-"+j);
    const y={squall:sahara.clothLow,tumble:sahara.stoneRadius,silt:0}[kind];
    near(node.x,x);
    near(node.y,y);
    near(node.z,station);
    if(kind==="tumble"){
      assert(node.parts.has("Stone"));
      near(node.low[1],-sahara.stoneRadius);
    } else if(kind==="squall"){
      assert(ids.has("Masts-"+j) && node.parts.has("Signal") && node.parts.has("Fire"));
      near(node.low[1],0);
      near(node.low[0],-sail.side);
      near(node.high[0],sail.side);
    } else {
      assert(ids.has("Bank-"+j) && node.parts.has("Mud"));
      near(node.low[0],-half);
      near(node.high[0],half);
      near(station-node.high[2],bands[wet][1]);
      near(station-node.low[2],bands[++wet][0]);
      near(node.high[2]-node.low[2],sahara.wetDepth);
    }
  }
  assert.equal(bands.length,wet+1);
  assert.equal(count("Palm-"),grove.crowns.length);
  assert.equal(count("Staff-"),sail.trail.length);
  for(const [side] of kit.pools) near(ids.get("Spring-"+side).y,kit.water);
  assert(ids.has("Eye") && ids.has("Sea-1") && ids.has("Sea--1"));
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
  assert(steepest>0 && steepest<=kit.slip,"slope exceeds slip face");
  return {nodes,draws,vertices,submitted,maps,steepest,palms:count("Palm-"),crossings:gates.length,wet};
}

if(import.meta.main) console.log("The Salt Road",checkSahara(readFileSync("assets/stages/sahara.pack")));
