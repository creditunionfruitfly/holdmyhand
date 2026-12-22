import {readFileSync} from "node:fs";
import test from "node:test";
import assert from "node:assert/strict";

const read=name=>JSON.parse(readFileSync("data/"+name+".json"));
const {join:[start,end],look,field,solar}=read("miami");
const {hz}=read("run");
const {takeSpeed}=read("performance").course;

test("the wave advances right to left in screen space with a single pass at the grip",()=>{
  const at=t=>look.front*(1-2*t)/(2*t*(1-t));
  let previous=Infinity;
  for(let i=1;i*takeSpeed/hz<end-start;i++) {
    const t=i*takeSpeed/(hz*(end-start));
    const x=at(t);
    assert(Number.isFinite(x) && x<previous);
    previous=x;
  }
  assert(previous < -look.front);
  assert.equal(at(.5),0);
  const projected=([x,y,z])=>look.front*x/Math.hypot(x,y,z);
  for(const d of [1,look.front,look.horizon]) {
    const ray=[field.steps[0],field.steps[1],-field.steps[2]];
    const q=projected(ray);
    assert(Math.abs(q-projected(ray.map(r=>r*d)))<Number.EPSILON*look.front);
  }
  assert.equal(read("hazards").miami.crossings[0][1]-end,read("stages").chunk_m);
});

test("the blocker height in normalized BA agrees with the baker's big-endian word",()=>{
  for(let word=0;word<=65535;word++) {
    const b=(word>>8)/255, a=(word&255)/255;
    const metres=(256*b+a)*(solar.height/257);
    assert.equal(Math.round(metres*65535/solar.height),word);
  }
});
