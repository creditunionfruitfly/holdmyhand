// The flight out and the harder reprise share one planet, deck and city.
import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync,readFileSync,writeFileSync,renameSync} from "node:fs";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {digest} from "./fingerprint.mjs";

const read=key=>JSON.parse(readFileSync("data/"+key+".json"));
const path="assets/stages/flight-sky.pack",note=".prov.yaml";

function signature() {
  const {volume,maps}=read("atmosphere");
  const {seed,sfc32}=read("run");
  const options=JSON.stringify({volume,maps,seed,sfc32},(key,v)=>key==="_source"?undefined:v);
  return {settings:digest(options),volume:digest(readFileSync("tools/bake/cloudbank.cpp")),
          atlas:digest(readFileSync("tools/bake/flight.py"))};
}

function stamp() {
  const doc=parseDocument(readFileSync(path+note,"utf8"));
  assert.deepEqual(doc.errors,[]);
  return doc;
}

export function validate(bytes) {
  const {side}=read("atmosphere").volume;
  const span=4*(4*side*side-1)/3;
  assert.equal(bytes.length,24+3*span);
  assert.equal(bytes.toString("ascii",0,4),"ARC1");
  assert.equal(bytes.readUInt32LE(4),side);
  assert.equal(bytes.readUInt32LE(8),span);
  const areas=[];
  for(let k=0;k<3;++k) {
    const layer=bytes.subarray(24+k*span,24+(k+1)*span);
    assert.equal(crc32(layer),bytes.readUInt32LE(12+4*k),"Incomplete flight atlas");
    const last=span-4;
    assert(layer[last] && layer[last+1],"Unlit deck");
    const alpha=layer[last+3];
    assert(alpha>0 && alpha<255,"Missing water or weather mask");
    areas.push(alpha);
    // All four channels of the bank are linear. Its first moment cannot
    // exceed the integral. Colour maps store a square root, except alpha.
    if(k===1)
      for(let j=0;j<span;j+=4) assert(layer[j+2]<=layer[j+3]+1,"Invalid cloud height");
  }
  assert(areas[0]>areas[2],"Missing river");
  return {side,levels:1+Math.log2(side),masks:areas};
}

export function current() {
  const atlas=readFileSync(path);
  const stats=validate(atlas);
  assert.deepEqual(stamp().get("bake_sha256")?.toJSON(),{...signature(),image:digest(atlas)},
                   "Stale descent atlas. Run pnpm bake --stage 9");
  return stats;
}

export function bake() {
  const out="out/bake/flight-sky.pack",bank="out/bake/flight-clouds.rgba";
  mkdirSync("out/bake",{recursive:true});
  const inputs=signature();
  const win=process.platform==="win32";
  const run=(name,...args)=>execFileSync(name,args,{stdio:"inherit"});
  run("cmake","--build","out/cpu","--target","bake-cloudbank");
  run("out/cpu/bake-cloudbank"+(win?".exe":""),bank);
  run(process.env.HMH_PYTHON??(win?"python":"python3"),"tools/bake/flight.py",bank,out);
  const bytes=readFileSync(out);
  console.log("Flight",validate(bytes));
  assert.deepEqual(signature(),inputs,"Changed the sky during the bake");
  const doc=stamp();
  doc.set("bake_sha256",{...inputs,image:digest(bytes)});
  writeFileSync(out+note,doc.toString({lineWidth:0}));
  renameSync(out,path);
  renameSync(out+note,path+note);
}

if(import.meta.main) console.log("Flight",current());
