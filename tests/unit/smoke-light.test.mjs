import {readFileSync} from "node:fs";
import {crc32} from "node:zlib";
import test from "node:test";
import assert from "node:assert/strict";
import {current,validate} from "../../tools/bake/australia.mjs";

test("the stock route receives sunlight and contact from the latest kit and atmosphere",()=>{
  const {ground,shaded,blocked}=current();
  assert(shaded>0 && shaded<ground && blocked>0 && blocked<ground);
});

test("the light reader rejects damage, depth ambiguity and invalid visibility counts",()=>{
  const file=readFileSync("assets/stages/australia-light.pack");
  const stop=24+8*file.readUInt32LE(4);
  const damaged=Buffer.from(file);
  damaged[24]^=1;
  assert.throws(()=>validate(damaged),/probes/);
  damaged.writeUInt16LE(0x4800,24);
  damaged.writeUInt32LE(crc32(damaged.subarray(24,stop)),16);
  assert.throws(()=>validate(damaged),/depth guard/);
  file[stop]=1;
  assert.throws(()=>validate(file),/sun plane/);
  file.writeUInt32LE(crc32(file.subarray(stop)),20);
  assert.throws(()=>validate(file),/subpixel/);
});
