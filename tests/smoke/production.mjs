// Exercise the actual ZIP with a different embedding origin and a nested asset base.
import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {createServer} from "node:http";
import {mkdtempSync,readFileSync,rmSync,writeFileSync} from "node:fs";
import {tmpdir} from "node:os";
import {join} from "node:path";
import {chromium,firefox,webkit} from "playwright";
import {root,checkHtml,config,filesAt,manifest,sha,title,version} from "../../.github/scripts/production.mjs";
import {serve} from "../../tools/serve.mjs";

const archive=join(root,title+"HTML5.zip");
const web=manifest(join(root,"web.json"));
const folder=mkdtempSync(join(tmpdir(),"hmh-archive-"));
const mediaOnly=process.argv.includes("--media");
const engine=process.argv.includes("--webkit")?webkit:process.argv.includes("--firefox")?firefox:chromium;
const receipt=readFileSync(archive+".sha256","utf8").trim().split(" ")[0];
assert.equal(sha(readFileSync(archive)),receipt);
const entries=execFileSync("unzip",["-Z1",archive],{encoding:"utf8"}).trim().split("\n");
assert.deepEqual(entries.sort(),web.rows.map(r=>r.path).sort());
assert.equal(web.edition.version,version);
assert.deepEqual(checkHtml(web.rows),web.summary);
const outer=createServer();
let browser,server;
try {
  execFileSync("unzip",["-q",archive,"-d",folder]);
  assert.deepEqual(filesAt(folder),web.rows);
  assert(!entries.some(f=>/\.(mjs|wav|ts|yaml|map)$|^(itch|tools|tests)\//i.test(f)));
  const host=await serve({folder,prefix:"/html/rc/hold-my-hand/"});
  server=host.server;
  await new Promise(ok=>outer.listen(0,"127.0.0.1",ok));
  const parent="http://127.0.0.1:"+outer.address().port+"/";
  outer.on("request",(_,res)=>res.writeHead(200,{"content-type":"text/html"})
    .end('<link rel="icon" href="data:,"><style>*{border:0;margin:0}iframe{width:100vw;height:100vh}</style><iframe allow="autoplay;gamepad;fullscreen" src="'+host.url+'index.html"></iframe>'));
  browser=await engine.launch(engine===chromium?{args:["--enable-gpu","--mute-audio"]}:{});
  const errors=[];
  const context=await browser.newContext();
  const page=await context.newPage();
  page.on("pageerror",e=>errors.push(e.message));
  page.on("response",r=>{if(!r.ok())errors.push(r.url())});
  page.on("console",m=>{if(m.type()==="error")errors.push(m.text())});
  page.on("request",r=>{if(!r.url().startsWith(host.url)&&r.url()!==parent)errors.push(r.url())});
  await page.goto(host.url+"version.json");
  const count=await page.evaluate(async ({base,pairedMaxDelta})=>{
    const {arrangement:a}=await import(base+"arrangement.js");
    const context=new OfflineAudioContext(2,1,a.rate);
    const names=new Set();
    async function inspect(obj,length) {
      if(!obj || typeof obj!=="object") return;
      if(obj.file) {
        const last=obj.clips?.at(-1);
        const frames=last?last.offset+last.frames:obj.frames??length;
        const raw=await (await fetch(base+"assets/audio/"+obj.file)).arrayBuffer();
        const hash=new Uint8Array(await crypto.subtle.digest("SHA-256",raw));
        const audio=await context.decodeAudioData(raw);
        if(!obj.file.endsWith(".mp3") || names.has(obj.file) ||
           obj.sha256!==Array.from(hash,x=>x.toString(16).padStart(2,"0")).join("") ||
           audio.length!==frames || audio.sampleRate!==a.rate || audio.numberOfChannels!==2 ||
           Boolean(last)!==Boolean(obj.dualMono))
          throw Error("Invalid track "+obj.file);
        if(last){
          const left=audio.getChannelData(0),right=audio.getChannelData(1);
          if(!left.every((value,index)=>Math.abs(value-right[index])<=pairedMaxDelta))
            throw Error("Unpaired cue "+obj.file);
        }
        names.add(obj.file);
      }
      for(const child of Object.values(obj))await inspect(child,obj.loopLength??length);
    }
    await inspect(a);
    return names.size;
  },{base:host.url,...config.audioCheck});
  assert.equal(count,entries.filter(f=>f.endsWith(".mp3")).length);
  console.log("Verified",count,"MP3s in",browser.browserType().name(),browser.version(),"and",web.summary);
  if(!mediaOnly){
    await page.goto(parent);
    const frame=page.frames().find(f=>f.url().startsWith(host.url));
    assert(frame);
    await frame.waitForFunction(()=>["ready","failed","unsupported"].includes(window.holdMyHand?.state),null,{timeout:150000});
    const initial=await frame.evaluate(()=>holdMyHand);
    assert.equal(initial.state,"ready",initial.message);
    assert.equal(initial.version,version);
    assert.equal(initial.channel,"itch");
    assert.equal(initial.reviewStarts,false);
    await frame.locator("#go").click();
    await frame.waitForFunction(()=>holdMyHand.audio==="enabled" && holdMyHand.tick>0,null,{timeout:30000});
    await frame.locator("#break").click();
    await frame.waitForFunction(()=>holdMyHand.state==="paused");
    await page.screenshot({path:join(root,"embed.png")});
    console.log("Embedded start, audio, pause",initial.capabilities);
  }
  assert.deepEqual(errors,[]);
  const report=mediaOnly?"media.json":"embed.json";
  writeFileSync(join(root,engine===chromium?report:engine.name()+"-"+report),JSON.stringify({receipt,count,...web.summary,mediaOnly})+"\n");
}finally{
  await browser?.close();
  server?.close(); outer.close();
  rmSync(folder,{recursive:true,force:true});
}
