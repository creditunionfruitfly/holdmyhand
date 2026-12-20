// Timestamp keyboard delivery, the first affected simulation step,
// the first corresponding interpolated view and queue retirement. This
// probes the shipping app from outside. No driver timestamps or sleeps.
import { chromium } from "playwright";
import { mkdirSync,writeFileSync } from "node:fs";
import assert from "node:assert/strict";
import { serve } from "../../tools/serve.mjs";
import { hardware,percentiles,read } from "../../tools/engine/metrics.mjs";

const {width,height}=read("stages").view;
const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/response";
const {server,url}=await serve({prefix:"/holdmyhand/base-check/"});
mkdirSync(out,{recursive:true});
let browser;
const errors=[];
async function measure(hand) {
  const page=await browser.newPage({viewport:{width,height}});
  page.on("console",m=>{if(m.type()==="error")errors.push(m.text());});
  page.on("pageerror",e=>errors.push(e.message));
  await page.addInitScript(()=>{
    const log=window.delivery={frames:[],keys:[]};
    const submit=GPUQueue.prototype.submit;
    addEventListener("keydown",e=>{
      if (window.holdMyHand?.state!=="running" || e.repeat) return;
      if (!["KeyA","KeyD","Space","KeyS"].includes(e.code)) return;
      log.keys.push({code:e.code,time:e.timeStamp,at:window.Module.board.tick,handled:performance.now()});
    },true);
    GPUQueue.prototype.submit=function(...args){
      const ret=submit.apply(this,args);
      if (window.holdMyHand?.state!=="running") return ret;
      const b=window.Module.board;
      const ms=performance.now();
      log.frames.push({ms,tick:b.tick,course:b.course,pose:b.poseTick});
      for(const row of log.keys) {
        if (row.submitted || b.tick<=row.at) continue;
        const action = row.code==="Space"?1:row.code==="KeyS"?2:0;
        row.step ??= ms;
        if (action && b.action!==action) continue;
        if (!(b.poseTick>row.at) || (action && !b.actionWeight)) continue;
        row.submitted=ms;
        row.pose=b.poseTick;
        this.onSubmittedWorkDone().then(()=>{ row.retired=performance.now(); });
      }
      return ret;
    };
  });
  const state=()=>page.evaluate(()=>window.holdMyHand);
  const wait=async expression=>{
    await page.waitForFunction("("+expression+") || window.holdMyHand?.message");
    const s=await state();
    assert(!s.message,s.message);
  };
  await page.goto(url+"?scene=play&hand="+hand);
  await wait("window.holdMyHand?.settled");
  const ready=await state();
  hardware(ready.capabilities);
  await page.keyboard.press("Enter");
  await wait("holdMyHand.tick>0");
  // Both edges within a single task, with no possible intervening frame.
  await page.evaluate(()=>{
    for(const type of ["keydown","keyup"])
      dispatchEvent(new KeyboardEvent(type,{code:"KeyA"}));
  });
  await wait("holdMyHand.runnerX<0");
  await page.keyboard.press("r");
  await wait("holdMyHand.state==='running' && holdMyHand.tick>0 && holdMyHand.runnerX===0");
  await page.evaluate(()=>{ delivery.keys.length=delivery.frames.length=0; });
  // Same course as the two fixed-step test drivers. All input goes
  // through the real browser keyboard path, including key releases.
  for(const [frame,method,key] of [[91,"down","a"],[128,"up","a"],[217,"down","d"],
      [266,"up","d"],[325,"press","Space"],[326,"down","a"],[350,"up","a"],[466,"press","s"]]){
    await wait("holdMyHand.course>="+frame+" || holdMyHand.outcome");
    await page.keyboard[method](key);
  }
  await wait("holdMyHand.outcome");
  const result=await state();
  assert.equal(result.state,"won");
  assert.equal(result.passed,result.count);
  assert.equal(result.hearts,read("run").paris.hearts);
  const {frames,keys}=await page.evaluate(()=>window.delivery);
  assert.deepEqual(keys.map(k=>k.code),["KeyA","KeyD","Space","KeyA","KeyS"]);
  for (const row of keys) assert(row.time<=row.handled && row.handled<=row.step &&
      row.step<=row.submitted && row.submitted<=row.retired && row.pose>row.at,JSON.stringify(row));
  const dt=frames.slice(1).map((f,i)=>f.ms-frames[i].ms);
  const intervals=percentiles(dt);
  const latency=Object.fromEntries(["handled","step","submitted","retired"].map(name=>
      [name,percentiles(keys.map(row=>row[name]-row.time))]));
  const fps=dt.length*1000/(frames.at(-1).ms-frames[0].ms);
  const {longMultiple}=read("performance-budget");
  const ticks=frames.slice(1).map((f,i)=>f.tick-frames[i].tick);
  const repeats=ticks.filter(n=>!n).length, catchups=ticks.filter(n=>n>1).length;
  const report={repeats,catchups,hand,fps,intervals,latency,long:dt.filter(d=>d>longMultiple*intervals[0]).length};
  writeFileSync(out+"/"+hand+".json",JSON.stringify({report,ready,result,keys,frames},null,2));
  console.log(JSON.stringify(report));
  await page.close();
}

try {
  const args=["--mute-audio","--enable-gpu"];
  if(process.platform==="darwin")args.push("--use-angle=metal");
  browser=await chromium.launch({args});
  for(const hand of ["left","right"])await measure(hand);
  assert.deepEqual(errors,[]);
} finally {
  await browser?.close();
  server.close();
}
