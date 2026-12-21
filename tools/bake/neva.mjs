import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync,readFileSync,writeFileSync,renameSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {checkNeva} from "../stages/neva/check.mjs";
import {digest} from "./fingerprint.mjs";

const read=key=>JSON.parse(readFileSync("data/"+key+".json"));
const set="assets/stages/neva.pack",day="assets/stages/paris-light.pack";
const sky="assets/stages/neva-sky.pack",light="assets/stages/neva-light.pack";
const pack=o=>digest(JSON.stringify(o,(k,v)=>k==="_source"?undefined:v));
const note=".prov.yaml";
function stamp(path) {
  const doc=parseDocument(readFileSync(path+note,"utf8"));
  assert.deepEqual(doc.errors,[]);
  return doc;
}

function atmosphere(bytes) {
  const {seed,sfc32}=read("run"),{field:{sun},cloud}=read("neva");
  assert.equal(bytes.toString("ascii",0,4),"WHN1");
  assert.equal(bytes.readUInt32LE(4),cloud.width);
  assert.equal(bytes.readUInt32LE(8),cloud.width/4);
  assert.equal(bytes.length,16+cloud.width**2);
  assert.equal(bytes.readUInt32LE(12),crc32(bytes.subarray(16)),"June sky checksum");
  return {settings:pack({seed,sfc32,sun,cloud}),image:digest(bytes)};
}

function signature(image) {
  const {seed,sfc32}=read("run");
  const {field,access,reflection,mean,kit,sections,bridge,finish,facade}=read("neva");
  const {chunk_m}=read("stages");
  const settings=pack({seed,sfc32,field,access,reflection,mean,kit,sections,bridge,finish,facade,chunk_m,
    gi:read("gi"),levels:read("world").field});
  return {settings,sky:image,stage:digest(readFileSync(set)),daylight:digest(readFileSync(day))};
}

export function validate(bytes) {
  const {field:{counts:[x,y,z],face},access:{across,along,disc,sky},
         reflection:{across:w,rows:h,views,sub}}=read("neva");
  const probes=x*y*z;
  const size=probes*(read("gi").sh_order+1)**2+face*face*read("world").field.levels.length;
  const header=[size,across,along,w,h,views];
  const access=40+size*8,mirror=access+4*across*along;
  assert.equal(bytes.length,mirror+4*w*h*views,"incomplete Neva lighting");
  assert.equal(bytes.toString("ascii",0,4),"WHL1");
  for(const [i,n] of header.entries()) assert.equal(bytes.readUInt32LE((i+1)*4),n);
  const parts=[bytes.subarray(40,access),bytes.subarray(access,mirror),bytes.subarray(mirror)];
  for(const [i,part] of parts.entries()) assert.equal(bytes.readUInt32LE(28+i*4),crc32(part),"Neva CRC");
  for(let i=40;i<access;i+=8) {
    for(let a=0;a<3;a++) assert(bytes.readUInt16LE(i+a*2)<0x7c00,"invalid light");
    assert.equal(bytes.readUInt16LE(i+6),0x3c00);
  }
  const valid=n=>new Set(Array.from({length:n+1},(_,i)=>Math.round(i*255/n)));
  const sun=valid(disc),open=valid(sky);
  let dark=0,contact=0,clear=0;
  for(let i=access;i<mirror;i+=4) {
    assert(sun.has(bytes[i])&&open.has(bytes[i+1])&&sun.has(bytes[i+2])&&sun.has(bytes[i+3]));
    if(!bytes[i]) dark++;
    if(bytes[i+1]<255) contact++;
    if(bytes[i]===255) clear++;
  }
  assert(dark && contact && clear,"incomplete lighting on landing");
  const eyes=new Set();
  for(let i=0;i<views;i++) {
    const start=mirror+i*w*h*4;
    const sheet=bytes.subarray(start,start+w*h*4);
    let near=false,far=false,lantern=false;
    for(let a=0;a<sheet.length;a+=4) {
      near||=sheet[a+3]<255;
      far||=sheet[a+3]===255;
      lantern||=sheet[a]>255/2;
    }
    assert(near&&far&&lantern,"missing water feature at view "+i);
    eyes.add(digest(sheet));
  }
  assert.equal(eyes.size,views);
  return {probes,paths:read("gi").paths*probes,access:across*along*(3*disc+sky),dark,contact,
    views,reflected:w*h*views*sub*sub};
}

export function current() {
  const scene=readFileSync(light);
  const origin=atmosphere(readFileSync(sky));
  assert.deepEqual(stamp(sky).get("bake_sha256")?.toJSON(),origin,"stale June light");
  assert.deepEqual(stamp(light).get("bake_sha256")?.toJSON(),{...signature(origin.image),field:digest(scene)},
    "stale White Night bake, run pnpm bake --stage 7");
  return validate(scene);
}

export function bake() {
  checkNeva(readFileSync(set));
  const jobs=String(process.env.HMH_BAKE_JOBS??Math.max(1,Math.floor(availableParallelism()/2)));
  const out="out/bake/neva-light.pack",dome="out/bake/neva-sky.pack";
  const run=(name,args)=>execFileSync("out/cpu/bake-"+name+(process.platform==="win32"?".exe":""),
      args,{stdio:"inherit"});
  mkdirSync("out/bake",{recursive:true});
  execFileSync("cmake",["--build","out/cpu","--target","bake-pearl","bake-neva"],{stdio:"inherit"});
  run("pearl",[dome,jobs]);
  const source=atmosphere(readFileSync(dome));
  const trace=signature(source.image);
  run("neva",[set,day,out,jobs,dome]);
  const bytes=readFileSync(out);
  console.log("White Night lighting",validate(bytes));
  assert.deepEqual(atmosphere(readFileSync(dome)),source,"sky changed during trace");
  assert.deepEqual(signature(source.image),trace,"scene changed during trace");
  const files=[[sky,dome,source],[light,out,{...trace,field:digest(bytes)}]];
  for(const [dest,src,record] of files) {
    const info=stamp(dest);
    info.set("bake_sha256",record);
    writeFileSync(src+note,info.toString({lineWidth:0}));
  }
  for(const [dest,src] of files) {
    renameSync(src,dest);
    renameSync(src+note,dest+note);
  }
}

if(import.meta.main) console.log("White Night lighting",current());
