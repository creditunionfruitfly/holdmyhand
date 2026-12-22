// Exact input clock, real WebGPU. Test direct links in the locked profile too.
import assert from "node:assert/strict";
import { mkdirSync } from "node:fs";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { read,hardware } from "../../tools/engine/metrics.mjs";
import { configure,load } from "./course.mjs";

const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/entries";
const scene=process.env.HMH_SCENE ?? "finale";
const stops=["paris","temple","sahara","tokyo","miami","australia","neva","polar"];
if(scene==="finale") stops.push("sky","station");
const {width,height}=read("stages").view;
const {server,url}=await serve({folder:process.env.HMH_SITE,prefix:"/holdmyhand/base-check/"});
const entry=url+"?scene="+scene+"&audio=0&quality=performance";
const browser=await chromium.launch({args:["--mute-audio","--enable-gpu"]});
const page=await browser.newPage({viewport:{width,height}});
const errors=[];
page.on("pageerror",e=>errors.push(e.message));
page.on("console",m=>{if(m.type()==="error") errors.push(m.text());});
page.on("request",r=>{if(!r.url().startsWith(url)) errors.push(r.url());});
mkdirSync(out,{recursive:true});
const snap=async name=>page.screenshot({path:out+"/"+name+".png"});
const settle=()=>page.evaluate(async()=>{
  do {await window.frame();} while(!holdMyHand.settled);
  return holdMyHand;
});
const click=id=>page.locator("#"+id).click();
const step=key=>page.evaluate(k=>window.frame(k),key);
const slots=page.locator("#destinations button:enabled");
const reset=async()=>{
  await step("pause");
  await settle();
  await click("home");
  const s=await settle();
  assert(s.state==="ready" && s.origin===1 && !s.tick && !s.practice);
};
try {
  await configure(page,read);
  let s=await load(page,entry+"&practice=polar");
  console.log(hardware(s.capabilities),s.reviewStarts,s.state,s.stage,s.origin,s.practice);
  assert(!s.practice && s.origin===1 && s.reviewStarts);
  assert(!await page.locator("#practice").isVisible());
  assert.equal(await page.locator("#foyer a").count(),0);
  await snap("journey");
  await click("choose");
  assert.equal(await slots.count(),stops.length);
  await snap("start-at");
  await page.keyboard.press("ArrowDown");
  assert.equal(await page.evaluate(()=>document.activeElement.dataset.start),stops[2]);
  await page.keyboard.press("ArrowLeft");
  assert.equal(await page.evaluate(()=>document.activeElement.dataset.start),stops[1]);
  for(const [w,h] of [[1440,900],[1280,720],[1024,640],[844,390],[390,844],[320,568]]) {
    await page.setViewportSize({width:w,height:h});
    await snap("map-"+w);
    assert(await page.evaluate(()=>["#stops","#destinations"].every(selector=>{
      const p=document.querySelector(selector);
      return p.scrollWidth<=p.clientWidth;
    })));
  }
  await page.setViewportSize({width,height});
  for(const [i,id] of stops.entries()) {
    if (i) await click("choose");
    await page.locator('[data-start="'+id+'"]').click();
    s=await step();
    assert.equal(s.origin,i+1);
    assert.equal(s.startAt,id);
    assert.equal(s.stage,stops[Math.max(i-1,0)]);
    assert(!s.practice && !s.passed && !s.score && s.state==="running" && !s.visible);
    console.log(id,s.stage,s.tick,s.metres,s.count);
    await snap("from-"+id);
    if(i===stops.length-1)break;
    await reset();
  }
  // A genuine loss in a later start. No shortcuts into the saved result.
  s=await page.evaluate(async()=>{
    while(holdMyHand.state==="running") await frame("",holdMyHand.cue===0?1:-1);
    return holdMyHand;
  });
  assert(s.state==="lost" && s.reached===1 && s.failedStage===stops.length);
  await settle();await snap("lost");
  assert((await page.locator("#practice").innerText()).includes(scene==="finale" ? read("strings").tour.orbit : read("strings").polar.route));
  await click("practice");
  s=await step();
  assert(s.practice && s.origin===stops.length && s.stage===stops.at(-2) && !s.score);
  await reset();
  // Release rules ignore both an unearned start and a fabricated Practice link.
  s=await load(page,entry+"&progress=earned&start=polar");
  assert(!s.reviewStarts && !s.practice && s.origin===1 && s.reached===1 && !s.failedStage);
  await click("choose");
  assert.equal(await slots.count(),1);
  await snap("locked");
  await page.keyboard.press("Escape");
  await click("go");
  await step();
  await page.evaluate(async()=>{
    while(holdMyHand.state==="running" && holdMyHand.stage==="paris") await playStep();
  });
  s=await step("pause");await settle();
  assert.equal(s.stage,"temple");
  assert.equal(s.reached,2);
  const saved=s.personalBest;
  assert(saved>0);
  s=await load(page,entry+"&progress=earned&practice=temple");
  assert(!s.practice && s.origin===1 && s.reached===2 && s.personalBest===saved);
  await click("choose");
  assert.equal(await slots.count(),2);
  await snap("earned");
  await page.locator('[data-start="temple"]').click();
  s=await step();
  assert.equal(s.stage,"paris");
  assert(!s.score && !s.practice);
  s=await page.evaluate(async()=>{
    while(holdMyHand.state==="running") await frame("",holdMyHand.cue===0?1:-1);
    return holdMyHand;
  });
  assert.equal(s.failedStage,2);
  await settle();
  await click("practice");
  s=await step();
  assert(s.practice && s.origin===2 && s.count===read("hazards").temple.crossings.length);
  assert.deepEqual(errors,[]);
  console.log("Approved entries, prior transitions, first failure, saved progress, replay limits and score isolation passed");
} catch(error) {
  console.error(errors.slice(0,5));
  await snap("problem");
  throw error;
} finally {
  await browser.close();
  server.close();
}
