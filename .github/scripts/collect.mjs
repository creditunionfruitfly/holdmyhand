// Local handoff only. Production ZIPs never become public workflow artifacts.
import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {createHash} from "node:crypto";
import {constants,copyFileSync,createReadStream,existsSync,lstatSync,mkdirSync,readFileSync,writeFileSync} from "node:fs";
import {join} from "node:path";
import {manifest,root,title,version} from "./production.mjs";

const head=execFileSync("git",["rev-parse","HEAD"],{encoding:"utf8"}).trim();
const {edition,summary}=manifest(join(root,"web.json"));
const launch=manifest(join(root,"macOS-test.json"));
const browser=manifest(join(root,"embed.json"));
assert.equal(edition.version,version);
assert.equal(edition.commit,head,"Rebuild the release from this revision");
assert(launch.check.played && launch.check.metadata.commit===head && !browser.mediaOnly);
assert(!execFileSync("git",["status","--porcelain","--untracked-files=normal"],{encoding:"utf8"}).trim(),"Clean the worktree before delivery");
execFileSync("git",["check-ignore","itch/builds/receipt.json"]);
const folder="itch/builds";
const files=[];
for(const target of ["HTML5","Windows","Linux","macOS"]){
  const name=title+target+".zip";
  const from=join(root,name);
  if(target!=="HTML5"){
    const build=manifest(join(root,target+".json"));
    assert(build.commit===head && build.version===version && build.archive===name);
  }
  const hash=createHash("sha256");
  for await(const chunk of createReadStream(from))hash.update(chunk);
  const sha256=hash.digest("hex");
  assert.equal(readFileSync(from+".sha256","utf8").trim(),sha256+"  "+name);
  if(target==="HTML5")assert.equal(sha256,browser.receipt);
  assert(!existsSync(join(folder,name)),"Archive already exists. Retain the earlier kit before collecting again.");
  files.push({name,bytes:lstatSync(from).size,sha256});
}
mkdirSync(folder,{recursive:true,mode:0o700});
for(const {name} of files)copyFileSync(join(root,name),join(folder,name),constants.COPYFILE_EXCL);
writeFileSync(join(folder,title+"receipt.json"),JSON.stringify({edition,summary,files},null,2)+"\n");
writeFileSync(join(folder,title+"SHA256SUMS"),files.map(r=>r.sha256+"  "+r.name+"\n").join(""));
console.log("Local production handoff",files);
