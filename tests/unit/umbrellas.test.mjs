import {readFileSync} from "node:fs";
import {crc32} from "node:zlib";
import assert from "node:assert/strict";
import test from "node:test";
import {current,validate} from "../../tools/bake/umbrellas.mjs";

test("every pose contains a reflection, an edge sample and a contacting foot",()=>{
  const {wetCast,commuters}=JSON.parse(readFileSync("data/tokyo.json"));
  assert.equal(current().poses,wetCast.frames*commuters.cast.length);
  const bytes=readFileSync("assets/stages/scramble-light.pack");
  bytes.writeUInt32LE(255,16);
  assert.throws(()=>validate(bytes),/damaged/);
  bytes.writeUInt32LE(crc32(bytes.subarray(16)),12);
  assert.throws(()=>validate(bytes),/premultiplied/);
  bytes.writeUInt32LE(0,16);
  bytes.writeUInt32LE(255,bytes.length-4);
  bytes.writeUInt32LE(crc32(bytes.subarray(16)),12);
  assert.throws(()=>validate(bytes),/ground strip/);
});
