import assert from "node:assert/strict";

// Inspect SCENE001 after the offline compiler. A valid intermediate glTF
// would not catch a missing level or collapsed origin in the shipped pack.
export function scene(bytes,config,format,half,near) {
  const {kit,squares,mean,sections,palette}=config;
  const {tag,runway,paving}=format;
  assert.equal(bytes.toString("ascii",0,8),"SCENE001","fetch the stage with Git LFS");
  let p=8;
  function skip(n){
    assert(n>=0 && p+n<=bytes.length,"truncated stage scene");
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
    if(format.route) node.point=([a,b,c])=>{
      const component=k=>value(at,k)*a+value(at,4+k)*b+value(at,8+k)*c+value(at,12+k);
      return [component(0),component(1),-component(2)];
    };
    ids.set(key,node);
    return node;
  });
  const table=skip(draws*40);
  const images=[],labels=new Set();
  const parts=Array.from({length:materials},()=>{
    const tag=name(), key=tag.slice(format.tag.length);
    assert(tag.startsWith(format.tag) && !labels.has(key) && Array.isArray(palette[key]));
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
  function* positions(start,size) {
    for(let i=start;i<start+size;i++) {
      const v=vertex(i);
      yield [value(v),value(v,1),value(v,2)];
    }
  }
  for(let j=0;j<draws;j++){
    const at=table+40*j;
    const [node,id,start,size]=[0,1,2,3].map(k=>bytes.readUInt32LE(at+4*k));
    assert(node<nodes && id<materials && size && size%3===0 && start+size<=indices,"broken draw");
    const root=roots[node];
    root.parts.add(parts[id]);
    format.inspect?.(root,parts[id],positions(start,size));
    for(let i=0;i<3;i++){
      root.low[i]=Math.min(root.low[i],value(at,4+i));
      root.high[i]=Math.max(root.high[i],value(at,7+i));
    }
    submitted+=size/3;
    if(!format.route && root.key.startsWith(runway) && parts[id]===paving) {
      for(let k=start;k<start+size;k++){
        const v=vertex(k);
        assert(value(v,1)<=0,"raised street");
      }
    }
  }
  const count=prefix=>roots.filter(n=>n.key.startsWith(prefix+"-")).length;
  if(format.route) format.route(roots);
  else {
    const lanes=roots.filter(n=>n.key.startsWith(runway)).map(n=>{
      assert(n.parts.has(paving) && n.high[0]>=half && n.low[0]<=-half);
      return [n.z-n.high[2],n.z-n.low[2]];
    }).sort(([a],[b])=>a-b);
    assert(lanes.length && lanes[0][0]<sections[0] && lanes.at(-1)[1]>=sections.at(-1));
    for(let i=1;i<lanes.length;++i) near(lanes[i-1][1],lanes[i][0]);
  }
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
  return {count,roots,ids,stats:{nodes,draws,vertices,submitted,maps}};
}
