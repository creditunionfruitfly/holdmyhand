import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {mkdirSync,readFileSync,writeFileSync,renameSync} from "node:fs";
import {availableParallelism} from "node:os";
import {crc32} from "node:zlib";
import {parseDocument} from "yaml";
import {digest} from "./fingerprint.mjs";

const read=k=>JSON.parse(readFileSync("data/"+k+".json"));
const scene="assets/stages/flight.pack",path="assets/stages/flight-light.pack",note=".prov.yaml";

function signature() {
  const {day:{sun,direct,up,down},limb:{key,beam,earthshine,darkSky,axis}}=read("daybreak");
  const {kit,mean,collar,shield}=read("flight");
  const {capture}=read("afterglow");
  const {seed,sfc32}=read("run");
  const {depth}=read("hazards").flight;
  const settings={capture,kit,mean,collar,shield,sun,direct,up,down,key,beam,earthshine,darkSky,axis,
                  seed,sfc32,depth,transport:read("gi")};
  return {settings:digest(JSON.stringify(settings,(k,v)=>k==="_source"?undefined:v)),
          scene:digest(readFileSync(scene)),integrator:digest(readFileSync("tools/bake/orrery.cpp"))};
}
function stamp() {
  const doc=parseDocument(readFileSync(path+note,"utf8"));
  assert.deepEqual(doc.errors,[]);
  return doc;
}

export function validate(field,world=readFileSync(scene)) {
  const {capture:{columns,rows,levels,samples,disc}}=read("afterglow");
  assert.equal(world.toString("ascii",0,8),"SCENE001");
  const vertices=world.readUInt32LE(24);
  const offset=28;
  const cut=offset+vertices*4,strip=columns*rows*levels;
  assert.equal(field.length,cut+strip,"Truncated flight light");
  assert.equal(field.toString("ascii",0,4),"ORR1");
  for(const [i,n] of [columns,rows,levels,vertices].entries())
    assert.equal(field.readUInt32LE(4+i*4),n);
  assert.equal(crc32(field.subarray(offset,cut)),field.readUInt32LE(20),"Hatch illumination");
  assert.equal(crc32(field.subarray(cut)),field.readUInt32LE(24),"Direct grip illumination");
  const lane=field.subarray(cut);
  for(let l=0;l<levels;l++) {
    let umbra=false,lit=false,soft=false;
    for(let i=l;i<strip;i+=levels) {
      if(lane[i]===0) lit=true;
      else if(lane[i]===255) umbra=true;
      else soft=true;
    }
    assert(umbra&&lit&&soft,"A missing collar shadow at height "+l);
  }

  // A photovoltaic quad has every corner inside a runner. Sampling only
  // the vertices yields black panels despite a fully illuminated interior.
  // Read the index buffer to check every submitted cell on both faces.
  let p=32;
  for(let i=0;i<world.readUInt32LE(8);++i) p+=world.readUInt32LE(p)+4+68;
  const draws=world.readUInt32LE(12),table=p;
  p+=draws*40;
  const materials=[];
  for(let i=0;i<world.readUInt32LE(16);++i) {
    const n=world.readUInt32LE(p);
    materials.push(world.toString("utf8",p+4,p+4+n));
    p+=4+n+64;
  }
  p+=vertices*64;
  const wings=new Set();
  for(let k=0;k<draws;k++) {
    const at=table+k*40;
    const tag=materials[world.readUInt32LE(at+4)];
    if(tag!=="Flight Cell" && tag!=="Flight Amber") continue;
    const start=world.readUInt32LE(at+8),count=world.readUInt32LE(at+12);
    for(let j=start;j<start+count;j+=3) {
      let lit=0;
      for(let r=0;r<3;++r) {
        const id=world.readUInt32LE(p+(j+r)*4);
        assert(id<vertices);
        wings.add(id);
        lit+=field[offset+4*id]+field[offset+4*id+1]+field[offset+4*id+2];
      }
      assert(lit>0,"Black panel on "+tag);
    }
  }
  assert(wings.size);
  return {vertices,cells:wings.size,paths:vertices*samples,direct:(vertices+strip)*disc};
}

export function current() {
  const bytes=readFileSync(path);
  const stats=validate(bytes);
  assert.deepEqual(stamp().get("bake_sha256")?.toJSON(),{...signature(),light:digest(bytes)},
                   "Stale station lighting. Run pnpm bake --stage 10");
  return stats;
}
export function bake() {
  const out="out/bake/flight-light.pack";
  const inputs=signature();
  mkdirSync("out/bake",{recursive:true});
  execFileSync("cmake",["--build","out/cpu","--target","bake-orrery"],{stdio:"inherit"});
  execFileSync("out/cpu/bake-orrery"+(process.platform==="win32"?".exe":""),
    [scene,out,String(availableParallelism())],{stdio:"inherit"});
  const bytes=readFileSync(out);
  console.log("Orbital return",validate(bytes));
  assert.deepEqual(inputs,signature(),"Light inputs changed during tracing");
  const doc=stamp();
  doc.set("bake_sha256",{...inputs,light:digest(bytes)});
  writeFileSync(out+note,doc.toString({lineWidth:0}));
  renameSync(out,path);
  renameSync(out+note,path+note);
}
if(import.meta.main) console.log("Orbital return",current());
