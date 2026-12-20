// Draw the native menu and live readout on WebGPU with the same atlas,
// target sizing and compositor as the D3D12 player.
import assert from "node:assert/strict";
import { mkdirSync } from "node:fs";
import { chromium } from "playwright";
import { PNG } from "pngjs";
import { serve } from "../../tools/serve.mjs";
import { read } from "../../tools/engine/metrics.mjs";

const {server,url}=await serve({prefix:"/holdmyhand/base-check/"});
const {view}=read("stages"), {widths}=read("presets");
const out="out/paris-review/evidence/native";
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
  await page.goto(url+"?scene=play&quality=balanced&hud=native&audio=0");
  await page.addStyleTag({content:"#quay {opacity:0}"});
  await wait("window.holdMyHand?.settled");
  const shot=async id=>PNG.sync.read(await page.screenshot({path:out+"/"+id+".png"}));
  const home=async width=>{
    await page.setViewportSize({width,height:width*view.height/view.width});
    await wait("holdMyHand.width==="+width+" && holdMyHand.settled");
    const picture=await shot("menu-"+width);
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
  await wait("holdMyHand.visible && holdMyHand.tick>0");
  await shot("crossing");
  await page.keyboard.down("a");
  await wait("holdMyHand.positioned");
  await shot("safe");
  await page.keyboard.up("a");
  assert.deepEqual(errors,[]);
  console.log("Native menu, two target sizes, return to scaled output and live steering passed");
} finally {
  await browser?.close();
  server.close();
}
