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

test("a swept luminous crest keeps its energy at a grazing angle",()=>{
  const {kit:{joint}}=read("temple");
  const integral=x=>{
    const u=Math.max(-1,Math.min(x,1));
    return u*(1-u*u*(1-.5*Math.abs(u)));
  };
  // In the support of 1 - smoothstep the second derivative is at
  // most six. The box average differs from its centre by <= w²/4.
  assert.ok((joint/(2*look.rim))**2/4 < 1/255);
  for(const span of [joint,look.grain,look.rim,look.ripple,look.blend]) {
    const width=span/look.rim;
    // Integrate the whole line by tiling a pixel box. Test a centre
    // line between two fragments and a crest on a fragment centre.
    for(const phase of [0,.5]) {
      let sum=0;
      const count=Math.ceil(1/width)+1;
      for(let i=-count;i<=count;++i) {
        const a=(i+phase-.5)*width;
        const value=(integral(a+width)-integral(a))/width;
        assert.ok(value>=0 && value<=1);
        sum+=value*width;
      }
      assert.ok(Math.abs(sum-1)<=Number.EPSILON*(2*count+1));
    }
  }
});
