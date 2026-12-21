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
const {placements,temple,sahara,tokyo,miami,australia,neva,polar}=read("hazards"), strings=read("strings");
const ice=process.argv.includes("--polar");
const river=ice || process.argv.includes("--neva");
const inland=river || process.argv.includes("--australia");
const coast=inland || process.argv.includes("--miami");
const city=coast || process.argv.includes("--tokyo"),desert=city || process.argv.includes("--sahara");
const scene=ice ? "polar" : river ? "neva" : inland ? "australia" : coast ? "miami" : city ? "tokyo" : desert ? "sahara" : "journey";
const last=read(desert?scene:"world");
const night=read("neva");
const [frost,cove]=read("polar").join,white=(frost+cove)/2;
const [fire,quay]=night.join,blue=(fire+quay)/2;
const [approach,creek]=read("australia").join,front=(approach+creek)/2;
const [surge,beach]=read("miami").join,shore=(surge+beach)/2;
const [canyon,street]=read("tokyo").join,entry=(canyon+street)/2;
const [rise,fall]=read("sahara").join, dial=(rise+fall)/2;
const afterTemple=placements.length+temple.crossings.length;
const afterDesert=afterTemple+sahara.crossings.length;
const afterTokyo=afterDesert+tokyo.crossings.length;
const afterMiami=afterTokyo+miami.crossings.length;
const afterAustralia=afterMiami+australia.crossings.length;
const afterNeva=afterAustralia+neva.crossings.length;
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
    requests.push(r.url().slice(url.length).replace(/\.dfl$/, ""));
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
    assert.equal(boot.australia,inland);
    assert.equal(requests.filter(r=>r.includes("/australia") && r.endsWith(".pack")).length,inland?3:0);
    assert.equal(requests.filter(r=>r.includes("/mob-") && r.endsWith(".rig")).length,inland?2:0);
    assert.equal(boot.neva,river);
    assert.equal(requests.filter(r=>r.includes("/neva") && r.endsWith(".pack")).length,river?3:0);
    assert.equal(boot.polar,ice);
    assert.equal(requests.filter(r=>r.includes("/polar") && r.endsWith(".pack")).length,ice?3:0);
    assert.equal(boot.count,ice?afterNeva+polar.crossings.length:river?afterNeva:inland?afterAustralia:coast?afterMiami:city?afterTokyo:desert?afterDesert:afterTemple);
    assert.equal(requests.filter(r=>r.includes("/miami") && r.endsWith(".pack")).length,coast?3:0);
    assert.equal(requests.filter(r=>r.includes("/tokyo") && r.endsWith(".pack")).length,city?2:0);
    assert.equal(requests.filter(r=>r.includes("/sahara") && r.endsWith(".pack")).length,desert?2:0);
    assert.equal(requests.filter(r=>r.includes("/temple") && r.endsWith(".pack")).length,2);
    const prints=requests.filter(r=>r.endsWith(".wav"));
    assert.equal(!!boot.soundReady,audible);
    assert.equal(prints.length,new Set(prints).size);
    if(audible) {
      const stages=["paris","temple",...(desert?["sahara"]:[]),...(city?["tokyo"]:[]),...(coast?["miami"]:[])];
      if(inland) stages.push("australia");
      if(river) stages.push("neva");
      if(ice) stages.push("polar");
      for(const stage of stages) {
        const part=stage==="polar"?"floes":stage==="neva"?"river":stage==="australia"?"crossings":"motion";
        assert(prints.includes("assets/audio/"+stage+"-"+part+".wav"));
      }
      assert.equal(prints.some(p=>p.includes("/australia-")),inland);
      if(inland) assert(!prints.some(p=>p.endsWith("-coast.wav")));
      assert.equal(prints.some(p=>p.includes("/neva-")),river);
      if(river) assert(!prints.some(p=>p.endsWith("-air.wav")));
      assert.equal(prints.some(p=>p.includes("/polar-")),ice);
      if(ice) assert(!prints.some(p=>p.endsWith("-night.wav")));
      assert(prints.includes("assets/audio/"+(ice?"polar-shelf":river?"neva-night":inland?"australia-air":coast?"miami-coast":city?"tokyo-rain":desert?"sahara-wind":"temple-water")+".wav"));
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
      ...(inland?[
        ["boardwalk",approach],["dust",(approach+front)/2],["creek",front],["station",creek],
        ...australia.crossings.flatMap(([name,z],i)=>{
          const key="creek-"+name+"-"+i;
          const cuts=[[key,z-chunk_m/2]];
          if(name==="mob" || name==="fire") cuts.push([key+"-close",z-read("tether").link_m]);
          return cuts;
        })]:[]),
      ...(river?[
        ["fireline",fire],["lamps",(fire+blue)/2],["blue",blue],["quay",quay],
        ...neva.crossings.flatMap(([name,z],i)=>{
          const key="pier-"+name+"-"+i;
          const cuts=[[key,z-chunk_m/2]];
          if(name==="ball") cuts.push(["skip",z-night.lion.toss],["lion",z+night.lion.toss]);
          if(name==="fenders") cuts.push(["streak",z],["asteroid",night.action.impact],
                                        ["plume",night.action.impact+night.surge.rise]);
          if(name==="hinge") cuts.push(["crest",z]);
          return cuts;
        })]:[]),
      ...(ice?[
        ["jetty",frost],["freeze",(frost+white)/2],["shelf",white],["cove",cove],
        ...polar.crossings.flatMap(([name,z],i)=>{
          const key="ice-"+name+"-"+i;
          const cuts=[[key,z-chunk_m/2]];
          if(!i) cuts.push(["gentoo",z-read("tether").link_m]);
          if(name==="column") cuts.push(["skylight",last.sections[2]],["mirror",z-last.kit.edge]);
          if(name==="powder") cuts.push([key+"-close",z-read("tether").link_m]);
          if(name==="fracture") cuts.unshift(["split",last.sections[5]],["impact",last.sections[6]]);
          if(name==="fracture") cuts.push(["spray",last.sections[6]+last.calve.rise],["last-jump",z]);
          return cuts;
        })]:[]),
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
          (ice && state.metres>=white ? strings.polar : river && state.metres>=blue ? strings.neva : inland && state.metres>=front ? strings.australia : state.metres>=shore ? strings.miami : state.metres>=entry ? strings.tokyo : state.metres>=dial ? strings.sahara : strings.journey).route);
      await capture(name);
      if(["freeze","skylight","split","impact"].includes(name) || name==="lamps" || name==="skip" || name==="asteroid" || name==="plume" || name==="crest" ||
         name==="dust" || name.startsWith("creek-mob-") || name.startsWith("creek-fire-") ||
         name==="sweep" || name==="wave" || name==="rain" || name==="sunrise" || name.startsWith("breaker-") || name==="silt-2" ||
         name.startsWith("whisker-") || name==="blade-"+temple.crossings.findIndex(([k])=>k==="blade")) {
        await step("pause");
        const paused=await settle();
        assert.equal(paused.state,"paused");
        assert.equal(paused.tick,state.tick);
        assert.equal(paused.score,state.score);
        assert.equal(paused.hand,hand);
        // The first copper bounce can be exactly one input poll before
        // jump. A is shared with Start. Release Menu and resume with Menu
        // so the following A really is a fresh press.
        if(name==="skip") await step();
        const resumed=await step(name==="skip"?"pause":"start");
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
      assert.equal(s.stage,s.metres<middle?"paris":s.metres<dial?"temple":s.metres<entry?"sahara":s.metres<shore?"tokyo":ice && s.metres>=white?"polar":river && s.metres>=blue?"neva":inland && s.metres>=front?"australia":"miami");
      if(ice && s.metres>=frost && s.metres<=cove) {
        assert.equal(s.passed,afterNeva);
        assert(!s.visible);
      }
      if(river && s.metres>=fire && s.metres<=quay) {
        assert.equal(s.passed,afterAustralia);
        assert(!s.visible);
      }
      if(inland && s.metres>=approach && s.metres<=creek) {
        assert.equal(s.passed,afterMiami);
        assert(!s.visible);
      }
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
    for(const route of ["journey","sahara","tokyo","miami","australia","neva","polar"]) if(route!==scene) assert(!saves[route+"Best"]);
    assert(!saves.practiceBest && !saves.canyonBest && !saves.breakerBest && !saves.creekBest && !saves.pierBest && !saves.shelfBest);
    if(city) {
      const third=new URL(await page.locator("#city-route").getAttribute("href"));
      assert.equal(third.searchParams.get("scene"),"sahara");
      assert.equal(third.searchParams.get("tour"),scene);
    }
    if(coast) {
      const link=new URL(await page.locator("#coast-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),"tokyo");
      assert.equal(link.searchParams.get("tour"),scene);
    }
    if(inland) {
      const link=new URL(await page.locator("#creek-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),"miami");
      assert.equal(link.searchParams.get("tour"),scene);
    }
    if(river) {
      const link=new URL(await page.locator("#pier-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),"australia");
      assert.equal(link.searchParams.get("tour"),scene);
    }
    if(ice) {
      const link=new URL(await page.locator("#shelf-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),"neva");
      assert.equal(link.searchParams.get("tour"),scene);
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
    if(inland) {
      const back=new URL(await page.locator("#creek-route").getAttribute("href"));
      assert.equal(back.searchParams.get("scene"),"australia");
      assert(!short.australia);
    }
    if(river) {
      const back=new URL(await page.locator("#pier-route").getAttribute("href"));
      assert.equal(back.searchParams.get("scene"),"neva");
      assert(!short.neva);
    }
    if(ice) {
      const back=new URL(await page.locator("#shelf-route").getAttribute("href"));
      assert.equal(back.searchParams.get("scene"),scene);
      assert(!short.polar);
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
    await page.route(url+missing+"*",r=>r.fulfill({status:404,body:""}));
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
