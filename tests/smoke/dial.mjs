// Physical WebGPU. Drive the exact gamepad clock and the real route buttons.
import assert from "node:assert/strict";
import { mkdirSync,writeFileSync } from "node:fs";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { read,hardware } from "../../tools/engine/metrics.mjs";
import { configure,load } from "./course.mjs";
import { player } from "./route.mjs";

const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/sahara/practice";
mkdirSync(out,{recursive:true});
const {view}=read("stages"),{practice,join,finish}=read("sahara");
const {sahara}=read("hazards"),{paris,hz}=read("run");
const hold=Math.round(hz*sahara.holdSteps/read("performance").course.cadence);
const browser=await chromium.launch({args:["--enable-gpu","--mute-audio"]});

async function visit(hand,miss) {
  const {url,server}=await serve({prefix:miss?"/holdmyhand/base-check/":"/holdmyhand/",folder:process.env.HMH_SITE});
  const page=await browser.newPage({viewport:{width:view.width,height:view.height}});
  const errors=[],files=[];
  page.on("pageerror",e=>errors.push(e.message));
  page.on("console",m=>{if(m.type()==="error") errors.push(m.text());});
  page.on("request",r=>{if(!r.url().startsWith(url)) errors.push(r.url()); files.push(r.url());});
  const frame=key=>page.evaluate(k=>window.frame(k),key);
  const settle=()=>page.evaluate(async()=>{
    do {await window.frame(); if(holdMyHand.state==="running") throw Error("Expected a menu");} while(!holdMyHand.settled);
    return holdMyHand;
  });
  const image=async label=>{
    await page.evaluate(async()=>{
      await Module.preinitializedWebGPUDevice.queue.onSubmittedWorkDone();
      await new Promise(ok=>requestAnimationFrame(()=>requestAnimationFrame(ok)));
    });
    await page.screenshot({path:out+"/"+hand+"-"+label+".png"});
  };
  try {
    await configure(page,read);
    await player(page,read,true);
    const state=await load(page,url+"?scene=sahara&hand="+hand+(miss?"&practice=dial&audio=0":"&preload=audio&audio=1"));
    assert.equal(state.practice,miss);
    assert.equal(state.stage,miss?"temple":"paris");
    assert.equal(state.hand,hand);
    assert.equal(state.state,"ready");
    if(!miss) assert(state.soundReady);
    const n=files.length;
    await image("menu");
    await page.locator(miss?"#go":"#practice").click();
    await page.mouse.move(0,0);
    const start=await frame();
    assert(start.practice && start.state==="running" && start.stage==="temple");
    assert.equal(start.tick,practice.start);
    assert.equal(start.score,0);
    assert.equal(start.passed,0);
    assert.equal(start.count,sahara.crossings.length);
    assert(start.metres<join[0]);
    await image("temple");
    const play=async until=>page.evaluate(async({until,miss,hearts})=>{
      const rows=[];
      while(holdMyHand.state==="running" && holdMyHand.metres<until) {
        const s=holdMyHand;
        const neglect=miss && s.hearts===hearts && s.visible && s.cue===2;
        const r=await (neglect?window.frame():journeyStep()).catch(e=>{
          throw Error(`${e.message} after tick ${s.tick}, crossing ${s.passed}, course ${s.course}`);
        });
        rows.push([r.tick,r.metres,r.passed,r.hearts,r.score,r.course]);
        if(neglect && r.hearts<hearts) break;
      }
      return {rows,s:holdMyHand};
    },{until,miss,hearts:paris.hearts});
    const trace=[];
    const dial=await play((join[0]+join[1])/2);
    trace.push(...dial.rows);
    assert.equal(dial.s.audio,miss?"off":"enabled");
    await image("dial");
    await frame("pause");
    const paused=await settle();
    assert.equal(paused.tick,dial.s.tick);
    assert.equal(paused.state,"paused");
    assert.equal((await frame("start")).tick,paused.tick);
    if(miss) {
      const wet=await play(finish);
      trace.push(...wet.rows);
      assert.equal(wet.s.hearts,paris.hearts-1);
      assert.equal(wet.s.state,"running");
      await image("caught");
      // The hold exceeds one hair worker packet. A pause inside it must
      // freeze simulation without dropping a pose or replaying the impact.
      for(let i=0;i<Math.floor(hold/2);++i) {
        const r=await frame();
        assert.equal(r.course,wet.s.course);
        trace.push([r.tick,r.metres,r.passed,r.hearts,r.score,r.course]);
      }
      const stopped=trace.at(-1)[0];
      await frame("pause");
      const waiting=await settle();
      assert.equal(waiting.state,"paused");
      assert.equal(waiting.tick,stopped);
      assert.equal((await frame("start")).tick,stopped);
    }
    const end=await play(finish);
    trace.push(...end.rows);
    const result=await settle();
    assert.equal(result.state,"won");
    assert.equal(result.hearts,paris.hearts-Number(miss));
    assert.equal(result.passed,result.count);
    if(!miss) {
      assert.equal(result.score,practice.score);
      assert.equal(result.tick,practice.start+practice.ticks);
    }
    const held=trace.filter((row,i)=>i>0 && row[5]===trace[i-1][5]).length;
    assert.equal(held,miss?hold:0);
    const saved=await page.evaluate(()=>JSON.parse(localStorage["holdmyhand-local"]));
    assert.equal(saved.practiceBest,result.score);
    assert(!saved.saharaBest && !saved.journeyBest && !saved.best);
    await image("finish");
    const retry=await frame("restart");
    assert.equal(retry.tick,start.tick);
    assert.equal(retry.score,0);
    assert.equal(retry.stage,"temple");
    await frame("pause");
    await settle();
    await page.locator("#practice").click();
    const full=await settle();
    assert.equal(full.state,"ready");
    assert(!full.practice && !full.tick && full.stage==="paris" && full.count>result.count);
    assert(!new URL(page.url()).searchParams.has("practice"));
    assert.equal(await page.locator("#record").textContent(),"");
    assert.equal(files.length,n,"Reload or request while crossing");
    assert.deepEqual(errors,[]);
    writeFileSync(out+"/"+hand+".json",JSON.stringify({start,trace,result,held}));
    console.log(hardware(state.capabilities),hand,"points",result.score,"hearts",result.hearts,"held",held,"steps");
  } finally { await page.close();server.close(); }
}
try { await visit("left",false);await visit("right",true); } finally {await browser.close();}
