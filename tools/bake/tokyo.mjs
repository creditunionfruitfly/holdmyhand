import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync, readFileSync, renameSync, writeFileSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {checkTokyo} from "../stages/tokyo/check.mjs";
import {digest} from "./fingerprint.mjs";

const source="assets/stages/tokyo.pack", temple="assets/stages/temple-light.pack";
const daylight="assets/stages/paris-light.pack", canyon="assets/stages/sahara-light.pack";
const field="assets/stages/tokyo-light.pack", note=field+".prov.yaml";
const read=name=>JSON.parse(readFileSync("data/"+name+".json"));

export function signature(){
  const {seed,sfc32}=read("run");
  const {field,mean,mirror,interior,look:{shopHeight}}=read("tokyo");
  const {levels,side}=read("world").field;
  const data={seed,sfc32,mean,field,mirror,interior,shopHeight,levels,side,gi:read("gi")};
  const settings=JSON.stringify(data,(k,v)=>k==="_source"?undefined:v);
  return {stage:digest(readFileSync(source)),clock:digest(readFileSync(temple)),
    sahara:digest(readFileSync(canyon)),daylight:digest(readFileSync(daylight)),settings:digest(settings)};
}

export function validate(bytes){
  const {counts:[x,y,z]}=read("tokyo").field;
  const {levels,side}=read("world").field;
  const pitch=(read("gi").sh_order+1)**2*x*y*z+(side-2)**2*levels.length;
  const {cols,columns,rows,tiles,taps,depth}=read("tokyo").mirror;
  const width=cols*columns, height=rows*tiles/columns, stop=32+8*pitch;
  assert.equal(bytes.toString("ascii",0,4),"RAN2");
  const vertices=bytes.readUInt32LE(24),glass=stop+4*vertices;
  assert.equal(bytes.length,glass+width*height*8,"wrong size of Tokyo field");
  assert.equal(bytes.readUInt32LE(4),pitch);
  assert.equal(bytes.readUInt32LE(8),width);
  assert.equal(bytes.readUInt32LE(12),height);
  assert.equal(bytes.readUInt32LE(16),crc32(bytes.subarray(32,stop)),"damaged Tokyo light");
  assert.equal(bytes.readUInt32LE(20),crc32(bytes.subarray(glass)),"damaged city reflections");
  assert.equal(bytes.readUInt32LE(28),crc32(bytes.subarray(stop,glass)),"damaged counter lighting");
  let counters=0;
  for(let i=stop;i<glass;i+=4) {
    const high=Math.max(bytes[i],bytes[i+1],bytes[i+2]);
    assert(bytes[i+3]!==255 && high===(bytes[i+3]?255:0),"invalid shop return");
    if(high) ++counters;
  }
  assert(counters>0 && counters<vertices,"missing light receivers");
  const checkLight=i=>{
    for(let j=0;j<6;j+=2) assert(bytes.readUInt16LE(i+j)<0x7c00,"invalid radiance");
  };
  for(let i=32;i<stop;i+=8){
    checkLight(i);
    assert.equal(bytes.readUInt16LE(i+6),0x3c00);
  }
  for(let i=glass;i<bytes.length;i+=8){
    checkLight(i);
    const t=bytes.readUInt16LE(i+6), power=t>>>10;
    assert(t>0 && power<31 && (1+(t%1024)/1024)*2**(power-15)<=depth,"invalid reflected depth");
  }
  return {vertices,counters,probes:x*y*z,paths:x*y*z*read("gi").paths,eyes:tiles,reflected:width*height*taps*taps};
}

function sidecar(){
  const info=parseDocument(readFileSync(note,"utf8"));
  assert.deepEqual(info.errors,[]);
  return info;
}

export function current(){
  const bytes=readFileSync(field);
  assert.deepEqual(sidecar().get("bake_sha256")?.toJSON(),
    {...signature(),field:digest(bytes)},"stale Tokyo light, run pnpm bake --stage 4");
  const stats=validate(bytes);
  assert.equal(stats.vertices,readFileSync(source).readUInt32LE(24),"repacked Tokyo street");
  return stats;
}

export function bake(){
  const inputs=signature(), info=sidecar();
  checkTokyo(readFileSync(source));
  const jobs=process.env.HMH_BAKE_JOBS ?? Math.max(1,Math.floor(availableParallelism()/2));
  mkdirSync("out/bake",{recursive:true});
  const out="out/bake/tokyo-light.pack";
  execFileSync("cmake",["--build","out/cpu","--target","bake-tokyo"],{stdio:"inherit"});
  execFileSync("out/cpu/bake-tokyo"+(process.platform==="win32"?".exe":""),
    [source,daylight,temple,canyon,out,String(jobs)],{stdio:"inherit"});
  assert.deepEqual(signature(),inputs,"stage changed during the solve");
  const block=readFileSync(out);
  assert.equal(validate(block).vertices,readFileSync(source).readUInt32LE(24));
  info.set("bake_sha256",{...inputs,field:digest(block)});
  writeFileSync(out+".prov.yaml",info.toString({lineWidth:0}));
  renameSync(out,field);
  renameSync(out+".prov.yaml",note);
}

if(import.meta.main) console.log("Tokyo lighting",current());
