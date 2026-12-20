// Local preview on macOS. Only the web player goes in the application.
// Chrome for Testing is an optional, unmodified sibling on the developer's Mac.
import assert from "node:assert/strict";
import { execFileSync as exec } from "node:child_process";
import { existsSync, globSync, lstatSync, mkdirSync, mkdtempSync, renameSync, writeFileSync } from "node:fs";
import { maxHeaderSize } from "node:http";
import { dirname, join, resolve } from "node:path";
import { chromium } from "playwright";
import { PNG } from "pngjs";
import { copyAssets } from "../assets.mjs";
import { copyPublic, verify } from "../../.github/scripts/assemble-site.mjs";
import { read } from "./metrics.mjs";

assert.equal(process.platform,"darwin","Run this after the web build on your Mac");
const folder=resolve(process.env.HMH_REVIEW ?? "out/paris-review");
mkdirSync(folder,{recursive:true});
const stage=mkdtempSync(join(folder,".assembly-"));
const name="HoldMyHand.app";
const target=join(folder,name);
const app=join(stage,name);
const contents=join(app,"Contents");
const resources=join(contents,"Resources");
const site=join(resources,"site");
const binary=join(contents,"MacOS","HoldMyHand");
mkdirSync(dirname(binary),{recursive:true});
const commit=exec("git",["rev-parse","HEAD"],{encoding:"utf8"}).trim();
copyPublic("out/web/site",site);
copyAssets("out/web/site",site);
verify(site);
const version={channel:"review",commit,builtAt:new Date().toISOString()};
writeFileSync(join(site,"version.json"),JSON.stringify(version));
const files=globSync("**/*",{cwd:site}).filter(p=>lstatSync(join(site,p)).isFile()).sort();
assert(files.includes("play.mjs") && !files.includes("timing.mjs"));
writeFileSync(join(resources,"preview.json"),JSON.stringify({files,port:read("preview").port,maxHeaderBytes:maxHeaderSize}));
writeFileSync(join(contents,"Info.plist"),`<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleIdentifier</key><string>game.holdmyhand.Review</string>
<key>CFBundleName</key><string>HoldMyHand</string>
<key>CFBundleExecutable</key><string>HoldMyHand</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleIconFile</key><string>HoldMyHand</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>`);

// Trace the two obround links from play.mjs at the macOS iconset sizes.
const icons=join(stage,"HoldMyHand.iconset");
mkdirSync(icons);
const {palette}=read("lettering");
const rgb=k=>Buffer.from(palette[k].slice(0,6),"hex");
const ink=rgb("ink"),gold=rgb("gold"),paper=rgb("paper");
const angle=38*Math.PI/180;
const link=(x,y)=>Math.abs(Math.hypot(Math.max(0,Math.abs(x*Math.cos(angle)-y*Math.sin(angle))-7.5),
  x*Math.sin(angle)+y*Math.cos(angle))-7)-2;
for(const side of [16,32,128,256,512]) for(const scale of [1,2]){
  const w=side*scale;
  const image=new PNG({width:w,height:w});
  const px=64/w;
  const cover=d=>Math.min(1,Math.max(0,.5-d/px));
  for(let i=0;i<w*w;++i) {
    const x=(i%w+.5)*px-32,y=(Math.floor(i/w)+.5)*px-32;
    const a=cover(link(x+10,y)),b=cover(link(x-10,y));
    const edge=Math.hypot(Math.max(0,Math.abs(x)-16),Math.max(0,Math.abs(y)-16))-12;
    for(let k=0;k<3;++k) {
      const under=ink[k]*(1-a)+gold[k]*a;
      image.data[4*i+k]=Math.round(under*(1-b)+paper[k]*b);
    }
    image.data[4*i+3]=Math.round(255*cover(edge));
  }
  writeFileSync(join(icons,"icon_"+side+"x"+side+(scale===2?"@2x":"")+".png"),PNG.sync.write(image));
}
exec("iconutil",["-c","icns",icons,"-o",join(resources,"HoldMyHand.icns")]);
exec("swiftc",["-O","-module-cache-path",resolve("out/preview-modules"),"tools/engine/HoldMyHand.swift","-o",binary]);
exec("codesign",["--sign","-",app]);
exec("codesign",["--verify","--strict",app]);
const runtime=join(folder,"Runtime");
const chrome=chromium.executablePath();
if (existsSync(chrome) && !existsSync(runtime)) {
  exec("ditto",[resolve(chrome,"../../../.."),join(stage,"Runtime")]);
  renameSync(join(stage,"Runtime"),runtime);
}
if(existsSync(target)) {
  assert(existsSync(join(target,"Contents/Resources/preview.json")),"Move the unrelated app before rebuilding");
  renameSync(target,join(stage,"Previous.app"));
}
renameSync(app,target);
console.log(target,commit,files.length,"served files");
