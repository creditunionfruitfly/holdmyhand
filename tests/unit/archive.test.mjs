import assert from "node:assert/strict";
import { test } from "node:test";
import { deflateSync } from "node:zlib";
import { unpack } from "../../src/platform/web/archive.mjs";

test("raw and deflated review assets give the player identical bytes", async () => {
  const print = Buffer.from("Hold my hand\0".repeat(8192));
  const packed = deflateSync(print);
  for (const [bytes, size] of [[print, undefined],[packed, print.length]]) {
    const data = await unpack(new Response(bytes), "demo", size);
    assert.deepEqual(Buffer.from(data), print);
  }
  await assert.rejects(unpack(new Response(null,{status:404}),"absent"), /Missing/);
  await assert.rejects(unpack(new Response(packed),"demo",0), /Invalid/);
  await assert.rejects(unpack(new Response(packed),"demo",print.length-1), /Oversized/);
  await assert.rejects(unpack(new Response(packed),"demo",print.length+1), /Short/);
  await assert.rejects(unpack(new Response(packed.subarray(0,-1)),"demo",print.length));
});
