import {readFileSync} from "node:fs";
import {crc32} from "node:zlib";
import test from "node:test";
import assert from "node:assert/strict";
import {current,validate} from "../../tools/bake/miami.mjs";

test("Riptide Radio bakes real shadows and occluded receivers from this kit",()=>{
  const {ground,shaded,blocked}=current();
  assert(shaded>0 && shaded<ground && blocked>0 && blocked<ground);
});
test("the receiver, mirror and probe planes have independent integrity checks",()=>{
  const bytes=readFileSync("assets/stages/miami-light.pack");
  const stop=36+8*bytes.readUInt32LE(4);
  const sheet=stop+4*bytes.readUInt32LE(8)*bytes.readUInt32LE(12);
  bytes[sheet]^=1;
  assert.throws(()=>validate(bytes),/reflection sheet/);
  bytes[sheet]^=1;
  bytes[36]^=1;
  assert.throws(()=>validate(bytes),/glossy/);
  bytes[36]^=1;
  bytes[stop]=1;
  assert.throws(()=>validate(bytes),/sun plane/);
  bytes.writeUInt32LE(crc32(bytes.subarray(stop,sheet)),20);
  assert.throws(()=>validate(bytes),/subpixel/);
});
test("reflected hulls and rescue stations retain a clean filter guard",()=>{
  const bytes=readFileSync("assets/stages/miami-light.pack");
  const sheet=bytes.length-4*bytes.readUInt32LE(24)*bytes.readUInt32LE(28);
  bytes[sheet]=255;
  bytes.writeUInt32LE(crc32(bytes.subarray(sheet)),32);
  assert.throws(()=>validate(bytes),/premultiplied/);
  bytes[sheet+3]=255;
  bytes.writeUInt32LE(crc32(bytes.subarray(sheet)),32);
  assert.throws(()=>validate(bytes),/clipped/);
});
