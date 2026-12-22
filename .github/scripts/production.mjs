import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { appendFileSync, globSync, lstatSync, mkdirSync, mkdtempSync, readFileSync, renameSync, writeFileSync } from "node:fs";
import { join, resolve, relative, sep } from "node:path";
import { checkedAssets, inventory } from "../../tools/assets.mjs";
import { copyPublic, packSite, verify } from "./assemble-site.mjs";

export const root = resolve("out/production");
export const config = JSON.parse(readFileSync("data/production.json"));
export const { version } = JSON.parse(readFileSync("package.json"));
export const sha = buffer => createHash("sha256").update(buffer).digest("hex");
export const title = "HoldMyHand-" + version + "-";
export const manifest = file => JSON.parse(readFileSync(file,"utf8"));

export function checkHtml(rows, limits = config.html) {
  const names = new Set();
  let total=0, longest=0, largest=0;
  for (const {path,bytes} of rows) {
    assert(/^[A-Za-z0-9_-]+(?:\/[A-Za-z0-9_-]+)*(?:\.[\w-]+)+$/.test(path), path);
    assert(!names.has(path.toLowerCase()), "Duplicate " + path);
    names.add(path.toLowerCase());
    assert(Number.isSafeInteger(bytes) && bytes>0 && bytes<=limits.single, path);
    assert(path.length<=limits.path, path);
    largest=Math.max(largest,bytes);
    longest=Math.max(longest,path.length);
    total+=bytes;
  }
  assert(rows.some(r=>r.path==="index.html"), "Missing root index.html");
  assert(total<=limits.total && rows.length<=limits.files, "Exceeded extracted HTML5 budget");
  return { files:rows.length, total, largest, longest };
}

export function filesAt(folder) {
  const rows=[];
  for(const f of globSync("**/*",{cwd:folder,dot:true}).sort()) {
    const file=join(folder,f);
    const stat=lstatSync(file);
    if(stat.isDirectory()) continue;
    assert(stat.isFile(),file);
    rows.push({path:relative(folder,file).split(sep).join("/"),bytes:stat.size,sha256:sha(readFileSync(file))});
  }
  return rows;
}

export function zip(dir,target) {
  const file=join(root,title+target+".zip");
  execFileSync(process.platform==="win32"?"python":"python3",[".github/scripts/archive.py",dir,file,target],{stdio:"inherit"});
  console.log(target,lstatSync(file).size,"bytes");
}

export function changeAudio(plan, hashes) {
  const seen=new Set();
  const visit=value=>{
    if(!value || typeof value!=="object") return;
    if(Object.hasOwn(value,"file")) {
      assert(hashes.has(value.file) && value.file.endsWith(".wav") && !seen.has(value.file),value.file);
      seen.add(value.file);
      value.sha256=hashes.get(value.file);
      value.file=value.file.replace(/\.wav$/,".mp3");
    }
    for(const field of Object.values(value)) visit(field);
  };
  const copy=structuredClone(plan);
  visit(copy);
  assert.equal(seen.size,hashes.size,"Unexpected WAV in inventory");
  return copy;
}

async function produce() {
  assert(readFileSync("CMakeLists.txt","utf8").includes("project(HoldMyHand VERSION "+version+" "));
  const commit=execFileSync("git",["rev-parse","HEAD"],{encoding:"utf8"}).trim();
  if(process.env.GITHUB_REF_TYPE==="tag") assert.equal(process.env.GITHUB_REF_NAME,"v"+version);
  mkdirSync(root,{recursive:true});
  const site=join(mkdtempSync(join(root,"web-")),"site");
  const source="out/web/site";
  copyPublic(source,site);
  verify(site);
  const index=inventory();
  const audio=new Map([...index].filter(([p])=>p.endsWith(".wav")));
  const art=new Map([...index].filter(([p])=>!audio.has(p)));
  const hashes=new Map();
  const ffmpeg=process.env.FFMPEG || "ffmpeg";
  mkdirSync(join(site,"assets/audio"),{recursive:true});
  for(const [path,pcm] of checkedAssets(source,audio)) {
    const to=join(site,"assets",path.replace(/\.wav$/,".mp3"));
    // Seekable output lets libmp3lame record the encoder delay and tail padding.
    execFileSync(ffmpeg,["-nostdin","-hide_banner","-loglevel","error","-i","pipe:0",
      "-map_metadata","-1","-c:a","libmp3lame","-q:a",String(config.pack.mp3Quality),"-write_xing","1",to],{input:pcm});
    hashes.set(path.slice("audio/".length),sha(readFileSync(to)));
  }
  const {arrangement}=await import("../../out/web/site/arrangement.mjs");
  writeFileSync(join(site,"arrangement.mjs"),"export const arrangement = "+JSON.stringify(changeAudio(arrangement,hashes))+";\n");
  packSite(source,site,art,{level:config.pack.deflate});
  const edition={version,commit,channel:"itch"};
  appendFileSync(join(site,"archive.mjs"),"\nObject.assign(edition,"+JSON.stringify(edition)+");\n");
  writeFileSync(join(site,"version.json"),JSON.stringify(edition)+"\n");
  // Serve modules as .js even on hosts without a .mjs MIME mapping.
  for(const path of ["index.html",...globSync("*.mjs",{cwd:site})]) {
    const file=join(site,path);
    writeFileSync(file,readFileSync(file,"utf8").replaceAll(".mjs\"", ".js\"").replaceAll(".mjs'",".js'"));
    if(file.endsWith(".mjs")) renameSync(file,file.slice(0,-4)+".js");
  }
  const rows=filesAt(site);
  const summary=checkHtml(rows);
  assert.equal(rows.filter(r=>r.path.endsWith(".mp3")).length,audio.size);
  console.log(edition,summary,"audio files",audio.size);
  zip(site,"HTML5");
  writeFileSync(join(root,"web.json"),JSON.stringify({edition,summary,rows,site:relative(root,site).split(sep).join("/")},null,2)+"\n");
}
if(import.meta.main) await produce();
