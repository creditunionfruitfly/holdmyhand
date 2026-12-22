import assert from "node:assert/strict";
import {mkdtempSync,rmSync,writeFileSync} from "node:fs";
import {join} from "node:path";
import {tmpdir} from "node:os";
import {_electron} from "playwright";
import {manifest,root,version} from "../../.github/scripts/production.mjs";

const target={darwin:"macOS",linux:"Linux",win32:"Windows"}[process.platform];
const build=manifest(join(root,target+".json"));
const data=mkdtempSync(join(tmpdir(),"hmh-desktop-"));
const shell=process.argv.includes("--shell");
const errors=[];
let app;
try{
  app=await _electron.launch({
    executablePath:process.env.HMH_APP_BINARY || join(root,build.binary),
    args:["--user-data-dir="+data,"--mute-audio",...(shell?["--disable-gpu"]:[])]
  });
  const page=await app.firstWindow();
  page.on("pageerror",e=>errors.push(e.message));
  page.on("console",m=>{
    if(m.type()==="error" && m.location().url!=="holdmyhand://player/main.cjs") errors.push(m.text());
  });
  page.on("request",req=>{if(!req.url().startsWith("holdmyhand://player/"))errors.push(req.url())});
  const identity=await app.evaluate(({app,BrowserWindow})=>{
    const options=BrowserWindow.getAllWindows()[0].webContents.getLastWebPreferences();
    return {name:app.getName(),version:app.getVersion(),packaged:app.isPackaged,electron:process.versions.electron,
      sandbox:options.sandbox,isolated:options.contextIsolation,node:options.nodeIntegration};
  });
  assert.deepEqual(identity,{name:"HoldMyHand",version,packaged:true,electron:build.electron,
    sandbox:true,isolated:true,node:false});
  await page.waitForFunction(()=>!!window.holdMyHand);
  const check=await page.evaluate(async()=>{
    const wasm=await fetch("./holdmyhand.wasm");
    const valid=WebAssembly.validate(await wasm.arrayBuffer());
    const metadata=await(await fetch("./version.json")).json();
    const denied=await fetch("./main.cjs").then(r=>r.status===404,()=>true);
    localStorage.setItem("holdmyhand-test","ok");
    return {valid,secure:isSecureContext,metadata,denied,
      stored:localStorage.getItem("holdmyhand-test"),node:typeof require};
  });
  assert.equal(check.metadata.version,version);
  assert.equal(check.metadata.commit,build.commit);
  assert(check.valid&&check.secure&&check.denied&&check.stored==="ok"&&check.node==="undefined");
  if(!shell) {
    await page.waitForFunction(()=>["ready","failed","unsupported"].includes(holdMyHand.state),null,{timeout:180000});
    const initial=await page.evaluate(()=>holdMyHand);
    assert.equal(initial.state,"ready",initial.message);
    assert.equal(initial.reviewStarts,false);
    assert.equal(initial.capabilities.isFallbackAdapter,false);
    await page.screenshot({path:join(root,target+"-ready.png")});
    await page.locator("#go").click();
    await page.waitForFunction(()=>holdMyHand.audio==="enabled"&&holdMyHand.tick>0);
    await page.locator("#break").click();
    await page.waitForFunction(()=>holdMyHand.state==="paused");
    await page.locator("#go").click();
    await page.waitForFunction(()=>holdMyHand.state==="running"&&holdMyHand.tick>0);
    await page.screenshot({path:join(root,target+"-play.png")});
    check.gpu=initial.capabilities;
    check.played=true;
  }
  assert.deepEqual(errors,[]);
  const report={identity,check,shell};
  console.log(report);
  writeFileSync(join(root,target+"-test.json"),JSON.stringify(report,null,2)+"\n");
}finally{
  await app?.close();
  rmSync(data,{recursive:true,force:true});
}
