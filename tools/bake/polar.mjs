import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync,readFileSync,writeFileSync,renameSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {checkPolar} from "../stages/polar/check.mjs";
import {digest} from "./fingerprint.mjs";

const read=key=>JSON.parse(readFileSync("data/"+key+".json"));
const set="assets/stages/polar.pack",day="assets/stages/paris-light.pack";
const sky="assets/stages/polar-sky.pack",light="assets/stages/polar-light.pack";
const pack=o=>digest(JSON.stringify(o,(k,v)=>k==="_source"?undefined:v));
const note=".prov.yaml";
function stamp(path) {
  const doc=parseDocument(readFileSync(path+note,"utf8"));
  assert.deepEqual(doc.errors,[]);
  return doc;
}

function atmosphere(bytes) {
  const {seed,sfc32}=read("run"),{field:{sun},cloud}=read("polar");
  assert.equal(bytes.toString("ascii",0,4),"BLU1");
  assert.equal(bytes.readUInt32LE(4),cloud.width);
  assert.equal(bytes.readUInt32LE(8),cloud.width/4);
  assert.equal(bytes.length,16+cloud.width**2);
  assert.equal(bytes.readUInt32LE(12),crc32(bytes.subarray(16)),"Blue Passage sky checksum");
  return {settings:pack({seed,sfc32,sun,cloud}),image:digest(bytes)};
}

function signature(image) {
  const {seed,sfc32}=read("run");
  const {field,access,reflection,mean,kit,sections,arc,finish,calve,acting,vault}=read("polar");
  const {chunk_m}=read("stages");
  const settings=pack({seed,sfc32,field,access,reflection,mean,kit,sections,arc,finish,calve,acting,vault,chunk_m,
    gi:read("gi"),levels:read("world").field});
  return {settings,sky:image,stage:digest(readFileSync(set)),daylight:digest(readFileSync(day))};
}

export function validate(bytes) {
  const {field:{counts:[x,y,z],face},access:{across,along,disc,sky},
         reflection:{across:w,rows:h,sub}}=read("polar");
  const {reflection:{hide,show,rapid,tail},field:{steps},access:{from,span},vault,sections}=read("polar");
  const chunk=read("stages").chunk_m;
  const eyesTotal=2+(hide-from+rapid-show)/chunk+(tail-rapid)/steps[2]+(sections.at(-1)-tail)/(chunk/2);
  assert.equal(h*eyesTotal<=8192,true);
  const probes=x*y*z;
  const lanes=3*(read("gi").sh_order+1)**2+1;
  const size=probes*lanes+6*face*face*read("world").field.levels.length;
  const vertices=bytes.readUInt32LE(28);
  const lining=Math.ceil((vault.span[1]-vault.span[0])*across/span);
  assert(along+lining<=8192);
  const header=[size,across,along+lining,w,h,eyesTotal,vertices];
  const access=48+size*2,roof=access+4*across*along,mirror=roof+4*across*lining,detail=mirror+4*w*h*eyesTotal;
  assert.equal(bytes.length,detail+4*vertices,"incomplete Antarctic lighting");
  assert.equal(bytes.toString("ascii",0,4),"ICE2");
  for(const [i,n] of header.entries()) assert.equal(bytes.readUInt32LE((i+1)*4),n);
  const parts=[bytes.subarray(48,access),bytes.subarray(access,mirror),
               bytes.subarray(mirror,detail),bytes.subarray(detail)];
  for(const [i,part] of parts.entries()) assert.equal(bytes.readUInt32LE(32+i*4),crc32(part),"Polar CRC");
  for(let i=48;i<access;i+=2) assert(bytes.readUInt16LE(i)<0x7c00,"invalid half word");
  let covered=false,openWater=false;
  for(let i=0;i<probes;i++) {
    const sky=bytes.readUInt16LE(48+2*(probes*(lanes-1)+i));
    assert(sky<=0x3c00);
    covered||=sky===0;
    openWater||=sky>=0x3800;
  }
  assert(covered && openWater,"cave and open light must differ");
  const valid=n=>new Set(Array.from({length:n+1},(_,i)=>Math.round(i*255/n)));
  const sun=valid(disc),open=valid(sky);
  let dark=0,contact=0,clear=0;
  for(let i=access;i<roof;i+=4) {
    assert(sun.has(bytes[i])&&open.has(bytes[i+1])&&sun.has(bytes[i+2])&&sun.has(bytes[i+3]));
    if(!bytes[i]) dark++;
    if(bytes[i+1]<255) contact++;
    if(bytes[i]===255) clear++;
  }
  assert(dark && contact && clear,"incomplete lighting on ice");
  let rock=false,daylight=false,blue=false;
  for(let i=roof;i<mirror;i+=4) {
    rock||=bytes[i+3]<255/2;
    daylight||=bytes[i+3]===255;
    blue||=bytes[i+2]>2*bytes[i] && bytes[i+2]>255/4;
  }
  assert(rock && daylight && blue,"missing cavity or skylight in reflected ceiling");
  const eyes=new Set();
  for(let i=0;i<eyesTotal;i++) {
    const slice=bytes.subarray(mirror+i*w*h*4,mirror+(i+1)*w*h*4);
    let near=false,far=false,bright=false;
    for(let j=0;j<slice.length;j+=4) {
      near||=slice[j+3]<255;
      far||=slice[j+3]===255;
      bright||=slice[j+2]>255/2;
    }
    assert(near && far && bright,"missing ice or horizon in view "+i);
    eyes.add(digest(slice));
  }
  assert.equal(eyes.size,eyesTotal);
  let fixed=0,shade=0,lit=0;
  const light=new Set(Array.from({length:disc+1},(_,i)=>Math.round(i*254/disc)));
  for(let i=detail;i<bytes.length;i+=4) {
    if(bytes[i+3]===255) continue;
    assert(light.has(bytes[i+3]),"unrecognised solar sample");
    fixed++;
    if(!bytes[i+3]) shade++;
    if(bytes[i+3]===254) lit++;
  }
  assert(shade && lit && fixed<vertices);
  return {probes,paths:read("gi").paths*probes,access:across*along*(3*disc+sky),dark,contact,
    ceiling:lining*across*sub*sub,views:eyesTotal,reflected:w*h*eyesTotal*sub*sub,vertices,fixed,shade,lit};
}

export function current() {
  const scene=readFileSync(light);
  const origin=atmosphere(readFileSync(sky));
  assert.deepEqual(stamp(sky).get("bake_sha256")?.toJSON(),origin,"stale Blue Passage light");
  assert.deepEqual(stamp(light).get("bake_sha256")?.toJSON(),{...signature(origin.image),field:digest(scene)},
    "stale Blue Passage bake, run pnpm bake --stage 8");
  const stats=validate(scene);
  assert.equal(stats.vertices,checkPolar(readFileSync(set)).vertices);
  return stats;
}

export function bake() {
  const {vertices}=checkPolar(readFileSync(set));
  const jobs=String(process.env.HMH_BAKE_JOBS??Math.max(1,Math.floor(availableParallelism()/2)));
  const out="out/bake/polar-light.pack",dome="out/bake/polar-sky.pack";
  const run=(name,args)=>execFileSync("out/cpu/bake-"+name+(process.platform==="win32"?".exe":""),
      args,{stdio:"inherit"});
  mkdirSync("out/bake",{recursive:true});
  execFileSync("cmake",["--build","out/cpu","--target","bake-cirrus","bake-polar"],{stdio:"inherit"});
  run("cirrus",[dome,jobs]);
  const source=atmosphere(readFileSync(dome));
  const trace=signature(source.image);
  run("polar",[set,day,out,jobs,dome]);
  const bytes=readFileSync(out);
  const stats=validate(bytes);
  assert.equal(stats.vertices,vertices);
  console.log("Blue Passage lighting",stats);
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

if(import.meta.main) console.log("Blue Passage lighting",current());
