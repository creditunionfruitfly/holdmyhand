import { chromium } from "playwright";
import assert from "node:assert/strict";
import { serve } from "../../tools/serve.mjs";
import { read } from "../../tools/engine/metrics.mjs";

const {width,height} = read("stages").view;
const {server,url} = await serve({prefix:"/holdmyhand/base-check/"});
const errors=[], files=new Set();
let browser;
try {
  browser=await chromium.launch({args:["--mute-audio","--enable-gpu",
    ...(process.platform==="darwin"?["--use-angle=metal"]:[])]});
  const page=await browser.newPage({viewport:{width,height}});
  page.on("pageerror",e=>errors.push(e.message));
  page.on("console",m=>{if(m.type()==="error") errors.push(m.text());});
  page.on("request",r=>{if(/\.wav(?:\.dfl)?$/.test(r.url()))files.add(r.url());});
  await page.addInitScript(()=>{
    const log=window.check={motors:[],stops:0,sources:0,meters:[]};
    const pad={index:0,axes:[0,0],connected:true,mapping:"standard",buttons:[],
      vibrationActuator:{
        async playEffect(kind,values){ log.motors.push({kind,...values}); },
        async reset(){ ++log.stops; }
      }};
    Object.defineProperty(navigator,"getGamepads",{value:()=>[pad]});
    const connect=AudioNode.prototype.connect;
    AudioNode.prototype.connect=function(target,...args){
      if(this instanceof PannerNode && this.panningModel==="HRTF") ++log.sources;
      if(target===this.context.destination) {
        const analyser=this.context.createAnalyser();
        connect.call(this,analyser);
        log.meters.push(analyser);
      }
      return connect.call(this,target,...args);
    };
    window.peak=()=>{
      let peak=0;
      for(const meter of log.meters) {
        const samples=new Float32Array(meter.fftSize);
        meter.getFloatTimeDomainData(samples);
        for(const x of samples) peak=Math.max(peak,Math.abs(x));
      }
      return peak;
    };
  });
  const key=k=>page.keyboard.press(k);
  const wait=expr=>page.waitForFunction(expr).catch(async e=>{
    console.log(errors,await page.evaluate(()=>[holdMyHand.state,holdMyHand.audio,peak(),
      check.sources,check.motors.length,document.activeElement.id]));
    throw e;
  });
  await page.goto(url+"?scene=play");
  await wait("holdMyHand.settled");
  assert.equal(files.size,0);
  await page.locator("#adjust").click();
  await page.locator("#music").fill("50");
  await key("Escape");
  await page.locator("#go").click();
  await wait("holdMyHand.audio==='enabled' && peak()>0 && check.sources");
  await page.keyboard.down("d");
  await wait("check.motors.some(x=>x.strongMagnitude>0)");
  await page.keyboard.up("d");
  await wait("check.motors.some(x=>x.weakMagnitude>0)");
  await key("Escape");
  await wait("holdMyHand.state==='paused' && peak()===0");
  const count=await page.evaluate(()=>check.motors.length);
  await page.locator("#reduce").check();
  await key("r");
  await wait("holdMyHand.state==='running' && peak()>0");
  await wait("holdMyHand.state==='lost' && peak()===0");
  const {motors,stops,sources}=await page.evaluate(()=>({...check,meters:undefined}));
  assert.equal(motors.length,count);
  assert(motors.some(m=>m.strongMagnitude>0));
  assert(motors.every(m=>m.kind==="dual-rumble" && m.strongMagnitude<=1 && m.weakMagnitude<=1));
  assert(stops && sources);
  assert([...files].every(path=>path.startsWith(url+"assets/audio/")));
  await page.locator("#audible").uncheck();
  await page.reload();
  await wait("holdMyHand.settled");
  assert.equal(await page.locator("#music").inputValue(),"50");
  assert(!await page.locator("#audible").isChecked());
  await key("Enter");
  await wait("holdMyHand.passed");
  assert(await page.evaluate(()=>holdMyHand.audio==="off" && !check.meters.length));
  assert.deepEqual(errors,[]);
  console.log({prints:files.size,messages:count,stops,sources});
} finally {
  await browser?.close();
  server.close();
}
