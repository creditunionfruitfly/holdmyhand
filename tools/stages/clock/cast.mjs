import assert from "node:assert/strict";

// Parse the actions after packing. Keep the cursor for the following
// SCENE001 block so the owning stage can check material and UV details.
export function readAction(bytes,takeName,hz,last) {
  let pos=0;
  const take=size=>{
    const start=pos;
    pos+=size;
    assert(pos<=bytes.length,"truncated action");
    return start;
  };
  const u=()=>bytes.readUInt32LE(take(4));
  const f=()=>bytes.readFloatLE(take(4));
  const many=(n,fn)=>Array.from({length:n},()=>fn());
  const word=(n=u())=>bytes.toString("utf8",take(n),pos);
  assert.equal(word(8),"SKIN0001");
  const [nodes,bindings,vertices,morphs,clips]=many(5,u);
  assert.equal(clips,1);
  assert.equal(morphs,0);
  const names=many(nodes,()=>{const key=word();take(44);return key});
  const joints=many(bindings,()=>names[bytes.readUInt32LE(take(68))]);
  const linked=new Set(),blended=new Set();
  for(let k=0;k<vertices;++k) {
    const start=take(64);
    let sum=0;
    for(let j=0;j<8;++j) {
      const weight=bytes.readFloatLE(start+32+4*j);
      if(!weight) continue;
      const bone=joints[bytes.readUInt32LE(start+4*j)];
      assert(bone && weight>0 && weight<=1,"broken joint index or weight");
      linked.add(bone);
      if(weight<1) blended.add(bone);
      sum+=weight;
    }
    assert(Math.abs(sum-1)<=2**-23,"incomplete weights");
  }
  assert.equal(word(),takeName,"misdirected action");
  assert.equal(f(),Math.fround(last/hz));
  const tracks=u(),keys=new Map();
  for(let k=0;k<tracks;++k) {
    const [kind,idx,mode,size]=many(4,u);
    assert(mode<=1);
    if(size===last+1) {
      for(let t=0;t<size;++t) assert.equal(f(),Math.fround(t/hz),"misaligned key");
      keys.set(kind+"/"+names[idx],take(16*size));
    } else take(20*size);
  }
  return {u,f,word,take,many,keys,linked,blended,bindings,vertices,position:()=>pos};
}
