import { execFileSync } from "node:child_process";
import { appendFileSync, existsSync, mkdirSync, writeFileSync } from "node:fs";
import { cpus, totalmem } from "node:os";
import { resolve } from "node:path";
import assert from "node:assert/strict";
import { parseArgs } from "node:util";
import { chromium } from "playwright";
import { serve } from "../serve.mjs";
import { player } from "../../tests/smoke/route.mjs";
import { read, hardware, summarize, markdown, windowsResult, crossing, district, finale, passage, descent, routeInfo } from "./metrics.mjs";

const { values: { stage, build, hand, silent, log, scene, quality } } = parseArgs({ options: {
  stage:{type:"string",default:"1"}, build:{type:"string",default:"web"},
  scene:{type:"string",default:"lookdev"}, quality:{type:"string"},
  hand:{type:"string",default:"left"}, silent:{type:"boolean"}, log:{type:"boolean",default:true}
}, allowNegative:true });
const {number,polar,neva,australia,miami,tokyo,desert,journey,crossings,stage:finish,smoke}=routeInfo(scene);
assert(["web","windows"].includes(build) && stage===String(number),
  "Choose --stage 1 or --stage 2 --scene journey or --stage 3 --scene sahara or --stage 4 --scene tokyo or --stage 5 --scene miami or --stage 6 --scene australia or --stage 7 --scene neva or --stage 8 --scene polar or --stage 10 --scene finale with --build web or windows");
assert(["left","right"].includes(hand),"Use --hand left or right");
assert(build!=="windows" || process.platform==="win32","Run the Windows profile in a VS x64 shell");
const play=scene==="play" || journey;
assert(play || (scene==="lookdev" && !quality),"Choose --scene play, journey, sahara, tokyo, miami, australia, neva, polar or finale with a renderer, or --scene lookdev");
const tier=quality ?? (play ? build==="web"?"auto":"balanced" : "cinematic");
const limits=read("presets").widths;
assert((tier==="auto" && build==="web") || (tier!=="_source" && Object.hasOwn(limits,tier)),"Unsupported renderer for this player");
const view=read("stages").view;
const width=play && tier!=="auto" ? Math.max(view.width,limits[tier]) : view.width;
const height=width*view.height/view.width;
const { seed, autoplay_seconds: seconds } = read("run");
const timeout = Math.max(seconds*10000,play ? 2*smoke.ticks*1000/read("run").hz : 0); // Same watchdog as smoke.
const folder = "out/perf/"+build;
const audio = build==="web" && !silent;
const git = (...args) => execFileSync("git",args,{encoding:"utf8"}).trim();

function compile() {
  const args = ["--preset",build,"-B",folder,"-DHMH_GPU_TIMING=ON"];
  const glm = resolve("out",build,"_deps","glm-src");
  if (existsSync(glm+"/CMakeLists.txt")) args.push("-DFETCHCONTENT_SOURCE_DIR_GLM="+glm);
  execFileSync("cmake",args,{stdio:"inherit"});
  execFileSync("cmake",["--build",folder,"--target","holdmyhand"],{stdio:"inherit"});
}

async function web(evidence) {
  const { url,server } = await serve({folder:folder+"/site"});
  const errors = [];
  let browser;
  try {
    const args = ["--mute-audio","--enable-gpu"];
    if (process.platform==="darwin") args.push("--use-angle=metal");
    browser = await chromium.launch({args});
    const page = await browser.newPage({viewport:{width,height},deviceScaleFactor:1});
    page.on("console",m=>{if (m.type()==="error")errors.push(m.text())});
    page.on("pageerror",e=>errors.push(e.message));
    page.setDefaultTimeout(timeout);
    // Poll against the real course clock. Never drive simulation time
    // from the benchmark. The physical-device load includes missed frames.
    if(play) await player(page,read);
    const query = new URLSearchParams(play ? {scene,timing:1,seed,hand,quality:tier,audio:+audio} :
      {scene,stage:"paris",timing:1,clean:1,frame:0,seed,hand});
    if(journey && audio) query.set("preload","audio");
    await page.goto(url+"?"+query);
    await page.waitForFunction(()=>window.holdMyHand?.settled ||
      ["failed","unsupported"].includes(window.holdMyHand?.state));
    const initial = await page.evaluate(()=>window.holdMyHand);
    assert.equal(initial.state,play?"ready":"paused",initial.message);
    const adapter = hardware(initial.capabilities);
    if(journey && audio) assert(initial.soundReady,"Missing local sound bank");
    assert(initial.capabilities.features.includes("timestamp-query"));
    await page.keyboard.press(play?"Enter":audio?"a":"Space");
    if(play && audio) await page.waitForFunction(()=>["enabled","unavailable"].includes(holdMyHand.audio));
    if(play && audio) assert.equal(await page.evaluate(()=>holdMyHand.audio),"enabled");
    await page.waitForFunction(()=>["complete","won","lost","failed"].includes(window.holdMyHand.state));
    const result = await page.evaluate(async()=>({state:window.holdMyHand,
      frames:await window.hmhTiming.report()}));
    assert.equal(result.state.state,play?"won":"complete",result.state.message);
    if(play) {
      assert.equal(result.state.hearts,read("run").paris.hearts);
      assert.equal(result.state.passed,crossings);
      assert.equal(result.state.stage,finish);
      assert.equal(result.state.tick,smoke.ticks);
      assert.equal(result.state.score,smoke.score);
    } else assert.equal(result.state.audio,audio?"enabled":"off");
    assert.equal(result.state.hand,hand);
    await page.waitForFunction(()=>window.holdMyHand.settled);
    await page.screenshot({path:evidence+"/finished.png"});
    assert.deepEqual(errors,[]);
    return {adapter,width:initial.width??width,height:initial.height??height,...result};
  } finally {
    await browser?.close();
    server.close();
  }
}
function windows() {
  return windowsResult(execFileSync(folder+"/holdmyhand.exe",[
    "--timing","--smoke","--scene",scene,"--stage","paris","--hand",hand,"--seed",String(seed),
    ...(play?["--quality",tier]:[])
  ],{encoding:"utf8",timeout}),play?tier:undefined,scene);
}

compile();
const date = new Date().toISOString();
const evidence = folder+"/runs/"+date.replaceAll(":","-");
mkdirSync(evidence,{recursive:true});
const commit = git("rev-parse","HEAD") + (git("status","--porcelain","--","src","shaders","data","assets") ? " + edits" : "");
const machine = cpus()[0].model+" · "+Math.round(totalmem()/2**30)+" GiB";
const { frames, ...device } = build==="web" ? await web(evidence) : windows();
const entry = {date,commit,machine,build,hand,seed,width,height,scene,quality:tier,audio,...device,report:summarize(frames,scene)};
if(journey) entry.sweep=crossing(frames,entry.report);
if(desert) entry.dial=crossing(frames,entry.report,"sahara");
if(tokyo) {
  entry.canyon=crossing(frames,entry.report,"tokyo");
  entry.district=district(frames,"tokyo",miami);
}
if(miami) {
  entry.breaker=crossing(frames,entry.report,"miami");
  entry.beach=district(frames,"miami",australia);
}
if(australia) {
  entry.squall=crossing(frames,entry.report,"australia");
  entry.creek=district(frames,"australia",neva);
}
if(neva) {
  entry.quay=crossing(frames,entry.report,"neva");
  entry.pier=district(frames,"neva",polar);
  entry.impact=finale(frames,polar);
}
if(polar) {
  entry.freeze=crossing(frames,entry.report,"polar");
  entry.shelf=district(frames,"polar",scene==="finale");
  Object.assign(entry,passage(frames,scene==="finale"));
  if(scene==="finale") Object.assign(entry,descent(frames,entry.report));
}
writeFileSync(evidence+"/samples.json",JSON.stringify({...entry,frames})+"\n");
const text = markdown(entry);
writeFileSync(evidence+"/results.md",text);
console.log(text+"Evidence in "+evidence);
if (log) {
  mkdirSync("docs/perf",{recursive:true});
  const path = "docs/perf/"+date.slice(0,10)+".md";
  appendFileSync(path,(existsSync(path)?"":"# Performance trials\n\n")+text);
}
