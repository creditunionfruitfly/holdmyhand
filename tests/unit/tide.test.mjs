import {readFileSync} from "node:fs";
import {crc32} from "node:zlib";
import test from "node:test";
import assert from "node:assert/strict";
import {current,validate} from "../../tools/bake/miami.mjs";

test("Riptide Radio bakes real shadows and occluded receivers from this kit",()=>{
  const {ground,shaded,blocked}=current();
  assert(shaded>0 && shaded<ground && blocked>0 && blocked<ground);
});
test("the receiver and probe planes have independent integrity checks",()=>{
  const bytes=readFileSync("assets/stages/miami-light.pack");
  const stop=24+8*bytes.readUInt32LE(4);
  bytes[24]^=1;
  assert.throws(()=>validate(bytes),/glossy/);
  bytes[24]^=1;
  bytes[stop]=1;
  assert.throws(()=>validate(bytes),/sun plane/);
  bytes.writeUInt32LE(crc32(bytes.subarray(stop)),20);
  assert.throws(()=>validate(bytes),/subpixel/);
});
