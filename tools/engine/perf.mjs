import { execFileSync } from "node:child_process";
import { appendFileSync, existsSync, mkdirSync, writeFileSync } from "node:fs";
import { cpus, totalmem } from "node:os";
import { resolve } from "node:path";
import assert from "node:assert/strict";
import { parseArgs } from "node:util";
import { chromium } from "playwright";
import { serve } from "../serve.mjs";
import { read, hardware, summarize, markdown, windowsResult } from "./metrics.mjs";

const { values: { stage, build, hand, silent, log } } = parseArgs({ options: {
  stage:{type:"string",default:"1"}, build:{type:"string",default:"web"},
  hand:{type:"string",default:"left"}, silent:{type:"boolean"}, log:{type:"boolean",default:true}
}, allowNegative:true });
assert(stage==="1" && ["web","windows"].includes(build),"Use --stage 1 --build web or windows");
assert(["left","right"].includes(hand),"Use --hand left or right");
assert(build!=="windows" || process.platform==="win32","Run the Windows profile in a VS x64 shell");
const { width, height } = read("stages").view;
const { seed, autoplay_seconds: seconds } = read("run");
const timeout = seconds*10000; // Same watchdog as smoke.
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
    const query = new URLSearchParams({scene:"lookdev",stage:"paris",timing:1,clean:1,frame:0,seed,hand});
    await page.goto(url+"?"+query);
    await page.waitForFunction(()=>window.holdMyHand?.settled ||
      ["failed","unsupported"].includes(window.holdMyHand?.state));
    const initial = await page.evaluate(()=>window.holdMyHand);
    assert.equal(initial.state,"paused",initial.message);
    const adapter = hardware(initial.capabilities);
    assert(initial.capabilities.features.includes("timestamp-query"));
    await page.keyboard.press(audio?"a":"Space");
    await page.waitForFunction(()=>["complete","failed"].includes(window.holdMyHand.state));
    const result = await page.evaluate(async()=>({state:window.holdMyHand,
      frames:await window.hmhTiming.report()}));
    assert.equal(result.state.state,"complete",result.state.message);
    assert.equal(result.state.audio,audio?"enabled":"off");
    assert.equal(result.state.hand,hand);
    await page.waitForFunction(()=>window.holdMyHand.settled);
    await page.screenshot({path:evidence+"/finished.png"});
    assert.deepEqual(errors,[]);
    return {adapter,...result};
  } finally {
    await browser?.close();
    server.close();
  }
}
function windows() {
  return windowsResult(execFileSync(folder+"/holdmyhand.exe",[
    "--timing","--smoke","--scene","lookdev","--stage","paris","--hand",hand,"--seed",String(seed)
  ],{encoding:"utf8",timeout}));
}

compile();
const date = new Date().toISOString();
const evidence = folder+"/runs/"+date.replaceAll(":","-");
mkdirSync(evidence,{recursive:true});
const commit = git("rev-parse","HEAD") + (git("status","--porcelain","--","src","shaders","data","assets") ? " + edits" : "");
const machine = cpus()[0].model+" · "+Math.round(totalmem()/2**30)+" GiB";
const { frames, ...device } = build==="web" ? await web(evidence) : windows();
const entry = {date,commit,machine,...device,build,hand,seed,width,height,audio,report:summarize(frames)};
writeFileSync(evidence+"/samples.json",JSON.stringify({...entry,frames})+"\n");
const text = markdown(entry);
writeFileSync(evidence+"/results.md",text);
console.log(text+"Evidence in "+evidence);
if (log) {
  mkdirSync("docs/perf",{recursive:true});
  const path = "docs/perf/"+date.slice(0,10)+".md";
  appendFileSync(path,(existsSync(path)?"":"# Performance trials\n\n")+text);
}
