import {readFileSync} from "node:fs";
import test from "node:test";
import assert from "node:assert/strict";

const read=key=>JSON.parse(readFileSync("data/"+key+".json"));
const {field,kit,solar,cloud,join,finish}=read("australia");
const {quay:{atlasSize:size},sh_order}=read("gi");
const {counts:[w,h,n],rows:[first,stack],strips,threshold}=field;
const pitch=size-2;
const offset=(x,y,tile=0)=>16+8*((1+y+size*Math.floor(tile/4))*size*4+size*(tile%4)+x+1);
const depth=(x,y)=>offset(x%pitch,y,Math.floor(x/pitch));

test("Ember Creek stores the folded grid only in measured, repeated sun depths",()=>{
  const bytes=readFileSync("assets/stages/paris-light.pack");
  const {reference,counts:[nx,ny]}=read("world").field;
  const {relief:{row0}}=read("sahara");
  const used=new Set();
  assert.equal(first,nx*ny);
  assert.equal(row0-first,2*w);
  assert.equal(strips.length,h*(1+sh_order)**2);
  const column=strips.at(-1);
  for(const [i,x] of strips.entries()) {
    const y=x===column?stack+2*w*(i-strips.indexOf(column)):first;
    assert(y+2*w<=row0 && x%pitch+(n+1)/2<=pitch);
    for(let j=y;j<y+2*w;j++) for(let a=x;a<x+(n+1)/2;a++) {
      const p=depth(a,j);
      assert(a!==reference && !used.has(p));
      assert.equal(bytes.readBigUInt64LE(p),bytes.readBigUInt64LE(depth(reference,j)));
      used.add(p);
    }
  }
  // Positive half words and powers of two preserve unsigned ordering.
  assert(Number.isInteger(Math.log2(threshold)));
  for(let y=first;y<row0;y++) for(let x=0;x<pitch*4;x++)
    assert(bytes.readUInt16LE(depth(x,y))>=(15+Math.log2(threshold))*1024);
  const {side,levels}=read("world").field;
  const face=side-2;
  for(const [i,[tile,x,y]] of field.gloss.entries())
    for(let j=y;j<y+face;j++) for(let a=x;a<x+face*(i?1:levels.length-1);a++)
      assert.equal(bytes.readBigUInt64LE(offset(a,j,tile)),0x3c00000000000000n);
});

test("both runners stay inside the lattice throughout the inland leg",()=>{
  const {start,steps,sun}=field;
  assert.equal(start[0],-kit.shoulder);
  assert.equal(start[0]+(w-1)*steps[0],kit.shoulder);
  assert(start[2]<=join[0] && start[2]+(n-1)*steps[2]>=finish+read("tether").link_m);
  assert.equal(solar.extent[1]/solar.along,solar.extent[0]/solar.across);
  assert(Math.max(Math.abs(sun[0]),Math.abs(sun[2]))/sun[1]<cloud.radius-1);
});
