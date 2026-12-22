import assert from "node:assert/strict";
import { test } from "node:test";
import { deflateSync } from "node:zlib";
import { unpack,stageFiles } from "../../src/platform/web/archive.mjs";

test("raw and deflated review assets give the player identical bytes", async () => {
  const print = Buffer.from("Hold my hand\0".repeat(8192));
  const packed = deflateSync(print);
  for (const [bytes, size] of [[print, undefined],[packed, print.length]]) {
    let done=0;
    const data = await unpack(new Response(bytes), "demo", size,n=>{done+=n;});
    if (size) assert.equal(done,size);
    assert.deepEqual(Buffer.from(data), print);
  }
  await assert.rejects(unpack(new Response(null,{status:404}),"absent"), /Missing/);
  await assert.rejects(unpack(new Response(packed),"demo",0), /Invalid/);
  await assert.rejects(unpack(new Response(packed),"demo",print.length-1), /Oversized/);
  await assert.rejects(unpack(new Response(packed),"demo",print.length+1), /Short/);
  await assert.rejects(unpack(new Response(packed.subarray(0,-1)),"demo",print.length));
});

test("touch staging releases source files in order, retaining only the groom for worker setup", async t=>{
  const hair="assets/character/her.hair.bin";
  const paths=["assets/stages/paris.pack",hair,"assets/stages/flight.pack"];
  const files=new Map(),done=[];
  const runtime={FS:{
    writeFile(path,bytes,{canOwn}) { assert(canOwn); files.set(path.slice(1),bytes); },
    unlink(path) { assert(files.delete(path.slice(1))); }
  }};
  let busy=false;
  t.mock.method(globalThis,"fetch",async url=>{
    assert(!busy);
    busy=true;
    await Promise.resolve();
    busy=false;
    return new Response(url.pathname);
  });
  await stageFiles(runtime,paths,(n,total)=>done.push(n/total),true);
  assert.deepEqual(done,[0,1/3,2/3,1]);
  assert.deepEqual([...files.keys()],paths);
  const initial=files.get(paths[0]);
  runtime.consumePack(paths[0]);
  assert.equal(initial.length,0);
  assert.throws(()=>runtime.consumePack(paths[0]),/Unstaged/);
  runtime.releasePacks();
  assert.deepEqual([...files.keys()],[hair]);
  assert(new TextDecoder().decode(files.get(hair)).endsWith(hair));
  runtime.consumePack(hair);
  assert.equal(files.size,0);
});
