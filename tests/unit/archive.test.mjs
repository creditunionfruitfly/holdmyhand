import assert from "node:assert/strict";
import { test } from "node:test";
import { deflateSync } from "node:zlib";
import { hostedPack,unpack,stageFiles } from "../../src/platform/web/archive.mjs";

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

test("a complete hosted pack bypasses the network stream and counts its decoded length once", async t=>{
  const raw = Buffer.from("stages/bridge".repeat(8192));
  const packed = deflateSync(raw);
  const progress=[];
  const fetch=t.mock.method(globalThis,"fetch",async()=>{
    const response=new Response(packed,{headers:{"Content-Encoding":"gzip","Content-Length":"1"}});
    // A transfer encoding can give a different wire length. The browser already removed it.
    Object.defineProperty(response,"body",{get(){throw Error("Read the complete transfer first");}});
    return response;
  });
  const url=new URL("https://example.org/sub/bridge.pack.dfl");
  const data=await hostedPack(url,"bridge.pack",raw.length,n=>progress.push(n));
  assert.deepEqual(Buffer.from(data),raw);
  assert.deepEqual(progress,[raw.length]);
  assert.equal(fetch.mock.callCount(),1);
});

test("a short or corrupt hosted transfer retries only that pack, without repeating progress", async t=>{
  const raw=Buffer.from("run".repeat(1024));
  const packed=deflateSync(raw);
  const path="assets/stages/paris.pack";
  const url=new URL("https://example.org/sub/"+path+".dfl");
  const failures=[
    ()=>new Response(packed.subarray(0,-1)),
    ()=>new Response(packed,{headers:{"Content-Length":String(packed.length+1)}}),
    ()=>new Response(new Uint8Array()),
    ()=>new Response(null,{status:502}),
    ()=>{throw Error("Disconnected");}
  ];
  for(const interrupted of failures){
    const requests=[],progress=[];
    const fetch=t.mock.method(globalThis,"fetch",async(target,options)=>{
      requests.push([target.href,options?.cache]);
      return requests.length===1 ? interrupted() : new Response(packed);
    });
    assert.deepEqual(Buffer.from(await hostedPack(url,path,raw.length,n=>progress.push(n))),raw);
    assert.deepEqual(requests,[[url.href,undefined],[url.href+"?retry=1","no-store"]]);
    assert.deepEqual(progress,[raw.length]);
    assert.equal(url.search,"");
    fetch.mock.restore();
  }
});

test("a persistent delivery error names the file and never commits partial progress", async t=>{
  const bad=deflateSync(Buffer.from("short")).subarray(0,-2);
  const fetch=t.mock.method(globalThis,"fetch",async()=>new Response(bad));
  const url=new URL("https://example.org/sub/broken.pack.dfl");
  const progress=[];
  await assert.rejects(hostedPack(url,"broken.pack",5,n=>progress.push(n)),/Could not load broken\.pack/);
  assert.deepEqual(progress,[]);
  assert.equal(fetch.mock.callCount(),2);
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
