import test from "node:test";
import assert from "node:assert/strict";
import { read } from "../../tools/engine/metrics.mjs";

const {look}=read("temple");
const fract=x=>x-Math.floor(x), blend=t=>t*t*(3-2*t);
function hash(a,b) {
  const x=fract(a*look.grain), y=fract(b*look.rim);
  const offset=x*(y+look.reach)+y*look.reach;
  return fract((x+y+2*offset)*offset);
}

function noise(x,y) {
  const a=Math.floor(x), b=Math.floor(y);
  const i=blend(fract(x)), j=blend(fract(y));
  const row=n=>hash(a,n)*(1-i)+hash(a+1,n)*i;
  return (1-j)*row(b)+j*row(b+1);
}

test("entrained spray thresholds track the resolved flow spectrum",()=>{
  const values=[];
  const rate=16; // Two samples per cycle of the eighth harmonic.
  for(let i=0;i<64*rate;++i) for(let j=0;j<16*rate;++j) {
    const x=(i+.5)/rate, y=(j+.5)/rate;
    const b=noise(x,y),c=noise(2*y+b,2*x+b);
    const l=noise(4*(x+c+b),2*y);
    const q=noise(8*(x+c+b)+l,4*y+l);
    values.push((b+c+l+q)/4);
  }
  values.sort((a,b)=>a-b);
  const at=p=>Number(values[Math.floor(p*values.length)].toFixed(2));
  assert.equal(at(.1),look.clear);
  assert.equal(at(.9),look.air);
});
