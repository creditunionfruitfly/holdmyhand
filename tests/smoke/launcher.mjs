import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { existsSync, mkdirSync } from "node:fs";
import { resolve } from "node:path";
import { once } from "node:events";
import { chromium } from "playwright";
import { hardware, read } from "../../tools/engine/metrics.mjs";

const cwd=resolve(process.env.HMH_REVIEW ?? "out/paris-review");
const exe=resolve(cwd,"Runtime/Google Chrome for Testing.app/Contents/MacOS/Google Chrome for Testing");
const {width,height}=read("stages").view;
const output=resolve(cwd,"evidence/launcher");
mkdirSync(output,{recursive:true});
const app=spawn("./HoldMyHand.app/Contents/MacOS/HoldMyHand",["--serve-only"],{cwd,stdio:["ignore","pipe","inherit"]});
const exit=once(app,"exit");
let browser;
try {
  const entry=await Promise.race([
    once(app.stdout,"data").then(([chunk])=>chunk.toString().trim()),
    exit.then(()=>{throw Error("preview could not listen");})
  ]);
  const url=new URL(".",entry).href;
  assert.equal(entry,url+"?scene=finale&preload=audio");
  assert.match(url,/^http:\/\/127\.0\.0\.1:\d+\/holdmyhand\/$/);
  for(const name of ["preview.json","AGENTS.md","%2e%2e/preview.json","src/platform/web/boot.mjs","timing.mjs"])
    assert.equal((await fetch(url+name)).status,404);
  const head=await fetch(url+"holdmyhand.wasm",{method:"HEAD"});
  assert.equal(head.headers.get("content-type"),"application/wasm");
  assert(Number(head.headers.get("content-length"))>0);
  assert.equal((await head.arrayBuffer()).byteLength,0);
  const version=await (await fetch(url+"version.json")).json();
  const errors=[],prints=[];
  browser=await chromium.launch({executablePath:existsSync(exe)?exe:chromium.executablePath(),
    args:["--mute-audio","--enable-gpu"]});
  const page=await browser.newPage({viewport:{width,height}});
  page.on("pageerror",e=>errors.push(e.message));
  page.on("console",m=>{if(m.type()==="error") errors.push(m.text());});
  page.on("request",r=>{if(!r.url().startsWith(url))errors.push(r.url());});
  await page.addInitScript(()=>{
    window.playbacks=0;
    const start=AudioBufferSourceNode.prototype.start;
    AudioBufferSourceNode.prototype.start=function(...p){
      ++window.playbacks;
      return start.apply(this,p);
    };
  });
  page.on("request",r=>{if(r.url().endsWith(".wav")) prints.push(r.url());});
  await page.goto(entry);
  const wait=async expr=>{
    await page.waitForFunction("window.holdMyHand?.message || ("+expr+")");
    const s=await page.evaluate(()=>holdMyHand);
    assert(!s.message,s.message);
    return s;
  };
  const ready=await wait("window.holdMyHand?.settled");
  console.log(version.commit,hardware(ready.capabilities),ready.quality,ready.width,ready.height);
  assert.equal(ready.state,"ready");
  assert.equal(ready.journey,true);
  assert(ready.sahara && ready.tokyo && ready.miami && ready.australia && ready.neva && ready.polar && ready.finale && !ready.practice);
  const {placements,temple,sahara,tokyo,miami,australia,neva,polar,flight}=read("hazards");
  assert.equal(ready.count,[temple,sahara,tokyo,miami,australia,neva,polar,flight].reduce((sum,s)=>sum+s.crossings.length,placements.length));
  assert.equal(ready.soundReady,true);
  assert.equal(ready.audio,"off");
  const files=prints.length;
  assert(files && files===new Set(prints).size);
  assert.equal(await page.evaluate(()=>playbacks),0);
  const names=["paris","temple","sahara","tokyo","miami","australia","neva","polar","sky","station"];
  assert(!await page.locator("#practice").isVisible());
  await page.locator("#choose").click();
  assert.deepEqual(await page.locator("#destinations button:enabled").evaluateAll(buttons=>buttons.map(b=>b.dataset.start)),names);
  await page.screenshot({path:output+"/map.png"});
  await page.keyboard.press("Escape");
  // The selected route carries a single continuous ambient bed.
  for (const stage of ["paris","temple","sahara","tokyo","miami"])
    assert(prints.includes(url+"assets/audio/"+stage+"-motion.wav"));
  assert(prints.includes(url+"assets/audio/australia-crossings.wav"));
  assert(prints.includes(url+"assets/audio/neva-river.wav"));
  assert(prints.includes(url+"assets/audio/polar-floes.wav"));
  assert(prints.includes(url+"assets/audio/flight-chute.wav"));
  assert(prints.includes(url+"assets/audio/flight-breeze.wav"));
  for (const id of ["sky","station","return"])
    assert(prints.some(file=>file.startsWith(url+"assets/audio/"+id+"-")));
  for (const shorter of ["paris-quay","temple-water","sahara-wind","tokyo-rain","miami-coast","australia-air","neva-night","polar-shelf"])
    assert(!prints.includes(url+"assets/audio/"+shorter+".wav"));
  assert((await page.locator("#go").innerText()).toLowerCase().includes(read("strings").tour.journey.toLowerCase()));
  await page.screenshot({path:output+"/home.png"});
  await page.keyboard.press("m");
  await wait("holdMyHand.hand==='right' && holdMyHand.settled");
  await page.locator("#go").press("Enter");
  await wait("holdMyHand.visible && holdMyHand.tick");
  assert.equal(prints.length,files);
  assert.equal(await page.evaluate(()=>holdMyHand.audio),"enabled");
  assert(await page.evaluate(()=>playbacks>0));
  await page.keyboard.down("ArrowLeft");
  await wait("holdMyHand.positioned");
  await page.keyboard.up("ArrowLeft");
  await page.screenshot({path:output+"/run.png"});
  await page.keyboard.press("Escape");
  await wait("holdMyHand.state==='paused' && holdMyHand.settled");
  await page.keyboard.press("r");
  await wait("holdMyHand.state==='running' && holdMyHand.runnerX===0");
  await page.keyboard.press("Escape");
  await wait("holdMyHand.state==='paused' && holdMyHand.settled");
  await page.locator("#audible").uncheck();
  await page.reload();
  const muted=await wait("holdMyHand.state==='ready' && holdMyHand.settled");
  assert.equal(muted.soundReady,false);
  assert.equal(muted.audio,"off");
  assert.equal(prints.length,files);
  for(const [index,id] of names.entries()) {
    await page.locator("#choose").click();
    await page.locator('[data-start="'+id+'"]').click();
    const s=await wait("holdMyHand.state==='running' && holdMyHand.tick>0");
    assert(!s.practice && !s.score && s.startAt===id && s.origin===index+1);
    assert.equal(s.stage,names[Math.max(0,index-1)]);
    if(index>0) await wait("holdMyHand.stage==='"+id+"'");
    await page.screenshot({path:output+"/"+id+".png"});
    await page.keyboard.press("Escape");
    await wait("holdMyHand.state==='paused' && holdMyHand.settled");
    await page.locator("#home").click();
    await wait("holdMyHand.state==='ready' && holdMyHand.settled && !holdMyHand.tick");
  }
  assert.equal(prints.length,files);
  assert.deepEqual(errors,[]);
  console.log("Loopback, asset boundary, sound, swap, steer, pause, restart, every Start At and return to Paris passed");
} finally {
  await browser?.close();
  app.kill();
  await exit;
}
