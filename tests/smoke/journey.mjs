// Run with a physical WebGPU adapter after building the web preset.
// Captures use a virtual 60 Hz clock. Use pnpm perf for wall-clock timing.
import assert from "node:assert/strict";
import { mkdirSync, writeFileSync } from "node:fs";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { hardware, read } from "../../tools/engine/metrics.mjs";
import { configure, load } from "./course.mjs";
import { player } from "./route.mjs";

const {paris}=read("run"), {chunk_m,view}=read("stages"), {join,finish}=read("world");
const {placements,temple,sahara,tokyo,miami}=read("hazards"), strings=read("strings");
const coast=process.argv.includes("--miami");
const city=coast || process.argv.includes("--tokyo"),desert=city || process.argv.includes("--sahara");
const scene=coast ? "miami" : city ? "tokyo" : desert ? "sahara" : "journey";
const last=read(desert?scene:"world");
const [surge,beach]=read("miami").join,shore=(surge+beach)/2;
const [canyon,street]=read("tokyo").join,entry=(canyon+street)/2;
const [rise,fall]=read("sahara").join, dial=(rise+fall)/2;
const afterTemple=placements.length+temple.crossings.length;
const afterDesert=afterTemple+sahara.crossings.length;
const afterTokyo=afterDesert+tokyo.crossings.length;
const [start,end]=join.map(n=>n*chunk_m);
const middle=(start+end)/2;
const folder=process.env.HMH_SITE;
const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/"+scene;
mkdirSync(out,{recursive:true});
const browser=await chromium.launch({args:["--enable-gpu","--mute-audio"]});

async function race(hand,prefix) {
  const {url,server}=await serve({prefix,folder});
  const page=await browser.newPage({viewport:{width:view.width,height:view.height}});
  const errors=[],requests=[];
  page.on("console",m=>{if(m.type()==="error")errors.push(m.text());});
  page.on("pageerror",e=>errors.push(e.message));
  page.on("response",r=>{if(!r.ok())errors.push(r.url());});
  page.on("request",r=>{
    if(!r.url().startsWith(url)) errors.push(r.url());
    requests.push(r.url().slice(url.length));
  });
  const step=key=>page.evaluate(k=>window.frame(k),key);
  const capture=async name=>{
    await page.evaluate(async()=>{
      await Module.preinitializedWebGPUDevice.queue.onSubmittedWorkDone();
      await new Promise(ok=>requestAnimationFrame(()=>requestAnimationFrame(ok)));
    });
    await page.screenshot({path:out+"/"+hand+"-"+name+".png"});
  };
  const settle=()=>page.evaluate(async()=>{
    while(!holdMyHand.settled) {
      if(holdMyHand.state==="running") throw Error("Expected a menu");
      await window.frame();
    }
    return holdMyHand;
  });
  try {
    await configure(page,read);
    await player(page,read,true);
    // One grip with a preloaded bank, the other with no sound requests.
    // Playback uses a real AudioContext. Only the simulation clock is virtual.
    const audible=hand==="left";
    const mode=audible?"&preload=audio&audio=1":"&audio=0";
    const boot=await load(page,url+"?scene="+scene+"&quality=auto&hand="+hand+mode);
    const gpu=hardware(boot.capabilities);
    assert.equal(boot.hand,hand);
    assert(boot.journey && boot.stage==="paris" && boot.state==="ready");
    assert.equal(boot.sahara,desert);
    assert.equal(boot.tokyo,city);
    assert.equal(boot.miami,coast);
    assert.equal(boot.count,coast?afterTokyo+miami.crossings.length:city?afterTokyo:desert?afterDesert:afterTemple);
    assert.equal(requests.filter(r=>r.includes("/miami") && r.endsWith(".pack")).length,coast?3:0);
    assert.equal(requests.filter(r=>r.includes("/tokyo") && r.endsWith(".pack")).length,city?2:0);
    assert.equal(requests.filter(r=>r.includes("/sahara") && r.endsWith(".pack")).length,desert?2:0);
    assert.equal(requests.filter(r=>r.includes("/temple") && r.endsWith(".pack")).length,2);
    const prints=requests.filter(r=>r.endsWith(".wav"));
    assert.equal(!!boot.soundReady,audible);
    assert.equal(prints.length,new Set(prints).size);
    if(audible) {
      const stages=["paris","temple",...(desert?["sahara"]:[]),...(city?["tokyo"]:[]),...(coast?["miami"]:[])];
      for(const stage of stages) assert(prints.includes("assets/audio/"+stage+"-motion.wav"));
      assert(prints.includes("assets/audio/"+(coast?"miami-coast":city?"tokyo-rain":desert?"sahara-wind":"temple-water")+".wav"));
      assert.equal(prints.some(p=>p.includes("/sahara-")),desert);
      assert.equal(prints.some(p=>p.includes("/tokyo-")),city);
      assert.equal(prints.some(p=>p.includes("/miami-")),coast);
      if(coast) assert(!prints.some(p=>p.endsWith("-rain.wav")));
      if(city) assert(!prints.some(p=>p.endsWith("-wind.wav")));
      assert.equal(prints.filter(p=>p.includes("-run-")).length,stages.length*3);
      // Unlock output on a genuine gesture without changing the game state.
      await page.keyboard.press("Shift");
    } else assert.equal(prints.length,0);
    const loaded=requests.length;
    await capture("ready");
    await step("start");
    const trace=[];
    const cuts=[["seine",start],["sweep",(start+middle)/2],["arch",middle],
      ["lock",end],...temple.crossings.map(([name,z],i)=>[name+"-"+i,z-chunk_m/2]),...(desert ? [
        ["reservoir",rise],["wave",(rise+dial)/2],["dial",dial],["dunes",fall],
        ...sahara.crossings.map(([name,z],i)=>[name+"-"+i,z-chunk_m/2])] : []),
      ...(city?[
        ["canyon",canyon],["rain",(canyon+entry)/2],["night",entry],["market",street],
        ...tokyo.crossings.map(([name,z],i)=>[name+"-"+i,z-chunk_m/2])]:[]),
      ...(coast?[
        ["surge",surge],["sunrise",(surge+shore)/2],["coast",shore],["walk",beach],
        ...miami.crossings.map(([name,z],i)=>[name+"-"+i,z-chunk_m/2])]:[]),
      ["finish",desert ? last.finish : finish*chunk_m]];
    for(const [name,m] of cuts) {
      const {rows,state}=await page.evaluate(async metres=>{
        const rows=[];
        while(holdMyHand.state==="running" && holdMyHand.metres<metres) {
          const {tick,metres,stage,grip,tension,hearts,passed,score,visible,cue,prop}=await journeyStep();
          rows.push({tick,metres,stage,grip,tension,hearts,passed,score,visible,cue,prop});
        }
        return {rows,state:holdMyHand};
      },m);
      trace.push(...rows);
      assert.equal(state.hearts,paris.hearts);
      if(state.state==="won") await settle();
      else assert.equal(state.audio,audible?"enabled":"off","Lost audio at "+name);
      if(state.state==="running" && state.metres>middle)
        assert.equal(await page.locator("#locale").textContent(),
          (state.metres>=shore ? strings.miami : state.metres>=entry ? strings.tokyo : state.metres>=dial ? strings.sahara : strings.journey).route);
      await capture(name);
      if(name==="sweep" || name==="wave" || name==="rain" || name==="sunrise" || name.startsWith("breaker-") || name==="silt-2" ||
         name.startsWith("whisker-") || name==="blade-"+temple.crossings.findIndex(([k])=>k==="blade")) {
        await step("pause");
        const paused=await settle();
        assert.equal(paused.state,"paused");
        assert.equal(paused.tick,state.tick);
        assert.equal(paused.score,state.score);
        assert.equal(paused.hand,hand);
        const resumed=await step("start");
        assert.equal(resumed.state,"running");
        assert.equal(resumed.tick,state.tick);
      }
    }
    assert.equal(requests.length,loaded,"Unexpected file request while running");
    const final=await settle();
    assert.equal(final.state,"won");
    assert.equal(final.passed,boot.count);
    if(coast) {
      assert.equal(final.tick,last.smoke.ticks);
      assert.equal(final.score,last.smoke.score);
    }
    assert.equal(final.chain,final.passed);
    for(const [i,s] of trace.entries()) {
      assert.equal(s.tick,i+1);
      assert(s.metres>(trace[i-1]?.metres??0));
      assert(s.grip.every(v=>v>0 && v<1));
      assert(s.tension>=0 && s.tension<=1);
      assert.equal(s.stage,s.metres<middle?"paris":s.metres<dial?"temple":s.metres<entry?"sahara":s.metres<shore?"tokyo":"miami");
      if(coast && s.metres>=surge && s.metres<=beach) {
        assert.equal(s.passed,afterTokyo);
        assert(!s.visible);
      }
      if(city && s.metres>=canyon && s.metres<=street) {
        assert.equal(s.passed,afterDesert);
        assert(!s.visible);
      }
      if(desert && s.metres>=rise && s.metres<=fall) {
        assert.equal(s.passed,afterTemple);
        assert(!s.visible);
      }
      if(s.metres>=start && s.metres<=end) {
        assert.equal(s.passed,placements.length);
        assert(!s.visible);
      }
    }
    assert.equal(new Set(trace.filter(s=>s.visible).map(s=>s.passed)).size,boot.count);
    const saves=await page.evaluate(()=>JSON.parse(localStorage["holdmyhand-local"]));
    assert.equal(saves[scene+"Best"],final.score);
    for(const route of ["journey","sahara","tokyo","miami"]) if(route!==scene) assert(!saves[route+"Best"]);
    assert(!saves.practiceBest && !saves.canyonBest && !saves.breakerBest);
    if(city) {
      const third=new URL(await page.locator("#city-route").getAttribute("href"));
      assert.equal(third.searchParams.get("scene"),"sahara");
      assert.equal(third.searchParams.get("tour"),coast?"miami":"tokyo");
    }
    if(coast) {
      const link=new URL(await page.locator("#coast-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),"tokyo");
      assert.equal(link.searchParams.get("tour"),"miami");
    }
    const extra=await page.locator("#more-route").getAttribute("href");
    assert.equal(new URL(extra).searchParams.get("scene"),desert ? "journey" : "sahara");
    assert(!saves.best);
    const link=await page.locator("#change-route").getAttribute("href");
    assert(await page.locator("#change-route").isVisible());
    assert.equal(final.tick,last.smoke.ticks);
    assert.equal(final.score,last.smoke.score);
    const retry=await step("restart");
    assert.equal(retry.stage,"paris");
    assert.equal(retry.tick,0);
    assert.equal(retry.score,0);
    assert.equal(retry.passed,0);
    await step("pause");
    await settle();
    assert.equal(new URL(link).searchParams.get("scene"),"play");
    const short=await load(page,link);
    assert.equal(short.journey,false);
    assert.equal(short.count,placements.length);
    if(city) {
      const fourth=new URL(await page.locator("#city-route").getAttribute("href"));
      assert.equal(fourth.searchParams.get("scene"),"tokyo");
      assert(!short.tokyo);
    }
    if(coast) {
      const back=new URL(await page.locator("#coast-route").getAttribute("href"));
      assert.equal(back.searchParams.get("scene"),"miami");
      assert(!short.miami);
    }
    assert.equal(await page.locator("#record").textContent(),"");
    assert.deepEqual(errors,[]);
    console.log(prefix,hand,gpu,boot.width,boot.height,final.tick,final.score,final.hearts);
    writeFileSync(out+"/"+hand+".json",JSON.stringify({boot,trace,final}));
    return trace.map(s=>[s.tick,s.metres,s.stage,s.passed,s.score]);
  } finally { await page.close(); server.close(); }
}

// Drop one required file deliberately. Paris must still boot under the same base.
async function recovery() {
  const {url,server}=await serve({prefix:"/holdmyhand/base-check/",folder});
  const page=await browser.newPage();
  try {
    await configure(page,read);
    const missing="assets/stages/"+(desert?scene:"temple")+"-light.pack";
    await page.route(url+missing,r=>r.fulfill({status:404,body:""}));
    await page.goto(url+"?scene="+scene+"&audio=0");
    await page.waitForFunction(()=>window.holdMyHand?.state==="failed");
    assert((await page.evaluate(()=>holdMyHand.message)).includes(missing));
    const href=await page.locator("#return-to-paris").getAttribute("href");
    assert.equal(href,url+"?scene=play&audio=0");
    const s=await load(page,href);
    assert.equal(s.state,"ready");
    assert.equal(s.stage,"paris");
    assert(!s.journey);
    console.log("Paris recovery passed");
  } finally { await page.close(); server.close(); }
}

try {
  const left=await race("left","/holdmyhand/");
  const right=await race("right","/holdmyhand/base-check/");
  assert.deepEqual(left,right);
  await recovery();
} finally { await browser.close(); }
