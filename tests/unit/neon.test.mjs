import {readFileSync} from "node:fs";
import {crc32} from "node:zlib";
import test from "node:test";
import assert from "node:assert/strict";
import {current,validate} from "../../tools/bake/tokyo.mjs";

test("the wet street was traced from the current district with every virtual eye",()=>{
  const {mirror}=JSON.parse(readFileSync("data/tokyo.json"));
  const light=current();
  assert.equal(light.eyes,mirror.tiles);
  assert.equal(light.reflected,mirror.tiles*mirror.rows*mirror.cols*mirror.taps**2);
});

test("reject damaged probes and bad range even on a correctly hashed sheet",()=>{
  const pack=readFileSync("assets/stages/tokyo-light.pack");
  const start=32+8*pack.readUInt32LE(4), end=start+4*pack.readUInt32LE(24);
  pack[32]^=1;
  assert.throws(()=>validate(pack),/damaged Tokyo light/);
  pack[32]^=1;
  pack[start]^=1;
  assert.throws(()=>validate(pack),/damaged counter lighting/);
  pack[start]^=1;
  pack.writeUInt16LE(0,pack.length-2);
  assert.throws(()=>validate(pack),/damaged city reflections/);
  pack.writeUInt32LE(crc32(pack.subarray(end)),20);
  assert.throws(()=>validate(pack),/invalid reflected depth/);
  pack[start+3]=255;
  pack.writeUInt32LE(crc32(pack.subarray(start,end)),28);
  assert.throws(()=>validate(pack),/invalid shop return/);
});
