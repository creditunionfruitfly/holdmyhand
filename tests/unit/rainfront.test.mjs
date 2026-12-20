import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import test from "node:test";

const read=name=>JSON.parse(readFileSync("data/"+name+".json"));
const {join:[enter,leave],look,mirror,finish,field}=read("tokyo");
const {takeSpeed}=read("performance").course;
const {hz}=read("run");

test("the wet front crosses each station once and passes the grip at the midpoint",()=>{
  const gate=t=>look.front*(1-2*t)/(2*t*(1-t));
  let previous=Infinity;
  for(let i=1;i*takeSpeed/hz<leave-enter;i++) {
    const d=i*takeSpeed/hz;
    const station=enter+d+gate(d/(leave-enter));
    assert(Number.isFinite(station) && station<previous);
    previous=station;
  }
  assert.equal(gate(.5),0);
  assert(previous<enter);
  assert.equal(read("hazards").tokyo.crossings[0][1]-leave,read("stages").chunk_m);
});

test("mirrored eye reprojection agrees with the central perspective at every station",()=>{
  assert(mirror.zero<=enter && mirror.zero+mirror.stride*(mirror.tiles-1)>finish);
  for(let i=0;i<mirror.tiles;i++) {
    const z=mirror.zero+i*mirror.stride, h=field.capture[1];
    for(const dx of [-mirror.slope,0,mirror.slope]) {
      const dz=read("stages").chunk_m;
      const p=[dx*dz,0,-(z+dz)];
      const offset=[p[0]+dx*(p[2]+z),p[1]+h+(h/dz)*(p[2]+z)];
      assert(Math.hypot(...offset)<Number.EPSILON*dz);
    }
  }
});
