import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync, readFileSync, renameSync, writeFileSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {checkMiami} from "../stages/miami/check.mjs";
import {digest} from "./fingerprint.mjs";

const source="assets/stages/miami.pack",daylight="assets/stages/paris-light.pack";
const field="assets/stages/miami-light.pack",note=field+".prov.yaml";
const sky="assets/stages/miami-sky.pack";
const read=name=>JSON.parse(readFileSync("data/"+name+".json"));

export function signature(atmosphere=sky){
  const {seed,sfc32,eye_height_m}=read("run");
  const {field,mean,solar,kit,mirror,boat,cloud:{gain},look:{waterLine}}=read("miami");
  const {chunk_m}=read("stages");
  const {levels,side}=read("world").field;
  const data={seed,sfc32,mean,field,solar,levels,side,kit,mirror,boat,gain,waterLine,eye_height_m,chunk_m,gi:read("gi")};
  const settings=JSON.stringify(data,(k,v)=>k==="_source"?undefined:v);
  return {sky:digest(readFileSync(atmosphere)),stage:digest(readFileSync(source)),daylight:digest(readFileSync(daylight)),settings:digest(settings)};
}

export function validate(bytes){
  const {field:{counts:[x,y,z]},solar:{across,along,disc,sky,sub},mirror:{tile},kit:{shaftSides,towers,channel}}=read("miami");
  const {levels,side}=read("world").field;
  const pitch=(read("gi").sh_order+1)**2*x*y*z+(side-2)**2*levels.length;
  const stop=36+8*pitch, water=stop+across*along*4;
  const boats=read("hazards").miami.crossings.filter(([id])=>id==="breaker").length;
  const width=tile*shaftSides, height=tile*(boats+towers.filter(([,p])=>p>channel).length);
  assert.equal(bytes.length,water+width*height*4,"wrong size of coastal field");
  assert.equal(bytes.toString("ascii",0,4),"TID2");
  assert.equal(bytes.readUInt32LE(4),pitch);
  assert.equal(bytes.readUInt32LE(8),across);
  assert.equal(bytes.readUInt32LE(12),along);
  assert.equal(bytes.readUInt32LE(16),crc32(bytes.subarray(36,stop)),"damaged diffuse or glossy light");
  assert.equal(bytes.readUInt32LE(20),crc32(bytes.subarray(stop,water)),"damaged sun plane");
  assert.equal(bytes.readUInt32LE(24),width);
  assert.equal(bytes.readUInt32LE(28),height);
  assert.equal(bytes.readUInt32LE(32),crc32(bytes.subarray(water)),"damaged reflection sheet");
  for(let i=36;i<stop;i+=8){
    for(let j=0;j<6;j+=2) assert(bytes.readUInt16LE(i+j)<0x7c00,"invalid radiance");
    assert.equal(bytes.readUInt16LE(i+6),0x3c00);
  }
  const levelsFor=n=>new Set(Array.from({length:n+1},(_,i)=>Math.round(i*255/n)));
  const shadow=levelsFor(disc),access=levelsFor(sky);
  let sunlit=0,shaded=0,blocked=0;
  for(let i=stop;i<water;i+=4){
    assert(shadow.has(bytes[i]) && access.has(bytes[i+1]),"invalid subpixel count");
    if(bytes[i]===255) sunlit++;
    if(!bytes[i]) shaded++;
    if(bytes[i+1]<255) blocked++;
  }
  assert(sunlit && shaded && blocked);
  const coverage=levelsFor(sub*sub), views=width*height/(tile*tile);
  for(let k=0;k<views;k++){
    const base=water+4*tile*(k%shaftSides+Math.floor(k/shaftSides)*width);
    let half=0, full=0;
    for(let v=0;v<tile;v++) for(let u=0;u<tile;u++){
      const i=base+4*(v*width+u), a=bytes[i+3];
      assert(coverage.has(a) && bytes[i]<=a && bytes[i+1]<=a && bytes[i+2]<=a,
        "reflection must be premultiplied");
      if(v===0 || v===tile-1 || u===0 || u===tile-1) assert(!a,"clipped view "+k);
      if(a===255) full++;
      else if(a) half++;
    }
    assert(half && full,"empty reflection view "+k);
  }
  return {views,probes:x*y*z,paths:x*y*z*read("gi").paths,ground:across*along,shaded,blocked};
}

function sidecar(){
  const info=parseDocument(readFileSync(note,"utf8"));
  assert.deepEqual(info.errors,[]);
  return info;
}

function cloudStamp(bytes) {
  const {seed,sfc32}=read("run"),{field:{sun},cloud}=read("miami");
  const settings=JSON.stringify({seed,sfc32,sun,cloud},(k,v)=>k==="_source"?undefined:v);
  assert.equal(bytes.subarray(0,4).toString("ascii"),"SQL1");
  assert.equal(bytes.readUInt32LE(4),cloud.width);
  assert.equal(bytes.readUInt32LE(8),cloud.width/4);
  assert.equal(bytes.length,cloud.width**2+16);
  assert.equal(bytes.readUInt32LE(12),crc32(bytes.subarray(16)),"sky checksum");
  return {settings:digest(settings),image:digest(bytes)};
}
export function current(){
  const stamp=parseDocument(readFileSync(sky+".prov.yaml","utf8"));
  assert.deepEqual(stamp.get("bake_sha256")?.toJSON(),cloudStamp(readFileSync(sky)),
    "stale cloud bank, run pnpm bake --stage 5");
  const bytes=readFileSync(field);
  assert.deepEqual(sidecar().get("bake_sha256")?.toJSON(),
    {...signature(),field:digest(bytes)},"stale Miami light, run pnpm bake --stage 5");
  return validate(bytes);
}

export function bake(){
  const info=sidecar();
  checkMiami(readFileSync(source));
  const jobs=process.env.HMH_BAKE_JOBS ?? Math.max(1,Math.floor(availableParallelism()/2));
  mkdirSync("out/bake",{recursive:true});
  const out="out/bake/miami-light.pack";
  execFileSync("cmake",["--build","out/cpu","--target","bake-miami","bake-squall"],{stdio:"inherit"});
  const atmosphere="out/bake/miami-sky.pack";
  const noteSky=parseDocument(readFileSync(sky+".prov.yaml","utf8"));
  execFileSync("out/cpu/bake-squall"+(process.platform==="win32"?".exe":""),
    [atmosphere,String(jobs)],{stdio:"inherit"});
  const stamp=cloudStamp(readFileSync(atmosphere));
  noteSky.set("bake_sha256",stamp);
  const inputs=signature(atmosphere);
  execFileSync("out/cpu/bake-miami"+(process.platform==="win32"?".exe":""),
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

if(import.meta.main) console.log("Miami lighting",current());
