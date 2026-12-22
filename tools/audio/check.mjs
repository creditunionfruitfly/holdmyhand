import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { checkFolder } from "../provenance/check.mjs";
import { checkTake, checkRain, checkCoast, checkCreek, checkNeva, checkPolar, checkDescent } from "./bends.mjs";
import { pcm, measure, audio } from "./meter.mjs";

const notes = "audio/score/";
const asset = "assets/audio/";
const manifest = JSON.parse(readFileSync(notes + "manifest.json"));
export function inspectStem(record, bytes, length) {
  const report = measure(pcm(bytes));
  assert.equal(report.frames, length, "loop must end on the last stereo frame");
  assert(report.peak <= -audio.headroom, "insufficient stem headroom");
  assert(report.seam <= audio.seam, "loop seam");
  assert(Math.abs(report.lufs - record.lufs) <= audio.meter.tolerance, "integrated loudness");
  assert.equal(createHash("sha256").update(bytes).digest("hex"), record.sha256, "unreviewed PCM");
  return report;
}

export function pair(first,second,stage="temple") {
  assert.equal(first.stage,"paris");
  assert.equal(second.stage,stage);
  const clock = s=>[s.bars,s.beatsPerBar,s.take,s.tiers.map(({id,bpm,bar,loopBegin,loopLength}) =>
    [id,bpm,bar,loopBegin,loopLength])];
  assert.deepEqual(clock(second),clock(first),"the two arrangements must share a clock");
}

export function checkScore(score = manifest) {
  const { bars, beatsPerBar, tiers } = score;
  assert(Number.isInteger(bars) && bars > 0 && Number.isInteger(beatsPerBar) && beatsPerBar > 0);
  assert(tiers.some(tier => tier.id === score.take));
  const names = new Set(), paths = new Set(), rows = [];
  let tempo = 0;
  for (const { id, midi, bpm, bar, loopBegin, loopLength, stems } of tiers) {
    assert(/^[a-z]+$/.test(id) && !names.has(id) && bpm > tempo);
    names.add(id);
    tempo = bpm;
    assert.equal(midi, score.stage + "-" + id + ".mid");
    const song = readFileSync(notes + midi);
    assert.equal(song.toString("ascii",0,4), "MThd");
    assert.equal(song.readUInt16BE(8), 1, "provide the separate instrument tracks");
    assert(song.readUInt16BE(10) > stems.length);
    assert(Number.isInteger(bar) && bar * bpm === audio.rate * beatsPerBar * 60, "fractional bar");
    assert.equal(loopBegin, 0, "only unpadded PCM is shipped");
    assert.equal(loopLength,bars * bar);
    if(score.stage==="sahara") checkTake(song,score);
    if(score.stage==="tokyo") checkRain(song,score);
    if(score.stage==="miami") checkCoast(song,score);
    if(score.stage==="australia") checkCreek(song,score);
    if(score.stage==="neva") checkNeva(song,score);
    if(score.stage==="polar") checkPolar(song,score);
    if(["sky","station","return"].includes(score.stage))
      checkDescent(song,score,readFileSync(notes+"paris-"+id+".mid"));
    const parts={sky:["wings","lines","leap"],station:["halo","earth","signal"],return:["river","choir","fire"],
      polar:["glints","current","pressure"],neva:["balcony","bows","lift"],australia:["steel","stringband","wheels"],miami:["coral","tumbao","clave"],tokyo:["prism","current","machine"],paris:["reeds","strings","pulse"],temple:["hide","brass","copper"],sahara:["steel","ground","hands"]};
    assert.deepEqual(stems.map(x => x.part),parts[score.stage]);
    for (const stem of stems) {
      assert.equal(stem.file, [score.stage,id,stem.part].join("-") + ".wav");
      assert(!paths.has(stem.file));
      paths.add(stem.file);
      const { frames, peak, seam, lufs } = inspectStem(stem, readFileSync(asset + stem.file),loopLength);
      rows.push({ stage:score.stage, tier:id, part:stem.part, frames, LUFS:lufs.toFixed(2),
        dBFS:peak.toFixed(1), join:seam.toFixed(1) });
    }
  }
  return rows;
}

export function checkSounds({ mono, stereo } = JSON.parse(readFileSync("audio/sfx/manifest.json")), stage="paris") {
  assert(["paris","temple","sahara","tokyo","miami","australia","neva","polar","flight"].includes(stage));
  const load = (record, channels) => {
    assert(record.file.startsWith(stage+"-") && /^[a-z]+-[a-z]+\.wav$/.test(record.file));
    const bytes = readFileSync(asset + record.file);
    assert.equal(createHash("sha256").update(bytes).digest("hex"),record.sha256,record.file);
    return pcm(bytes, channels);
  };
  function level(record, samples) {
    const report = measure(samples);
    assert.equal(report.frames, record.frames);
    assert(report.peak < 0 && Number.isFinite(report.lufs), "silent or clipped cue");
    assert(Math.abs(report.lufs - record.lufs) <= audio.meter.tolerance, record.name ?? record.file);
    return report;
  }
  const air = level(stereo, load(stereo, 2));
  assert(air.seam <= audio.seam && air.peak <= -audio.headroom);
  const [samples] = load(mono, 1);
  const names = new Set();
  let offset = 0;
  for (const cue of mono.clips) {
    assert.equal(cue.offset,offset,"overlap or gap in cue bank");
    assert(/^[a-z]+[0-9]*$/.test(cue.name) && !names.has(cue.name));
    assert(["voice","effects"].includes(cue.bus));
    names.add(cue.name);
    const chunk = samples.subarray(cue.offset, cue.offset + cue.frames);
    assert(chunk[0] === 0 && chunk.at(-1) === 0, "cue endpoints must be silent");
    level(cue, [chunk]);
    offset += cue.frames;
  }
  assert.equal(offset,samples.length);
  return { clips:names.size, monoFrames:offset, ambienceLUFS:air.lufs.toFixed(2) };
}

if (import.meta.main) {
  checkFolder("audio");
  checkFolder("assets/audio");
  const second=JSON.parse(readFileSync(notes+"temple.json"));
  pair(manifest,second);
  const third=JSON.parse(readFileSync(notes+"sahara.json"));
  pair(manifest,third,"sahara");
  const fourth=JSON.parse(readFileSync(notes+"tokyo.json"));
  pair(manifest,fourth,"tokyo");
  const fifth=JSON.parse(readFileSync(notes+"miami.json"));
  pair(manifest,fifth,"miami");
  const sixth=JSON.parse(readFileSync(notes+"australia.json"));
  pair(manifest,sixth,"australia");
  const seventh=JSON.parse(readFileSync(notes+"neva.json"));
  pair(manifest,seventh,"neva");
  const eighth=JSON.parse(readFileSync(notes+"polar.json"));
  pair(manifest,eighth,"polar");
  const descent = ["sky","station","return"].map(stage=>{
    const score=JSON.parse(readFileSync(notes+stage+".json"));
    pair(manifest,score,stage);
    return score;
  });
  console.table([manifest,second,third,fourth,fifth,sixth,seventh,eighth,...descent].flatMap(s=>checkScore(s)));
  console.log(checkSounds());
  const water=JSON.parse(readFileSync("audio/sfx/temple.json"));
  const wind=JSON.parse(readFileSync("audio/sfx/sahara.json"));
  console.log(checkSounds(water,"temple"));
  console.log(checkSounds(wind,"sahara"));
  const rain=JSON.parse(readFileSync("audio/sfx/tokyo.json"));
  console.log(checkSounds(rain,"tokyo"));
  const coast=JSON.parse(readFileSync("audio/sfx/miami.json"));
  console.log(checkSounds(coast,"miami"));
  const intro=2*manifest.tiers.find(t=>t.id===manifest.take).loopLength;
  assert.equal(wind.stereo.frames,2*intro);
  const prefix=(record,frames=intro)=>readFileSync(asset+record.file).subarray(44,44+frames*2*audio.bits/8);
  assert(prefix(water.stereo).equals(prefix(wind.stereo)),"audible change before the last dial");
  const retained=3*intro/2;
  assert.equal(rain.stereo.frames,2*retained);
  assert(prefix(wind.stereo,retained).equals(prefix(rain.stereo,retained)),
    "audible change before the last canyon");
  assert.equal(coast.stereo.frames,4*intro);
  assert(prefix(rain.stereo,2*intro).equals(prefix(coast.stereo,2*intro)),
    "audible change before the Rain Bell");
  const bush=JSON.parse(readFileSync("audio/sfx/australia.json"));
  console.log(checkSounds(bush,"australia"));
  const {practice}=JSON.parse(readFileSync("data/australia.json"));
  const {hz}=JSON.parse(readFileSync("data/run.json"));
  const before=practice.start*audio.rate/hz;
  assert.equal(bush.stereo.frames,9*intro/2);
  assert(prefix(coast.stereo,before).equals(prefix(bush.stereo,before)),
    "audible change before the final boardwalk approach");
  const river=JSON.parse(readFileSync("audio/sfx/neva.json"));
  console.log(checkSounds(river,"neva"));
  const night=JSON.parse(readFileSync("data/neva.json"));
  const fire=night.practice.start*audio.rate/hz;
  assert.equal(river.stereo.frames,11*intro/2);
  assert(prefix(bush.stereo,fire).equals(prefix(river.stereo,fire)),
    "audible change before the last fire opening");
  const floes=JSON.parse(readFileSync("audio/sfx/polar.json"));
  console.log(checkSounds(floes,"polar"));
  const polar=JSON.parse(readFileSync("data/polar.json"));
  const frozen=polar.practice.start*audio.rate/hz;
  assert.equal(floes.stereo.frames,7*intro);
  assert(prefix(river.stereo,frozen).equals(prefix(floes.stereo,frozen)),
    "audible change before the last Neva wake");
  const air=JSON.parse(readFileSync("audio/sfx/flight.json"));
  console.log(checkSounds(air,"flight"));
  assert.equal(air.stereo.frames,21*intro/2);
  const lastStep=(polar.practice.start+polar.practice.ticks)*audio.rate/hz;
  assert(prefix(floes.stereo,lastStep).equals(prefix(air.stereo,lastStep)),
    "audible change before the edge of the shelf");
}
