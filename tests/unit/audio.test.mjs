import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { measure, pcm, audio } from "../../tools/audio/meter.mjs";
import { inspectStem, checkScore, checkSounds, pair } from "../../tools/audio/check.mjs";

import { checkRain, checkCoast, checkCreek, checkNeva, checkPolar } from "../../tools/audio/bends.mjs";

const source = () => JSON.parse(readFileSync("audio/score/manifest.json"));

test("silent samples and a mono K-weighting reference", () => {
  const silence = new Float64Array(audio.rate);
  assert.equal(measure([silence]).lufs,-Infinity);
  // ITU-R BS.1770-5 Annex 1 calibration, full-scale 1 kHz in one front channel.
  const tone = silence.map((_,i) => Math.sin(2*Math.PI*audio.meter.tone*i/audio.rate));
  const mono = measure([tone]);
  assert(Math.abs(mono.lufs - 10*Math.log10(.5)) < audio.meter.tolerance);
  assert(Math.abs(measure([tone,tone]).lufs) < audio.meter.tolerance);
  const padded = new Float64Array(4*tone.length);
  padded.set(tone);
  assert(measure([padded]).lufs > mono.lufs + 10*Math.log10(.5));
});

test("PCM header, exact loop, seam, level and content all matter", () => {
  const {loopLength, stems:[stem]} = source().tiers[0];
  const bytes = readFileSync("assets/audio/" + stem.file);
  assert.throws(() => pcm(bytes.subarray(0,-2)));
  assert.throws(() => pcm(bytes,1));
  assert.throws(() => inspectStem(stem,bytes,loopLength-1),/last stereo frame/);
  assert.throws(() => inspectStem({...stem,lufs:0},bytes,loopLength),/loudness/);
  const first = bytes.readInt16LE(44);
  bytes.writeInt16LE(2048,44);
  assert.throws(() => inspectStem(stem,bytes,loopLength),/seam/);
  bytes.writeInt16LE(first,44);
  bytes[bytes.length/2] ^= 1;
  assert.throws(() => inspectStem(stem,bytes,loopLength),/unreviewed/);
});

test("all layers switch on an exact bar", () => {
  const score = source();
  score.tiers[0].bar++;
  assert.throws(() => checkScore(score),/fractional/);
});

test("the temple takes over on the same bar at every tempo", () => {
  const second=JSON.parse(readFileSync("audio/score/temple.json"));
  pair(source(),second);
  second.tiers.at(-1).loopLength--;
  assert.throws(()=>pair(source(),second),/share a clock/);
});

test("Journey has a seekable room print and a separate bank for the lock", () => {
  const fx=JSON.parse(readFileSync("audio/sfx/temple.json"));
  const paris=JSON.parse(readFileSync("audio/sfx/manifest.json"));
  assert.equal(fx.stereo.frames,2*source().tiers[0].loopLength);
  assert.deepEqual(fx.mono.clips.map(s=>s.name),["boulder","pendulum","fracture","dart","aperture"]);
  assert.throws(()=>checkSounds(fx));
  assert.throws(()=>checkSounds(paris,"temple"));
});

test("every short mono cue occupies its own range in the bank", () => {
  const bank = JSON.parse(readFileSync("audio/sfx/manifest.json"));
  const [first, second] = bank.mono.clips;
  second.offset--;
  assert.throws(() => checkSounds(bank), /overlap/);
  second.offset++;
  second.name = first.name;
  assert.throws(() => checkSounds(bank));
});

test("Tokyo keeps the pitch-wheel handoff and a four-beat pulse within the shared bars",()=>{
  const score=JSON.parse(readFileSync("audio/score/tokyo.json"));
  pair(source(),score,"tokyo");
  for(const take of score.tiers) {
    const song=readFileSync("audio/score/"+take.midi);
    checkRain(song,score);
    const mute=Buffer.from(song);
    mute.write("Missing",mute.indexOf("Machine"));
    assert.throws(()=>checkRain(mute,score),/missing Machine/);
    assert.throws(()=>checkRain(song.subarray(0,song.length-1),score));
  }
});

test("Electric Rain ships the two shoe banks and distinct passing, dive and wake sources",()=>{
  const {stereo,mono}=JSON.parse(readFileSync("audio/sfx/tokyo.json"));
  const guide=source();
  const loop=guide.tiers.find(t=>t.id===guide.take).loopLength;
  assert.equal(stereo.frames,6*loop);
  const names=mono.clips.map(c=>c.name);
  for(const name of ["rainstart","arcade0","arcade1","tins","flap","vending","umbrella",
                   "express","cars","herald","barbel","glide","wake","runnel","links"])
    assert(names.includes(name),"Missing "+name);
  for(const shoe of ["drip","splash"]) {
    const count=JSON.parse(readFileSync("audio/sfx/manifest.json")).mono.clips
      .filter(c=>c.name.startsWith("heel")).length;
    const expected=Array.from({length:count},(_,i)=>shoe+i);
    assert.deepEqual(names.filter(n=>n.startsWith(shoe)),expected);
  }
});

test("Riptide Radio keeps the brass response and twenty-three clave strokes in each tempo",()=>{
  const score=JSON.parse(readFileSync("audio/score/miami.json"));
  pair(source(),score,"miami");
  for(const take of score.tiers) {
    const song=readFileSync("audio/score/"+take.midi);
    checkCoast(song,score);
    const mute=Buffer.from(song);
    mute.write("Muted",mute.indexOf("Clave"));
    assert.throws(()=>checkCoast(mute,score),/missing Clave/);
    assert.throws(()=>checkCoast(song.subarray(0,song.length-1),score));
  }
});

test("both launches have their own engines and breakers, with dry steps for both runners",()=>{
  const {stereo,mono}=JSON.parse(readFileSync("audio/sfx/miami.json"));
  const report=checkSounds({stereo,mono},"miami");
  assert.equal(stereo.frames,8*source().tiers.find(t=>t.id===source().take).loopLength);
  const count=JSON.parse(readFileSync("audio/sfx/manifest.json")).mono.clips
    .filter(c=>c.name.startsWith("heel")).length;
  const names=["seaair","shade","timber","banner","icebox","outboard","turbine",
    "surf","breaker","sweep","landfall",
    ...["coral","shell"].flatMap(shoe=>Array.from({length:count},(_,i)=>shoe+i))];
  assert.equal(report.clips,names.length);
  assert.deepEqual(mono.clips.map(c=>c.name),names);
});

test("Tin Sky keeps the gate rhythm and pitched slide through three tempos",()=>{
  const score=JSON.parse(readFileSync("audio/score/australia.json"));
  pair(source(),score,"australia");
  for(const take of score.tiers) {
    const song=readFileSync("audio/score/"+take.midi);
    checkCreek(song,score);
    const mute=Buffer.from(song);
    mute.write("Mute",mute.indexOf("Tank"));
    assert.throws(()=>checkCreek(mute,score),/missing Tank/);
    assert.throws(()=>checkCreek(song.subarray(0,song.length-1),score));
  }
});

test("Tin Sky separates both sides of the fire and the two runners on gravel",()=>{
  const bank=JSON.parse(readFileSync("audio/sfx/australia.json"));
  const {hop}=JSON.parse(readFileSync("data/australia.json"));
  const shoes=JSON.parse(readFileSync("audio/sfx/manifest.json")).mono.clips
    .filter(c=>c.name.startsWith("heel")).length;
  const series=(id,n)=>Array.from({length:n},(_,i)=>id+i);
  const names=["wirewind","pump","ironstone","fallen","leaves","blaze","cinders","scuff","ridge",
    ...series("bound",hop.coats.length),...series("clay",shoes),...series("grit",shoes)];
  assert.deepEqual(bank.mono.clips.map(c=>c.name),names);
  assert.equal(checkSounds(bank,"australia").clips,names.length);
});

test("The Second Splash alternates two and three on the same bar clock",()=>{
  const score=JSON.parse(readFileSync("audio/score/neva.json"));
  pair(source(),score,"neva");
  for(const take of score.tiers) {
    const song=readFileSync("audio/score/"+take.midi);
    checkNeva(song,score);
    const mute=Buffer.from(song);
    mute.write("Muted",mute.lastIndexOf("Hinge"));
    assert.throws(()=>checkNeva(mute,score),/missing Hinge/);
    assert.throws(()=>checkNeva(song.subarray(0,song.length-1),score));
  }
});

test("the copper skip, splash, streak, impact, crest and hinge can each be spotted separately",()=>{
  const bank=JSON.parse(readFileSync("audio/sfx/neva.json"));
  const shoes=["slab","sole","jetty","deck"].flatMap(id=>Array.from({length:6},(_,i)=>id+i));
  const props=["riverside","lens0","lens1","caster","silk","paw","bronze","plop","cleat","tent",
    "line","buoy","streak","asteroid","whitewater","hinge","cadence"];
  assert.deepEqual(bank.mono.clips.map(c=>c.name),[...props,...shoes]);
  assert.equal(checkSounds(bank,"neva").clips,props.length+shoes.length);
});

test("the glass pickup and reversing pressure rhythm stay on the shared loop",()=>{
  const score=JSON.parse(readFileSync("audio/score/polar.json"));
  pair(source(),score,"polar");
  for(const take of score.tiers) {
    const song=readFileSync("audio/score/"+take.midi);
    checkPolar(song,score);
    const mute=Buffer.from(song);
    mute.write("Off",mute.lastIndexOf("Rim"));
    assert.throws(()=>checkPolar(mute,score),/missing Rim/);
    assert.throws(()=>checkPolar(song.subarray(0,song.length-1),score));
  }
});

test("the two birds, both avalanches and three stages of calving are separate sources",()=>{
  const bank=JSON.parse(readFileSync("audio/sfx/polar.json"));
  const shoes=["firn","snow","mirror","steel"].flatMap(id=>Array.from({length:6},(_,i)=>id+i));
  const props=["glacier","gentoo0","gentoo1","melt","spine","vault","slide",
    "powder0","powder1","cleave","plunge","runup","summit"];
  assert.deepEqual(bank.mono.clips.map(c=>c.name),[...props,...shoes]);
  assert.equal(checkSounds(bank,"polar").clips,props.length+shoes.length);
});
