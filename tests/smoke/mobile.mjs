// Chromium touch input on a hardware adapter. Drive the real controls with
// two fingers. Only the presentation clock is virtual, as in course.mjs.
import assert from "node:assert/strict";
import { mkdirSync,writeFileSync } from "node:fs";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { hardware,read,routeInfo } from "../../tools/engine/metrics.mjs";
import { player } from "./route.mjs";

const option=key=>process.argv.includes("--"+key);
const live=option("live"), full=option("full"), bc=option("bc"), audio=option("audio");
const {hz,paris}=read("run"), {crossings,smoke,number}=routeInfo("finale");
const out=process.env.HMH_EVIDENCE ?? "out/smoke/mobile";
mkdirSync(out,{recursive:true});
const site=live ? {url:"https://creditunionfruitfly.github.io/holdmyhand/"} :
  await serve({folder:process.env.HMH_SITE,prefix:"/holdmyhand/base-check/"});
const browser=await chromium.launch({args:["--enable-gpu","--mute-audio"]});
const portrait={width:390,height:844}, landscape={width:844,height:390};
const context=await browser.newContext({hasTouch:true,isMobile:true,deviceScaleFactor:2,viewport:portrait});
const page=await context.newPage();
const session=await context.newCDPSession(page);
const errors=[],assets=[],states=[];
const fail=reason=>{ console.error(reason);errors.push(reason); };
page.on("console",m=>{ if(m.type()==="error") fail(m.text()); });
page.on("pageerror",e=>fail(e.message));
page.on("response",r=>{ if(r.status()>=400) fail(r.url()); });
page.on("requestfailed",r=>fail(r.url()));
page.on("request",r=>{
  if(!r.url().startsWith(site.url)) fail("Escaped base "+r.url());
  if(r.url().includes("/assets/")) assets.push(r.url());
});

await player(page,read,"touch");
await page.addInitScript(({hz,bc})=>{
  if (!bc) {
    // Hide the optional adapter feature. The player must request a real
    // device without it. WebGPU validation still checks every upload.
    const has=GPUSupportedFeatures.prototype.has;
    GPUSupportedFeatures.prototype.has=function(key) {
      return key!=="texture-compression-bc" && has.call(this,key);
    };
  }
  const play=AudioBufferSourceNode.prototype.start;
  window.plays={mono:0,stereo:0};
  AudioBufferSourceNode.prototype.start=function(...args){
    const result=play.apply(this,args);
    if(this.buffer) ++plays[this.buffer.numberOfChannels===1?"mono":"stereo"];
    return result;
  };
  const raf=requestAnimationFrame.bind(window);
  window.requestAnimationFrame=fn=>{
    if(fn.name!=="draw" || window.holdMyHand?.scene!=="play") return raf(fn);
    window.drawFrame=fn;
    return 0;
  };
  let time=0;
  window.advance=async(n=1)=>{
    while(n-->0) {
      await window.drawFrame(time++*1000/hz);
      if(holdMyHand.message) throw Error(holdMyHand.message);
    }
    return holdMyHand;
  };
},{hz,bc});
const get=()=>page.evaluate(()=>holdMyHand);
const step=n=>page.evaluate(n=>window.advance(n),n);
const settle=()=>page.evaluate(async()=>{
  do { await advance(); } while(!holdMyHand.settled);
  return holdMyHand;
});
const snap=async name=>{
  const s=await get();
  states.push({name,...s,playbacks:await page.evaluate(()=>window.plays)});
  writeFileSync(out+"/states.json",JSON.stringify({states,errors},null,2));
  console.log(name,s.state,s.stage,s.tick,s.score,s.audio);
  await page.screenshot({path:out+"/"+name+".png"});
};
const tap=id=>page.locator(id).tap();
const rotate=async view=>{
  await page.setViewportSize(view);
  await page.waitForFunction(v=>holdMyHand.portrait===v,view===portrait);
};
const dispatch=(type,...touchPoints)=>session.send("Input.dispatchTouchEvent",{type,touchPoints});
const point=async (a,id)=>{
  const {x,y,width,height}=await page.locator('[data-touch="'+a+'"]').boundingBox();
  assert(width>=44 && height>=44);
  return {x:x+width/2,y:y+height/2,id};
};
const held=()=>page.locator("#thumbs .held").evaluateAll(els=>els.map(e=>e.dataset.touch));
const slots=()=>page.locator("#destinations button:enabled").count();

async function tour() {
  const points={};
  for(const a of ["left","right","jump","slide"]) points[a]=await point(a,a==="left"||a==="right"?1:2);
  let x=0,key="",s=await step(),last="";
  const seen=new Set();
  while(s.state==="running" && (full || s.reached===1)) {
    if(s.tick>smoke.ticks) throw Error("Journey did not finish");
    if(s.visible && !seen.has(s.stage)) {
      seen.add(s.stage);
      await snap(s.stage);
      if(s.inFlight) assert.equal(await page.locator('[data-touch="jump"]').innerText(),read("strings").tour.flare);
    }
    // Stop at the next change in intended input. Send browser touches
    // outside the page. Never write a game action, progress or result.
    const next=await page.evaluate(async ({x,key})=>{
      const {stage,reached}=holdMyHand;
      while(holdMyHand.state==="running" && stage===holdMyHand.stage && reached===holdMyHand.reached) {
        const intent=window.nextTouch(holdMyHand);
        if(intent.x!==x || intent.key!==key) return intent;
        await advance();
      }
    },{x,key});
    if(next) {
      if(x || key) await dispatch("touchEnd");
      ({x,key}=next);
      const contacts=[];
      if(x) contacts.push(points[x<0?"left":"right"]);
      if(key) contacts.push(points[key]);
      if(contacts.length) await dispatch("touchStart",...contacts);
      s=await step();
    } else s=await get();
    if(last!==s.stage) { console.log("stage",s.stage,s.passed,s.hearts); last=s.stage; }
  }
  if(x || key) await dispatch("touchEnd");
  assert(s.reached>=2 && s.hearts===paris.hearts);
  if(!full) {
    await tap("#break");
    await settle();
    await tap("#home");
    await settle();
    await tap("#choose");
    assert.equal(await slots(),2);
    await snap("earned");
    await tap('[data-start="temple"]');
    s=await step();
    assert(s.startAt==="temple" && s.stage==="paris" && s.origin===2);
    return;
  }
  s=await settle();
  await snap("homecoming");
  // The harder second skydive is the final arrival, with no extra Start At.
  assert.equal(s.reached,number+1);
  assert.equal(s.passed,crossings);
  assert(s.state==="won" && s.homecoming && s.personalBest===s.score);
  assert.equal(s.score,smoke.score);
  assert.equal(s.tick,smoke.ticks);
  await tap("#skip");
  await tap("#go");
  const loop=await step();
  assert(loop.lap===2 && loop.stage==="paris" && loop.skipVictory && loop.score===s.score);
  await snap("second-lap");
}

try {
  await page.goto(site.url);
  await page.locator("#rotation").waitFor();
  await page.keyboard.press("Escape");
  assert(await page.locator("#rotation").isVisible());
  assert(!assets.length && !await page.evaluate(()=>!!window.Module));
  await snap("portrait");
  await rotate(landscape);
  await page.waitForFunction(()=>window.drawFrame || window.holdMyHand?.message,undefined,{timeout:300000});
  if((await get()).message) throw Error((await get()).message);
  let s=await settle();
  console.log(hardware(s.capabilities),s.maps,s.width,s.height,s.commit);
  assert(s.touch && s.finale && !s.reviewStarts && s.reached===1 && s.state==="ready");
  if(live && process.env.EXPECT_COMMIT) assert.equal(s.commit,process.env.EXPECT_COMMIT);
  if(!bc) {
    assert.equal(s.maps,"rgba");
    assert(!s.capabilities.features.includes("texture-compression-bc"));
  }
  await snap("journey");
  for(const [width,height] of [[568,320],[667,375],[1024,768],[844,390]]) {
    await page.setViewportSize({width,height});
    await settle();
    await tap("#choose");
    assert.equal(await slots(),1);
    assert.equal(await page.locator("#destinations button").count(),number);
    assert(await page.evaluate(()=>["#foyer","#stops","#destinations"].every(selector=>{
      const e=document.querySelector(selector);
      return e.scrollWidth<=e.clientWidth;
    })));
    if(width===844) await snap("starts");
    await tap("#stops .row button");
  }
  await tap("#controls");
  await snap("help");
  await tap("#bindings .row:first-child button");
  await tap("#adjust");
  await rotate(portrait);
  assert(await page.locator("#rotation").isVisible());
  await rotate(landscape);
  await tap("#still");
  await tap("#settings .row button");
  assert(!(await settle()).comfort.camera_motion);
  await tap("#reduce");
  await tap("#side");
  assert.equal((await settle()).hand,"right");
  await tap("#side");
  assert.equal((await settle()).hand,"left");
  assert(!assets.some(a=>a.includes("/assets/audio/")));
  if(!audio) await tap("#audible");
  await tap("#go");
  await step();
  const a=await point("left",1),b=await point("right",1),c=await point("jump",2);
  await dispatch("touchStart",a);
  assert((await step(12)).x<0);
  await dispatch("touchStart",a,c);
  s=await step(3);
  assert(s.x<0 && s.action===1);
  assert.deepEqual(await held(),["left","jump"]);
  await snap("two-fingers");
  await dispatch("touchMove",b,c);
  assert((await step(20)).x>0);
  assert.deepEqual(await held(),["right","jump"]);
  await dispatch("touchCancel");
  assert.deepEqual(await held(),[]);
  await dispatch("touchStart",a);
  const before=await step();
  await rotate(portrait);
  await snap("rotate");
  assert.equal((await step(3)).tick,before.tick);
  assert.deepEqual(await held(),[]);
  await dispatch("touchCancel");
  await rotate(landscape);
  assert.equal((await settle()).state,"paused");
  await snap("paused");
  await tap("#clean");
  assert(await page.locator("#quay").isHidden());
  await tap("#view");
  await tap("#go");
  assert((await step(3)).tick>before.tick);
  await tap("#break");
  await tap("#restart");
  assert.equal((await step()).tick,0);
  s=await page.evaluate(async()=>{
    while(holdMyHand.state==="running") await advance();
    return holdMyHand;
  });
  assert(s.state==="lost" && s.failedStage===1);
  await settle();
  await snap("failed");
  await tap("#practice");
  s=await step();
  assert(s.practice && s.origin===1 && !s.score);
  await tap("#break");
  await tap("#home");
  await settle();
  await tap("#go");
  await tour();
  const requests=assets.filter(a=>a.includes("/assets/audio/"));
  if(audio) {
    assert.equal((await get()).audio,"enabled");
    const {mono,stereo}=await page.evaluate(()=>window.plays);
    assert(mono>0 && stereo>0,"Expected both one-shots and stereo playback");
    if(full) assert(requests.some(a=>a.includes("/station-run-")));
    else assert(!requests.some(a=>a.includes("/station-run-")));
    console.log("Audio",requests.length,"requests",mono,"mono",stereo,"stereo starts");
  } else assert(!requests.length);
  assert.deepEqual(errors,[]);
  console.log("Touch smoke passed",assets.length,"asset requests");
} finally {
  await browser.close();
  site.server?.close();
}
