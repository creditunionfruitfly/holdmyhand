import { mkdirSync, writeFileSync } from "node:fs";
import assert from "node:assert/strict";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { hardware, read } from "../../tools/engine/metrics.mjs";
import { configure, load } from "./course.mjs";

const {paris}=read("run"),{width,height}=read("stages").view;
const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/controller";
mkdirSync(out,{recursive:true});
const errors=[];
let browser;
async function exercise(hand,prefix) {
  const {url,server}=await serve({prefix,folder:process.env.HMH_SITE});
  const page=await browser.newPage({viewport:{width,height}});
  page.on("pageerror",e=>errors.push(e.message));
  page.on("console",m=>{if(m.type()==="error") errors.push(m.text());});
  page.on("response",r=>{if(!r.ok()) errors.push(r.url());});
  page.on("request",r=>{if(!r.url().startsWith(url)) errors.push(r.url());});
  const step=(key,axis)=>page.evaluate(([k,x])=>window.frame(k,x),[key,axis]);
  const shot=async id=>{
    await page.evaluate(async ()=>{
      await Module.preinitializedWebGPUDevice.queue.onSubmittedWorkDone();
      await new Promise(ok=>requestAnimationFrame(()=>requestAnimationFrame(ok)));
    });
    await page.screenshot({path:out+"/"+hand+"-"+id+".png"});
  };
  const settle=()=>page.evaluate(async()=>{
    do { await window.frame(); } while(!holdMyHand.settled);
    return holdMyHand;
  });
  try {
    await configure(page,read);
    const boot=await load(page,url+"?scene=play&quality=balanced&audio=0");
    const machine=hardware(boot.capabilities);
    assert.equal(boot.state,"ready");
    assert(boot.controller);
    await step("swap");
    await settle();
    if(hand===boot.hand) await step("swap");
    assert.equal((await settle()).hand,hand);
    await shot("ready");
    await step("start");
    const after=await step("",-1);
    assert(after.runnerX<0);
    const held=await step("disconnect");
    assert.equal(held.state,"paused");
    assert.equal(held.tick,after.tick);
    assert.equal((await settle()).course,after.course);
    await step("photo");
    assert(await page.locator("#quay").isHidden());
    await step();
    await step("photo");
    await step();
    assert(await page.locator("#foyer").isVisible());
    await step("start");
    assert((await step()).tick>held.tick);
    await step("restart");
    const loss=await page.evaluate(async ()=>{
      while(holdMyHand.state==="running") await window.frame();
      return holdMyHand;
    });
    assert.equal(loss.state,"lost");
    assert.equal(loss.hearts,0);
    assert.equal(loss.passed,paris.hearts);
    await settle();
    await shot("lost");
    const initial=await step("restart");
    assert.equal(initial.tick,0);
    assert.equal(initial.hearts,paris.hearts);
    assert.equal(initial.score,0);
    const precision=hand==="right";
    const log=[];
    const names=read("strings").quay.props;
    while(log.length<initial.count){
      const q=await page.evaluate(async precision=>{
        const before=holdMyHand.passed;
        const rows=[];
        while(holdMyHand.state==="running" && holdMyHand.passed===before) {
          const {tick,course,tension,grip,gap,action,reaction,visible,positioned,hearts,score,
            ready,cue,prop,award,passed}=await window.playStep(precision);
          rows.push({tick,course,tension,grip,gap,action,reaction,visible,positioned,hearts,score,
            ready,cue,prop,award,passed});
        }
        return rows;
      },precision);
      assert(q.length && q.at(-1).passed===log.length+1);
      const cue=q.find(r=>r.visible && r.passed===log.length);
      assert(cue,"unannounced crossing");
      assert(q.every(r=>r.grip.every(n=>n>0 && n<1) && r.tension>=0 && r.tension<=1));
      assert.equal(q.at(-1).hearts,paris.hearts);
      await shot((log.length+1)+"-"+names[cue.prop].toLowerCase());
      log.push(q);
    }
    const finish=await page.evaluate(async precision=>{
      while(holdMyHand.state==="running") await window.playStep(precision);
      return holdMyHand;
    },precision);
    assert.equal(finish.state,"won");
    assert.equal(finish.best,finish.count);
    assert.equal(finish.hearts,paris.hearts);
    const rows=log.flat();
    assert.deepEqual([...new Set(rows.map(r=>r.action))].sort(),[0,1,2]);
    const looks=[...new Set(rows.map(r=>r.reaction))].sort();
    if(precision){
      assert.equal(finish.tick,paris.precision.ticks);
      assert.equal(finish.score,paris.precision.score);
      assert(finish.nearMisses>0);
      assert.deepEqual(looks,[0,1,2,3,4]);
    } else {
      assert.equal(finish.score,paris.smoke.score);
      assert.equal(finish.tick,paris.smoke.ticks);
    }
    await settle();
    await shot("won");
    const again=await load(page,url+"?scene=play&quality=balanced&audio=0");
    assert.equal(again.hand,hand);
    assert((await page.locator("#record").innerText()).includes(finish.score.toLocaleString("en")));
    assert.deepEqual(errors,[]);
    writeFileSync(out+"/"+hand+".json",JSON.stringify({boot,loss,finish,log},null,2));
    console.log(prefix,machine,hand,finish.tick,finish.best,finish.hearts,finish.score,looks);
  } finally {
    await page.close();
    server.close();
  }
}

try {
  browser=await chromium.launch({args:["--enable-gpu","--mute-audio",
    ...(process.platform==="darwin"?["--use-angle=metal"]:[])]});
  await exercise("left","/holdmyhand/");
  await exercise("right","/holdmyhand/base-check/");
} finally { await browser?.close(); }
