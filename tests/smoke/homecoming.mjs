// The user steers through the visible cues with a standard controller.
// No progress, run state, score or victory flag is injected into the game.
import assert from "node:assert/strict";
import {mkdirSync,writeFileSync} from "node:fs";
import {chromium} from "playwright";
import {serve} from "../../tools/serve.mjs";
import {read,hardware} from "../../tools/engine/metrics.mjs";
import {configure,load} from "./course.mjs";
import {player} from "./route.mjs";

const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/flight";
mkdirSync(out,{recursive:true});
const option=key=>process.argv.includes("--"+key);
const full=option("full"), silent=option("silent");
const hand=option("right")?"right":"left";
const scene=full?"paris":option("station")?"station":"sky";
const {width,height}=read("stages").view;
const {server,url}=await serve({folder:process.env.HMH_SITE,prefix:full?"/holdmyhand/":"/holdmyhand/base-check/"});
const params=new URLSearchParams({scene:"finale",hand,audio:silent?"0":"1",quality:process.env.HMH_MODE??"performance",
    start:scene,progress:full?"earned":"review"});
if(option("reduced")) params.set("comfort","reduced");
const browser=await chromium.launch({args:["--enable-gpu","--mute-audio"]});
const page=await browser.newPage({viewport:{width,height}});
const errors=[],results=[];
page.on("pageerror",e=>errors.push(e.message));
page.on("console",m=>{if(m.type()==="error") errors.push(m.text());});
page.on("response",r=>{if(!r.ok()) errors.push(r.url());});
page.on("request",r=>{if(!r.url().startsWith(url)) errors.push(r.url());});
const snap=async name=>{
  const state=await page.evaluate(async()=>{
    await Module.preinitializedWebGPUDevice.queue.onSubmittedWorkDone();
    await new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)));
    return holdMyHand;
  });
  results.push({name,...state});
  await page.screenshot({path:out+"/"+name+".png"});
  console.log(name,state.stage,state.state,state.tick,state.metres.toFixed(2),state.score,state.lap,state.audio);
  writeFileSync(out+"/run.json",JSON.stringify(results,null,2));
};
const click=id=>page.locator("#"+id).click();
const step=key=>page.evaluate(k=>window.frame(k),key);
const settle=()=>page.evaluate(async()=>{
  while (!holdMyHand.settled && holdMyHand.state!=="running") await frame();
  return holdMyHand;
});
const fly=async (z,lap=1,miss=false)=>page.evaluate(async({z,lap,miss})=>{
  while (holdMyHand.state==="running" && holdMyHand.lap===lap && holdMyHand.metres<z) {
    if (miss) await frame("",holdMyHand.cue===0?1:-1);
    else await journeyStep();
  }
  return holdMyHand;
},{z,lap,miss});

const {join,collar,shield,home,counts,acting}=read("flight");
const length=home[1]+read("stages").chunk_m;
const total=Object.values(read("hazards")).reduce((v,k)=>v+(k?.crossings?.length??0),read("hazards").placements.length);
try {
  await configure(page,read);
  await player(page,read,true);
  let s=await load(page,url+"?"+params);
  assert(s.finale && s.stage===(full?"paris":scene==="sky"?"polar":"sky") && !s.practice);
  assert.equal(s.startAt,scene);
  console.log(hardware(s.capabilities),s.reviewStarts,s.count,s.origin);
  assert(s.reviewStarts!==full && !s.skipVictory);
  await click("go");
  s=await step();
  const plan=process.env.HMH_MARKS?.split(",").map(Number) ?? [
    ...join, ...collar, ...shield, home[0], acting.brake, acting.upright, acting.plant, acting.compression, acting.settle];
  for (const mark of plan) {
    if (mark<=s.metres) continue;
    s=await fly(mark);
    await snap("course-"+mark);
    assert(s.state==="running" && s.hearts===read("run").paris.hearts && s.lap===1);
    assert.equal(s.audio,silent?"off":"enabled");
  }
  await fly(length);
  s=await settle();
  await snap("win");
  assert(s.state==="won" && s.homecoming && !s.practice);
  assert.equal(s.passed,s.count);
  assert.equal(s.count,full?total:counts.slice(scene==="sky"?0:1).reduce((a,b)=>a+b));
  assert.equal(s.personalBest,s.score);
  assert.equal(s.reached,full?11:1);
  assert(await page.locator("#skip").isVisible());
  assert((await page.locator("#headline").innerText()).includes(read("strings").tour.won));
  assert((await page.locator("#totals").innerText()).toLowerCase().includes(read("strings").quay.best.toLowerCase()));
  const win=s;
  await page.locator("#skip").check();
  await click("go");
  s=await step();
  await snap("again");
  assert(s.state==="running" && s.stage==="paris" && s.lap===2 && s.skipVictory && !s.passed);
  for (const k of ["score","personalBest","hearts","chaos","chain","best","nearMisses","hand"])
    assert.equal(s[k],win[k],k);
  s=await fly(read("stages").chunk_m*2,2);
  assert(s.score>win.score && s.score===s.personalBest && s.count===total);
  await snap("higher");
  if(option("loop")) {
    s=await fly(length,2);
    await snap("third");
    assert(s.state==="running" && s.lap===3 && s.stage==="paris" && s.score>win.score*2);
    assert.equal(s.personalBest,s.score);
  }
  await step("pause");await settle();
  const best=s.personalBest;
  s=await load(page,url+"?"+params);
  assert(s.state==="ready" && s.skipVictory && s.personalBest===best);
  await click("adjust");
  await page.locator("#celebrate").check();
  await page.keyboard.press("Escape");
  s=await load(page,url+"?"+params);
  assert(!s.skipVictory);
  if (full) {
    await click("choose");
    assert.equal(await page.locator("#destinations button:enabled").count(),10);
    await snap("earned");
  }
  assert.deepEqual(errors,[]);
} catch(e) {
  console.error(errors.slice(0,5));
  await page.screenshot({path:out+"/problem.png"}).catch(()=>{});
  throw e;
} finally {
  await browser.close();
  server.close();
}
