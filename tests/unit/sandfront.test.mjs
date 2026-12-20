import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import test from "node:test";

const read=k=>JSON.parse(readFileSync("data/"+k+".json"));
const {look,join:[start,end]}=read("sahara");
const {chunk_m:chunk}=read("stages");
const {chambers,bays}=read("world");
const {mechanism,kit}=read("temple");
const {crossings}=read("hazards").sahara;
const {takeSpeed}=read("performance").course;
const {hz}=read("run");
const dial=chambers.at(-1)*chunk-chunk/bays/2;
const middle=(start+end)/2;

function front(travel){
  const t=(travel-start)/(end-start);
  return travel+look.front*(1-2*t)/(2*t*(1-t));
}

test("the bright centre clears before the sun leaves the gear axis",()=>{
  const release=start+(end-start)/4;
  assert(front(release)<dial-2*kit.step);
  assert(front(start+takeSpeed/hz)>dial+kit.step);
  assert(mechanism.gearY>kit.gate[0]);
  assert.equal(front(middle),middle);
  assert(end<crossings[0][1]);
});

test("the sand front traverses the track once at fixed cadence",()=>{
  const speed=takeSpeed/hz;
  let prev=Infinity;
  for(let i=1;start+i*speed<end;i++){
    const d=front(start+i*speed);
    assert(Number.isFinite(d) && d<prev);
    prev=d;
  }
  assert(prev<start);
});
