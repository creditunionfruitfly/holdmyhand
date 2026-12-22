import {test} from "node:test";
import assert from "node:assert/strict";
import {changeAudio, checkHtml, config, cueFiles} from "../../.github/scripts/production.mjs";

test("store checks the extracted site including paths and case collisions",()=>{
  const home={path:"index.html",bytes:5};
  const rows=[home,{path:"assets/music/overture.mp3",bytes:10}];
  const limits={total:15,files:2,single:10,path:25};
  assert.equal(checkHtml(rows,limits).total,15);
  for(const key of Object.keys(limits))
    assert.throws(()=>checkHtml(rows,{...limits,[key]:limits[key]-1}));
  assert.throws(()=>checkHtml(rows.slice(1)));
  for(const path of ["INDEX.HTML","../note","itch/../index.html",".env","/index.html"])
    assert.throws(()=>checkHtml([home,{path,bytes:1}]));
  assert.throws(()=>checkHtml([home,{path:"run.wasm",bytes:config.html.single+1}]));
});

test("each production MP3 replaces exactly one stem or bank, preserving cue offsets",()=>{
  const clip={frames:12,offset:120};
  const plan={bed:{file:"wind.wav",sha256:"source",clips:[clip]},tiers:[{stems:[{file:"run.wav"}]}]};
  const hashes=new Map([["run.wav","a"],["wind.wav","b"]]);
  const converted=changeAudio(plan,hashes);
  assert.deepEqual(cueFiles(plan),new Set(["wind.wav"]));
  assert.deepEqual(converted.bed,{file:"wind.mp3",sha256:"b",clips:[clip],dualMono:true});
  assert.equal(plan.bed.dualMono,undefined);
  assert.deepEqual(converted.tiers[0].stems[0],{file:"run.mp3",sha256:"a"});
  assert.equal(plan.bed.file,"wind.wav");
  assert.throws(()=>changeAudio([plan,plan],hashes));
  assert.throws(()=>changeAudio(plan.bed,hashes));
  assert.throws(()=>changeAudio(plan,new Map()));
});
