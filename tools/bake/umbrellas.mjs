import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync,readFileSync,renameSync,writeFileSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {path,streams} from "../stages/tokyo/actors.mjs";
import {digest} from "./fingerprint.mjs";

const read=id=>JSON.parse(readFileSync("data/"+id+".json"));
const target="assets/stages/scramble-light.pack";
const file=target+".prov.yaml";

function signature() {
  const {field,look,wetCast,mirror,motion}=read("tokyo");
  const settings=JSON.stringify({field,look,wetCast,mirror,motion,gi:read("gi"),
    run:read("run"),gates:read("hazards").tokyo},(k,v)=>k==="_source"?undefined:v);
  const poses=Object.fromEntries(streams.map(id=>[id,digest(readFileSync(path(id)))]));
  return {...poses,settings:digest(settings)};
}

export function validate(bytes) {
  const {mirror,wetCast:{contactRows,frames}}=read("tokyo");
  const {cols,columns,rows,tiles}=mirror;
  const width=cols*columns,height=rows*tiles/columns;
  assert.equal(bytes.length,16+width*height*4);
  assert.equal(bytes.toString("ascii",0,4),"HMC1");
  assert.deepEqual([bytes.readUInt32LE(4),bytes.readUInt32LE(8)],[width,height]);
  assert.equal(bytes.readUInt32LE(12),crc32(bytes.subarray(16)),"damaged wet season");
  const cell=rows/streams.length;
  for(let k=0;k<streams.length*frames;++k) {
    let reach=false,centre=false,edge=false;
    const first=(k%columns)*cols+Math.floor(k/columns)*width*cell;
    for(let y=0;y<cell;++y) for(let x=0;x<cols;++x) {
      const i=16+4*(first+width*y+x);
      const a=bytes[i+3],rgb=bytes[i]|bytes[i+1]|bytes[i+2];
      if(y<cell-contactRows) {
        assert(bytes[i]<=a && bytes[i+1]<=a && bytes[i+2]<=a,"non-premultiplied crossing");
        centre ||= a===255 && rgb>0;
        edge ||= a>0 && a<255;
      } else {
        assert(!rgb,"colour in ground strip");
        reach ||= a>0;
      }
    }
    assert(reach && centre && edge,"incomplete cast sample "+k);
  }
  return {poses:frames*streams.length,width,height};
}

export function current() {
  const data=readFileSync(target);
  const doc=parseDocument(readFileSync(file,"utf8"));
  assert.deepEqual(doc.errors,[]);
  assert.deepEqual(doc.get("bake_sha256")?.toJSON(),{...signature(),field:digest(data)},"stale cast lighting");
  return validate(data);
}

export function bake() {
  const inputs=signature(),doc=parseDocument(readFileSync(file,"utf8"));
  assert.deepEqual(doc.errors,[]);
  const jobs=process.env.HMH_BAKE_JOBS ?? Math.max(1,Math.floor(availableParallelism()/2));
  const out="out/bake/scramble-light.pack";
  mkdirSync("out/bake",{recursive:true});
  execFileSync("cmake",["--build","out/cpu","--target","bake-umbrellas"],{stdio:"inherit"});
  execFileSync("out/cpu/bake-umbrellas"+(process.platform==="win32"?".exe":""),
    [...streams.map(path),out,String(jobs)],{stdio:"inherit"});
  assert.deepEqual(signature(),inputs,"rig changed during wet crossing solve");
  const bytes=readFileSync(out);
  validate(bytes);
  doc.set("bake_sha256",{...inputs,field:digest(bytes)});
  writeFileSync(out+".prov.yaml",doc.toString({lineWidth:0}));
  renameSync(out,target);
  renameSync(out+".prov.yaml",file);
}
if(import.meta.main) {
  if(process.argv.includes("--bake")) bake();
  console.log("Wet crossings",current());
}
