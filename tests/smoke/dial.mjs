// Physical WebGPU. Drive the exact gamepad clock and the real route buttons.
import assert from "node:assert/strict";
import { mkdirSync,readFileSync,writeFileSync } from "node:fs";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { read,hardware } from "../../tools/engine/metrics.mjs";
import { configure,load } from "./course.mjs";
import { player } from "./route.mjs";

const ice=process.argv.includes("--polar");
const river=ice || process.argv.includes("--neva");
const inland=river || process.argv.includes("--australia");
const coast=inland || process.argv.includes("--miami"), city=coast || process.argv.includes("--tokyo");
const scene=ice?"polar":river?"neva":inland?"australia":coast?"miami":city?"tokyo":"sahara";
const previous=ice?"neva":river?"australia":inland?"miami":coast?"tokyo":city?"sahara":"temple";
const approach=ice?"shelf":river?"pier":inland?"creek":coast?"breaker":city?"canyon":"dial";
const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/"+scene+"/practice";
mkdirSync(out,{recursive:true});
const {view}=read("stages"),{practice,join,finish}=read(scene);
const {sahara}=read("hazards"),{paris,hz}=read("run");
const {crossings}=read("hazards")[scene];
const slip=crossings.findIndex(([id])=>id===(ice?"slot":river?"ball":inland?"mob":coast?"breaker":"whisker"));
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
    const audible=!miss;
    const state=await load(page,url+"?scene="+scene+"&hand="+hand+
      (miss?"&practice="+approach:"")+(audible?"&preload=audio&audio=1":"&audio=0"));
    assert.equal(state.practice,miss);
    assert.equal(state.stage,miss?previous:"paris");
    assert.equal(state.hand,hand);
    assert.equal(state.state,"ready");
    if(audible) {
      assert(state.soundReady);
      const {bed,parts,sources,cityRoute,beachRoute,bushRoute,pierRoute,shelfRoute}=await page.evaluate(()=>{
        const bank=window.Module.audioBank;
        return {bed:bank.bed.length,parts:bank.music.map(group=>group.length),
          sources:bank.samples.length,cityRoute:bank.tokyo,beachRoute:bank.miami,bushRoute:bank.australia,pierRoute:bank.neva,shelfRoute:bank.polar};
      });
      assert.equal(cityRoute,city);
      assert.equal(beachRoute,coast);
      assert.equal(bushRoute,inland);
      assert.equal(pierRoute,river);
      assert.equal(shelfRoute,ice);
      const names=["manifest","temple","sahara",...(city?["tokyo"]:[]),...(coast?["miami"]:[]),...(inland?["australia"]:[]),...(river?["neva"]:[]),...(ice?["polar"]:[])];
      const readPlan=folder=>names.map(n=>JSON.parse(readFileSync("audio/"+folder+"/"+n+".json")));
      const fx=readPlan("sfx");
      assert.equal(bed,fx.at(-1).stereo.frames);
      assert.equal(sources,fx.reduce((n,x)=>n+x.mono.clips.length,0));
      assert.deepEqual(parts,readPlan("score").flatMap(s=>s.tiers.map(t=>t.stems.length)));
    }
    if(city) {
      assert(state.tokyo && state.sahara);
      assert.equal(new URL(await page.locator("#city-route").getAttribute("href")).searchParams.get("scene"),"sahara");
    }
    if(coast) {
      assert(state.miami);
      const link=new URL(await page.locator("#coast-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),"tokyo");
      assert.equal(link.searchParams.get("tour"),scene);
      assert(!link.searchParams.has("practice"));
      for(const id of ["#change-route","#city-route","#more-route"])
        assert.equal(new URL(await page.locator(id).getAttribute("href")).searchParams.get("tour"),scene);
    }
    if(inland) {
      assert(state.australia);
      if (!miss) {
        for (const width of [read("presets").widths.performance,view.width]) {
          const height=width*view.height/view.width;
          await page.setViewportSize({width,height});
          const layout=await page.locator("#foyer").evaluate(async menu=>{
            await document.fonts.ready;
            const links=[...menu.querySelectorAll(".legs a:not([hidden])")];
            const boxes=links.map(a=>a.getBoundingClientRect());
            const rows=Object.values(Object.groupBy(boxes,b=>b.top)).map(row=>row.length);
            const visible=boxes.every(b=>b.width>0 && b.left>=0 && b.right<=innerWidth && b.bottom<=innerHeight);
            return {rows,visible,scroll:menu.scrollWidth>menu.clientWidth || menu.scrollHeight>menu.clientHeight};
          });
          assert.deepEqual(layout,{rows:ice?[3,3,1]:river?[3,3]:[3,2],visible:true,scroll:false});
        }
      }
      if(river) {
        assert(state.neva);
        assert.equal(new URL(await page.locator("#creek-route").getAttribute("href")).searchParams.get("scene"),"miami");
      }
      const link=new URL(await page.locator(ice?"#shelf-route":river?"#pier-route":"#creek-route").getAttribute("href"));
      assert.equal(link.searchParams.get("scene"),previous);
      assert.equal(link.searchParams.get("tour"),scene);
      assert(!link.searchParams.has("practice"));
    }
    const n=files.length;
    await image("menu");
    await page.locator(miss?"#go":"#practice").click();
    await page.mouse.move(0,0);
    const start=await frame();
    assert(start.practice && start.state==="running" && start.stage===previous);
    assert.equal(start.tick,practice.start);
    assert.equal(start.score,0);
    assert.equal(start.passed,0);
    assert.equal(start.count,crossings.length);
    assert(start.metres<join[0]);
    await image(previous);
    const play=async until=>page.evaluate(async({until,miss,hearts,city,skip})=>{
      const rows=[];
      while(holdMyHand.state==="running" && holdMyHand.metres<until) {
        const s=holdMyHand;
        const neglect=miss && s.hearts===hearts && s.visible && (city?s.passed===skip:s.cue===2);
        const r=await (neglect?window.frame():journeyStep()).catch(e=>{
          throw Error(`${e.message} after tick ${s.tick}, crossing ${s.passed}, course ${s.course}`);
        });
        rows.push([r.tick,r.metres,r.passed,r.hearts,r.score,r.course]);
        if(neglect && r.hearts<hearts) break;
      }
      return {rows,s:holdMyHand};
    },{until,miss,hearts:paris.hearts,city,skip:slip});
    const trace=[];
    const dial=await play((join[0]+join[1])/2);
    trace.push(...dial.rows);
    assert.equal(dial.s.audio,audible?"enabled":"off");
    if(audible) {
      const {tier,pace,changes}=await page.evaluate(async()=>{
        const {arrangement}=await import("./arrangement.mjs");
        const pace=arrangement.score.tiers.length;
        const bars=Module.scoreData;
        const changes=[];
        for(let j=0;j<bars.length;j+=5)
          if(Math.floor(bars[j+3]/pace)!==Math.floor(bars[j+4]/pace))
            changes.push([Math.floor(bars[j+4]/pace),Math.floor(bars[j+3]/pace)]);
        return {tier:Module.mix.tier,pace,changes};
      });
      assert.equal(Math.floor(tier/pace),ice?7:river?6:inland?5:coast?4:city?3:2);
      assert.deepEqual(changes.at(-1),ice?[6,7]:river?[5,6]:inland?[4,5]:coast?[3,4]:city?[2,3]:[1,2]);
    }
    await image(approach);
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
      if(city) {
        assert.equal(wet.s.stage,scene);
        assert.equal(wet.s.passed,slip+1);
      }
      // The hold exceeds one hair worker packet. A pause inside it must
      // freeze simulation without dropping a pose or replaying the impact.
      for(let i=0;i<Math.floor(hold/2) && !city;++i) {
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
    if(river) {
      const {action,surge}=read("neva");
      const {sections,calve}=read("polar");
      const stops=ice ? [["chamber",sections[2]],["powder",sections[4]],["split",sections[5]],
                         ["splash",sections[6]+calve.rise]] :
                        [["leaves",action.streak],["splash",action.impact+surge.rise]];
      for(const [key,z] of stops) {
        const part=await play(z);
        trace.push(...part.rows);
        await image(key);
        await frame("pause");
        const stopped=await settle();
        assert.equal(stopped.state,"paused");
        assert.equal(stopped.tick,part.s.tick);
        assert.equal((await frame("start")).tick,stopped.tick);
      }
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
    assert.equal(held,miss&&!city?hold:0);
    const saved=await page.evaluate(()=>JSON.parse(localStorage["holdmyhand-local"]));
    assert.equal(saved[ice?"shelfBest":river?"pierBest":inland?"creekBest":coast?"breakerBest":city?"canyonBest":"practiceBest"],result.score);
    assert(!saved.polarBest && !(ice?saved.pierBest:saved.shelfBest));
    assert(!saved.nevaBest && !(river?saved.creekBest:saved.pierBest));
    assert(!saved.australiaBest && !(inland?saved.breakerBest:saved.creekBest));
    if(coast) assert(!saved.miamiBest && !saved.canyonBest);
    assert(!saved.tokyoBest && !saved[city?"practiceBest":"canyonBest"]);
    assert(!saved.saharaBest && !saved.journeyBest && !saved.best);
    await image("finish");
    const retry=await frame("restart");
    assert.equal(retry.tick,start.tick);
    assert.equal(retry.score,0);
    assert.equal(retry.stage,previous);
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
