import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync, readFileSync, renameSync, writeFileSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {checkTemple} from "../stages/clock/check.mjs";
import {digest} from "./fingerprint.mjs";

const source="assets/stages/temple.pack", paris="assets/stages/paris.pack";
const daylight="assets/stages/paris-light.pack";
const field="assets/stages/temple-light.pack", note=field+".prov.yaml";
const read=name=>JSON.parse(readFileSync("data/"+name+".json"));

export function signature(){
  const {seed,sfc32}=read("run");
  const data={seed,sfc32,sky:read("daylight").sun,range:read("paris").textures.skyRange,
    mean:read("temple").mean,field:read("world").field,gi:read("gi")};
  const settings=JSON.stringify(data,(k,v)=>k==="_source"?undefined:v);
  return {stage:digest(readFileSync(source)),sky:digest(readFileSync(paris)),
    daylight:digest(readFileSync(daylight)),settings:digest(settings)};
}

export function validate(bytes){
  const {counts:[x,y,z],levels,side}=read("world").field;
  const pitch=((read("gi").sh_order+1)**2)*z+(side-2)*levels.length;
  const height=x*y;
  assert.equal(bytes.length,16+8*height*pitch,"wrong size of temple field");
  assert.equal(bytes.toString("ascii",0,4),"FLC1");
  assert.equal(bytes.readUInt32LE(4),pitch);
  assert.equal(bytes.readUInt32LE(8),height);
  assert.equal(bytes.readUInt32LE(12),crc32(bytes.subarray(16)),"damaged temple light");
  for(let i=16;i<bytes.length;i+=8){
    for(let j=0;j<6;j+=2) assert(bytes.readUInt16LE(i+j)<0x7c00,"invalid half");
    assert.equal(bytes.readUInt16LE(i+6),0x3c00);
  }
  return {probes:x*y*z,paths:x*y*z*read("gi").paths};
}

function sidecar(){
  const info=parseDocument(readFileSync(note,"utf8"));
  assert.deepEqual(info.errors,[]);
  return info;
}

export function current(){
  const bytes=readFileSync(field);
  assert.deepEqual(sidecar().get("bake_sha256")?.toJSON(),
    {...signature(),field:digest(bytes)},"stale temple light, run pnpm bake --stage 2");
  return validate(bytes);
}

export function bake(){
  const inputs=signature(), info=sidecar();
  checkTemple(readFileSync(source));
  const jobs=process.env.HMH_BAKE_JOBS ?? Math.max(1,Math.floor(availableParallelism()/2));
  mkdirSync("out/bake",{recursive:true});
  const out="out/bake/temple-light.pack";
  execFileSync("cmake",["--build","out/cpu","--target","bake-temple"],{stdio:"inherit"});
  execFileSync("out/cpu/bake-temple"+(process.platform==="win32"?".exe":""),
    [paris,source,daylight,out,String(jobs)],{stdio:"inherit"});
  assert.deepEqual(signature(),inputs,"stage changed during the solve");
  const block=readFileSync(out);
  validate(block);
  info.set("bake_sha256",{...inputs,field:digest(block)});
  writeFileSync(out+".prov.yaml",info.toString({lineWidth:0}));
  renameSync(out,field);
  renameSync(out+".prov.yaml",note);
}

if(import.meta.main) console.log("Temple lighting",current());
