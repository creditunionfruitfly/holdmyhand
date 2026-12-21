// Draw the native menu and live readout on WebGPU with the same atlas,
// target sizing and compositor as the D3D12 player.
import assert from "node:assert/strict";
import { mkdirSync } from "node:fs";
import { chromium } from "playwright";
import { PNG } from "pngjs";
import { serve } from "../../tools/serve.mjs";
import { read } from "../../tools/engine/metrics.mjs";

const ice=process.argv.includes("--polar");
const river=ice || process.argv.includes("--neva");
const inland=river || process.argv.includes("--australia");
const coast=inland || process.argv.includes("--miami"),city=coast || process.argv.includes("--tokyo");
const {server,url}=await serve({prefix:"/holdmyhand/base-check/",folder:process.env.HMH_SITE});
const {view}=read("stages"), {widths}=read("presets");
const out=process.env.HMH_EVIDENCE ?? "out/paris-review/evidence/native"+(ice?"-polar":river?"-neva":inland?"-australia":coast?"-miami":city?"-tokyo":"");
mkdirSync(out,{recursive:true});
const errors=[];
let browser;
try {
  browser=await chromium.launch({args:["--mute-audio","--enable-gpu",
    ...(process.platform==="darwin"?["--use-angle=metal"]:[])]});
  const page=await browser.newPage({viewport:{width:view.width,height:view.height}});
  page.on("console",m=>{ if(m.type()==="error") errors.push(m.text()); });
  page.on("pageerror",e=>errors.push(e.message));
  const wait=async expr=>{
    await page.waitForFunction("("+expr+") || window.holdMyHand?.message");
    assert.equal(await page.evaluate(()=>holdMyHand.message),undefined);
  };
  const scene=ice ? "polar&practice=shelf" : river ? "neva&practice=pier" : inland ? "australia&practice=creek" : coast ? "miami&practice=breaker" : city ? "tokyo&practice=canyon" : "play";
  await page.goto(url+"?scene="+scene+"&quality=balanced&hud=native&audio=0");
  await page.addStyleTag({content:"#quay {opacity:0}"});
  await wait("window.holdMyHand?.settled");
  const shot=id=>page.screenshot({path:out+"/"+id+".png"});
  const home=async (width,mode="menu")=>{
    await page.setViewportSize({width,height:width*view.height/view.width});
    await wait("holdMyHand.width==="+width+" && holdMyHand.settled");
    const picture=PNG.sync.read(await shot(mode+"-"+width));
    const {palette,layout}=read("lettering");
    const y=Math.round((layout.top+layout.meter/2)*width/view.width);
    const index=4*(y*picture.width+Math.round((layout.left+layout.indent)*width/view.width));
    const gold=Buffer.from(palette.gold,"hex");
    for (let i=0;i<3;i++) assert(Math.abs(picture.data[index+i]-gold[i])<=1);
  };
  await home(widths.balanced);
  await home(widths.performance);
  await home(widths.balanced);
  await page.keyboard.press("Enter");
  if(city) {
    const stage=ice?"polar":river?"neva":inland?"australia":coast?"miami":"tokyo";
    await wait("holdMyHand.stage==='"+stage+"' && holdMyHand.state==='running'");
    assert.equal(await page.evaluate(()=>holdMyHand.count),read("hazards")[stage].crossings.length);
    await shot(ice?"shelf":river?"pier":inland?"creek":coast?"breaker":"canyon");
  }
  await wait("holdMyHand.visible && holdMyHand.tick>0");
  if(ice) {
    // Jump the first slot before testing the lateral move at the blade.
    const jump=read("run").paris.jump;
    await wait("holdMyHand.cue===2 && holdMyHand.countdown<="+(jump[2]-jump[0]));
    await page.keyboard.press("Space");
    await wait("holdMyHand.actionWeight>0 && !holdMyHand.passed");
    await shot("jump");
    await wait("holdMyHand.passed===1 && holdMyHand.visible");
  }
  const {cue,hearts,passed}=await page.evaluate(()=>holdMyHand);
  assert.equal(passed,Number(ice));
  assert.equal(hearts,read("run").paris.hearts);
  assert(cue===0 || cue===1);
  const key=cue===0 ? "a" : "d";
  // The clock keeps running while Chromium encodes the crossing image.
  // Steer on the cue and observe the first gate during that capture.
  await page.keyboard.down(key);
  const checkSteering=async()=>{
    await wait("holdMyHand.positioned || holdMyHand.passed>"+passed+" || holdMyHand.state!=='running'");
    const s=await page.evaluate(()=>holdMyHand);
    assert(s.positioned && s.passed===passed && s.cue===cue,"Missed the first steering window");
    await shot("safe");
  };
  await Promise.all([shot("crossing"),checkSteering()]);
  await wait("holdMyHand.passed>"+passed+" || holdMyHand.state!=='running'");
  await page.keyboard.up(key);
  const result=await page.evaluate(()=>holdMyHand);
  assert.equal(result.passed,passed+1);
  assert.equal(result.hearts,hearts);
  await page.locator("#break").evaluate(el=>el.click());
  await wait("holdMyHand.state==='paused' && holdMyHand.settled");
  await home(widths.balanced,"paused");
  assert.deepEqual(errors,[]);
  console.log(scene,"native menu, two target sizes, return to scaled output and live steering passed");
} finally {
  await browser?.close();
  server.close();
}
