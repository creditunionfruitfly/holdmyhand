import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync, readFileSync, renameSync, writeFileSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {checkCreek} from "../stages/australia/check.mjs";
import {digest} from "./fingerprint.mjs";

const source="assets/stages/australia.pack",daylight="assets/stages/paris-light.pack";
const field="assets/stages/australia-light.pack",note=field+".prov.yaml";
const sky="assets/stages/australia-sky.pack";
const read=name=>JSON.parse(readFileSync("data/"+name+".json"));

export function signature(atmosphere=sky){
  const {seed,sfc32}=read("run");
  const {field,mean,solar,cloud:{gain,wet}}=read("australia");
  const {levels,side}=read("world").field;
  const settings=JSON.stringify({seed,sfc32,mean,field,solar,levels,side,gain,wet,gi:read("gi")},
    (k,v)=>k==="_source"?undefined:v);
  return {sky:digest(readFileSync(atmosphere)),stage:digest(readFileSync(source)),
    daylight:digest(readFileSync(daylight)),settings:digest(settings)};
}

export function validate(bytes){
  const {field:{counts:[x,y,z],threshold},solar:{across,along,disc,sky}}=read("australia");
  const {levels,side}=read("world").field;
  const probes=x*y*z,grid=(read("gi").sh_order+1)**2*probes;
  const pitch=grid+(side-2)**2*levels.length;
  const stop=24+8*pitch;
  assert.equal(bytes.length,stop+across*along*4,"wrong size of inland field");
  assert.equal(bytes.toString("ascii",0,4),"EMB1");
  assert.equal(bytes.readUInt32LE(4),pitch);
  assert.equal(bytes.readUInt32LE(8),across);
  assert.equal(bytes.readUInt32LE(12),along);
  assert.equal(bytes.readUInt32LE(16),crc32(bytes.subarray(24,stop)),"damaged probes or glossy light");
  assert.equal(bytes.readUInt32LE(20),crc32(bytes.subarray(stop)),"damaged sun plane");
  for(let i=24;i<stop;i+=8){
    for(let j=0;j<6;j+=2) assert(bytes.readUInt16LE(i+j)<0x7c00,"invalid radiance");
    if(i<24+grid*8) assert(bytes.readUInt16LE(i)<(15+Math.log2(threshold))*1024,"Paris depth guard");
    assert.equal(bytes.readUInt16LE(i+6),0x3c00);
  }
  const levelsFor=n=>new Set(Array.from({length:n+1},(_,i)=>Math.round(i*255/n)));
  const shadow=levelsFor(disc),access=levelsFor(sky);
  let sunlit=0,shaded=0,blocked=0;
  for(let i=stop;i<bytes.length;i+=4){
    assert(shadow.has(bytes[i]) && access.has(bytes[i+1]),"invalid subpixel count");
    if(bytes[i]===255) sunlit++;
    if(!bytes[i]) shaded++;
    if(bytes[i+1]<255) blocked++;
  }
  assert(sunlit && shaded && blocked);
  return {probes,paths:probes*read("gi").paths,ground:across*along,shaded,blocked};
}

function sidecar(){
  const info=parseDocument(readFileSync(note,"utf8"));
  assert.deepEqual(info.errors,[]);
  return info;
}

function cloudStamp(bytes) {
  const {seed,sfc32}=read("run"),{field:{sun},cloud}=read("australia");
  const settings=JSON.stringify({seed,sfc32,sun,cloud},(k,v)=>k==="_source"?undefined:v);
  assert.equal(bytes.subarray(0,4).toString("ascii"),"SMK1");
  assert.equal(bytes.readUInt32LE(4),cloud.width);
  assert.equal(bytes.readUInt32LE(8),cloud.width/4);
  assert.equal(bytes.length,cloud.width**2+16);
  assert.equal(bytes.readUInt32LE(12),crc32(bytes.subarray(16)),"sky checksum");
  return {settings:digest(settings),image:digest(bytes)};
}
export function current(){
  const stamp=parseDocument(readFileSync(sky+".prov.yaml","utf8"));
  assert.deepEqual(stamp.get("bake_sha256")?.toJSON(),cloudStamp(readFileSync(sky)),
    "stale cloud bank, run pnpm bake --stage 6");
  const bytes=readFileSync(field);
  assert.deepEqual(sidecar().get("bake_sha256")?.toJSON(),
    {...signature(),field:digest(bytes)},"stale Ember Creek light, run pnpm bake --stage 6");
  return validate(bytes);
}

export function bake(){
  const info=sidecar();
  checkCreek(readFileSync(source));
  const jobs=process.env.HMH_BAKE_JOBS ?? Math.max(1,Math.floor(availableParallelism()/2));
  mkdirSync("out/bake",{recursive:true});
  const out="out/bake/australia-light.pack";
  execFileSync("cmake",["--build","out/cpu","--target","bake-australia","bake-smoke"],{stdio:"inherit"});
  const atmosphere="out/bake/australia-sky.pack";
  const noteSky=parseDocument(readFileSync(sky+".prov.yaml","utf8"));
  execFileSync("out/cpu/bake-smoke"+(process.platform==="win32"?".exe":""),
    [atmosphere,String(jobs)],{stdio:"inherit"});
  const stamp=cloudStamp(readFileSync(atmosphere));
  noteSky.set("bake_sha256",stamp);
  const inputs=signature(atmosphere);
  execFileSync("out/cpu/bake-australia"+(process.platform==="win32"?".exe":""),
    [source,daylight,out,String(jobs),atmosphere],{stdio:"inherit"});
  assert.deepEqual(signature(atmosphere),inputs,"stage changed during the solve");
  const block=readFileSync(out);
  validate(block);
  info.set("bake_sha256",{...inputs,field:digest(block)});
  writeFileSync(out+".prov.yaml",info.toString({lineWidth:0}));
  assert.deepEqual(stamp,cloudStamp(readFileSync(atmosphere)),"clouds changed during the solve");
  writeFileSync(atmosphere+".prov.yaml",noteSky.toString({lineWidth:0}));
  renameSync(atmosphere,sky);
  renameSync(atmosphere+".prov.yaml",sky+".prov.yaml");
  renameSync(out,field);
  renameSync(out+".prov.yaml",note);
}

if(import.meta.main) console.log("Ember Creek lighting",current());
