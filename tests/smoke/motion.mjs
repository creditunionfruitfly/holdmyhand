// Compare the same input and render timestamps on one device. Chromium
// owns all WebGPU objects and executes the unmodified builds and workers.
import assert from "node:assert/strict";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { read } from "../../tools/engine/metrics.mjs";

const { url, server } = await serve({prefix:"/holdmyhand/base-check/"});
const { width,height } = read("stages").view;
const { hz,max_frame_seconds:limit } = read("run");
const errors = [];
let browser;
async function run(mode,quality) {
  const page = await browser.newPage({ viewport:{width,height} });
  page.on("console",m=>{ if (m.type()==="error") errors.push(m.text()); });
  page.on("pageerror",e=>errors.push(e.message));
  await page.addInitScript(()=>{
    const raf = window.requestAnimationFrame.bind(window);
    window.requestAnimationFrame = fn => {
      if (fn.name !== "draw" || window.holdMyHand?.scene !== "play") return raf(fn);
      window.paint = fn;
      return 0;
    };
  });
  await page.goto(url+"?scene=play&groom="+mode+"&quality="+quality);
  await page.waitForFunction(()=>window.paint || window.holdMyHand?.message);
  const result = await page.evaluate(async ({hz,limit})=>{
    const state = window.holdMyHand;
    const canvas = document.querySelector("canvas");
    const ctx = new OffscreenCanvas(canvas.width,canvas.height).getContext("2d");
    const frames = [];
    let time = 0;
    async function draw(ticks) {
      time += ticks*1000/hz;
      if (state.message) throw Error(state.message);
      await window.paint(time);
      if (state.message) throw Error(state.message);
      ctx.drawImage(canvas,0,0);
      const rgba = ctx.getImageData(0,0,canvas.width,canvas.height).data;
      const hash = await crypto.subtle.digest("SHA-256",rgba);
      frames.push([state.tick,state.hand,...new Uint8Array(hash)]);
    }
    const press = (code, type="keydown")=>dispatchEvent(new KeyboardEvent(type,{code}));
    await draw(0);
    press("Enter");
    await draw(0);
    press("KeyA");
    await draw(1.25);
    await draw(.75);
    await draw(limit*hz);
    press("KeyA","keyup");
    press("Space");
    await draw(limit*hz);
    await draw(limit*hz);
    press("KeyR");
    await draw(0);
    await draw(1.25);
    return {frames,samples:state.samples,quality:state.quality,workers:state.solverWorkers,adapter:state.capabilities};
  },{hz,limit});
  await page.close();
  assert.deepEqual(errors,[]);
  assert.equal(result.quality,quality);
  const preset = quality[0].toUpperCase()+quality.slice(1);
  assert.equal(result.samples,read("presets")[preset].scene_samples);
  assert.equal(result.adapter.isFallbackAdapter,false);
  assert.equal(result.frames[2][0],1);
  assert.equal(result.frames[3][0],2);
  assert.equal(result.frames.at(-1)[0],1);
  assert.notDeepEqual(result.frames[2],result.frames.at(-1));
  if (mode==="auto") assert(result.workers>1);
  return result.frames;
}

try {
  const args = ["--mute-audio","--enable-gpu"];
  if (process.platform === "darwin") args.push("--use-angle=metal");
  browser = await chromium.launch({args});
  for (const quality of ["performance","balanced","smooth","cinematic"]) {
    const reference = await run("worker",quality);
    const split = await run("auto",quality);
    for (const [i,row] of split.entries()) assert.deepEqual(row,reference[i],"Difference at sample "+i);
    console.log(quality,split.length+" matching rendered samples including subframes, a jump and a restart.");
  }
} finally {
  await browser?.close();
  server.close();
}
