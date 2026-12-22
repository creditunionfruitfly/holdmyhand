import assert from "node:assert/strict";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { read } from "../../tools/engine/metrics.mjs";
import { mkdirSync } from "node:fs";

const {server,url} = await serve({prefix:"/holdmyhand/base-check/"});
const {width,height} = read("stages").view;
const {widths,movingGuides} = read("presets");
const errors=[];
const out="out/smoke/quality";
mkdirSync(out,{recursive:true});
let browser;
try {
  const args=["--mute-audio","--enable-gpu"];
  if (process.platform==="darwin") args.push("--use-angle=metal");
  browser = await chromium.launch({args});
  const page = await browser.newPage({viewport:{width,height},deviceScaleFactor:2});
  page.on("console",m=>{if(m.type()==="error")errors.push(m.text());});
  page.on("pageerror",e=>errors.push(e.message));
  const state=()=>page.evaluate(()=>window.holdMyHand);
  const wait=async quality=>{
    await page.waitForFunction(q=>window.holdMyHand?.message ||
      (window.holdMyHand?.quality===q && holdMyHand.settled),quality);
    const s=await state();
    assert(!s.message,s.message);
    assert.equal(s.tick,0);
    assert.equal(s.state,"ready");
    assert.equal(s.hand,"right");
    assert.equal(s.capabilities.isFallbackAdapter,false);
    assert.equal(await page.locator("#renderer").inputValue(),quality);
    assert.equal(await page.locator("#view").isVisible(),true);
    assert.equal(s.width*height,s.height*width);
    assert.equal(s.samples,["cinematic","smooth"].includes(quality)?4:1);
    assert.equal(s.stride,read("hair").guides/movingGuides[quality==="auto"?"performance":quality]);
    if(quality==="auto") assert(s.probe.queue>0 && s.probe.pixels===width*height && s.width>=read("presets").autoWidth);
    else assert.equal(s.width,widths[quality]);
    assert.deepEqual(errors,[]);
    console.log(quality,s.width,s.height,s.samples);
  };
  const link = url+"?scene=play&hand=right";
  await page.goto(link);
  await wait("auto");
  await page.screenshot({path:out+"/auto.png"});
  for (const q of ["cinematic","high","balanced","smooth","performance"]) {
    await page.locator("#renderer").selectOption(q);
    await page.waitForURL("**/*quality="+q);
    await wait(q);
  }
  await page.goto(link);
  await wait("performance");
  await page.keyboard.press("Enter");
  await page.waitForFunction(()=>holdMyHand.tick>0);
  await page.keyboard.press("Escape");
  await page.waitForFunction(()=>holdMyHand.state==="paused");
  assert.equal(await page.locator("#renderer").isVisible(),false);
  assert.deepEqual(errors,[]);
} finally {
  await browser?.close();
  server.close();
}
