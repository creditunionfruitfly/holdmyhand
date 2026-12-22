import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const read = path => JSON.parse(readFileSync(path, "utf8"));
export function audioSettings(write, target) {
  const score = read("audio/score/manifest.json");
  const { stereo, mono } = read("audio/sfx/manifest.json");
  const temple = read("audio/score/temple.json");
  const water = read("audio/sfx/temple.json");
  const road = read("audio/score/sahara.json");
  const wind = read("audio/sfx/sahara.json");
  const city = read("audio/score/tokyo.json");
  const rain = read("audio/sfx/tokyo.json");
  const coast = read("audio/score/miami.json");
  const beach = read("audio/sfx/miami.json");
  const inland = read("audio/score/australia.json");
  const bush = read("audio/sfx/australia.json");
  const river = read("audio/score/neva.json");
  const night = read("audio/sfx/neva.json");
  const shelf = read("audio/score/polar.json");
  const floes = read("audio/sfx/polar.json");
  const sky = read("audio/score/sky.json");
  const station = read("audio/score/station.json");
  const home = read("audio/score/return.json");
  const chute = read("audio/sfx/flight.json");
  const timing=s=>s.tiers.map(t=>[t.id,t.bar,t.loopLength]);
  const scores=[score,temple,road,city,coast,inland,river,shelf,sky,station,home];
  const sounds=[{stereo,mono},water,wind,rain,beach,bush,night,floes,chute];
  for(const s of scores) assert.deepEqual(timing(s),timing(score));
  const frames=b=>b.clips.at(-1).offset+b.clips.at(-1).frames;
  const shared=frames(mono), lock=frames(water.mono), sand=frames(wind.mono);
  let offset=0;
  const clips=sounds.flatMap(({mono:bank})=>{
    const group=bank.clips.map(s=>({...s,offset:s.offset+offset}));
    offset+=frames(bank);
    return group;
  });
  const { rate, editBits } = read("data/audio.json");
  const { level, steps, spot, clock, cuffs, room } = read("data/mix.json");
  const names = clips.map(c => c.name);
  assert(names.every(n => /^[a-z]+[0-9]*$/.test(n)));
  assert.equal(new Set(names).size, names.length);
  const files=[...sounds.flatMap(s=>[s.mono.file,s.stereo.file]),
    ...scores.flatMap(s=>s.tiers.flatMap(t=>t.stems.map(part=>part.file)))];
  assert(files.every(f => /^[a-z-]+\.wav$/.test(f)));
  const buses = ["effects","voice"];
  assert(clips.every(c => buses.includes(c.bus)));
  const quotes = s => JSON.stringify(s);
  const active = score.tiers.findIndex(t => t.id === score.take);
  assert(active >= 0);
  const array = (values, type) => values.map(v => {
    assert(Number.isFinite(v) && (type === "double" || Number.isSafeInteger(v) && v >= 0));
    return v;
  }).join(",");
  function settings(name, object, integer = []) {
    return ["namespace " + name + " {", ...Object.entries(object).filter(([k]) => k !== "_source")
      .map(([k,v]) => {
        assert(/^[a-zA-Z]\w*$/.test(k));
        const type = integer.includes(k) ? "unsigned" : "double";
        const id = type + " " + k + (Array.isArray(v) ? "[]" : "");
        return "inline constexpr " + id + "{" + array([v].flat(),type) + "};";
      }), "}"];
  }
  const header = [
    "#pragma once", "#include <array>", "#include <iterator>", "namespace hmh::audio {",
    "inline constexpr unsigned editBits=" + editBits + ";",
    "inline constexpr const char* cueNames[]{" + names.map(quotes).join(",") + "};",
    "enum class Sound { " + names.join(",") + " };",
    "enum class Bus { effects, voice, score, street };",
    "struct Clip { const char* name; unsigned offset, frames; Bus bus; };",
    "inline constexpr Clip clips[]{",
    ...clips.map(c => "{" + quotes(c.name) + "," + array([c.offset,c.frames],"unsigned") +
      ",Bus::" + c.bus + "},"),
    "};", "inline constexpr unsigned sharedClips="+mono.clips.length+", sharedFrames="+shared+";",
    "struct Tier { unsigned bar; std::array<const char*,3> files; };",
    ...[["tiers",score],["templeTiers",temple],["roadTiers",road],["cityTiers",city],["coastTiers",coast],["creekTiers",inland],["pierTiers",river],["shelfTiers",shelf],
        ["skyTiers",sky],["stationTiers",station],["homeTiers",home]].flatMap(([name,music])=>[
      "inline constexpr Tier "+name+"[]{",
      ...music.tiers.map(t=>"{"+t.bar+",{"+t.stems.map(s=>quotes(s.file)).join(",")+"}},"),
      "};"
    ]),
    "inline constexpr unsigned paceCount=std::size(tiers);",
    "inline constexpr auto waterFile="+quotes(water.stereo.file)+", lockFile="+quotes(water.mono.file)+";",
    "inline constexpr unsigned journeyLength="+water.stereo.frames+";",
    "inline constexpr auto windFile="+quotes(wind.stereo.file)+", sandFile="+quotes(wind.mono.file)+";",
    "inline constexpr unsigned roadLength="+wind.stereo.frames+", lockFrames="+lock+", sandFrames="+sand+";",
    "inline constexpr auto rainFile="+quotes(rain.stereo.file)+", streetFile="+quotes(rain.mono.file)+";",
    "inline constexpr unsigned cityLength="+rain.stereo.frames+", streetFrames="+frames(rain.mono)+";",
    "inline constexpr auto coastFile="+quotes(beach.stereo.file)+", motionFile="+quotes(beach.mono.file)+";",
    "inline constexpr unsigned coastLength="+beach.stereo.frames+", motionFrames="+frames(beach.mono)+";",
    "inline constexpr auto bushFile="+quotes(bush.stereo.file)+", crossingFile="+quotes(bush.mono.file)+";",
    "inline constexpr unsigned creekLength="+bush.stereo.frames+", crossingFrames="+frames(bush.mono)+";",
    "inline constexpr auto nightFile="+quotes(night.stereo.file)+", riverFile="+quotes(night.mono.file)+";",
    "inline constexpr unsigned pierLength="+night.stereo.frames+", riverFrames="+frames(night.mono)+";",
    "inline constexpr auto shelfFile="+quotes(floes.stereo.file)+", floeFile="+quotes(floes.mono.file)+";",
    "inline constexpr unsigned shelfLength="+floes.stereo.frames+", floeFrames="+frames(floes.mono)+";",
    "inline constexpr auto breezeFile="+quotes(chute.stereo.file)+", chuteFile="+quotes(chute.mono.file)+";",
    "inline constexpr unsigned flightLength="+chute.stereo.frames+", chuteFrames="+frames(chute.mono)+";",
    "inline constexpr unsigned arrangements="+scores.length+";",
    "inline constexpr unsigned takeTier=" + active + ", bars=" + score.bars + ", rate=" + rate + ";",
    "inline constexpr auto bedFile=" + quotes(stereo.file) + ", bankFile=" + quotes(mono.file) + ";",
    "inline constexpr unsigned bedLength=" + stereo.frames + ";",
    ...settings("level",level),
    ...settings("steps",steps,["offsetHer","offsetHim","advance"]),
    ...settings("spot",spot,["intake","alarm","laugh","exhale","skid"]),
    ...settings("cuffs",cuffs,["strong","peaks"]),
    ...settings("room",room), ...settings("timing",clock),"}"
  ];
  write(target + "/audio-plan.hpp",header.join("\n") + "\n");
  const web = { rate, score, active, stereo, mono, clock, room, temple, water, road, wind, city, rain, coast, beach, inland, bush, river, night, shelf, floes, sky, station, home, chute };
  write(target + "/arrangement.mjs","export const arrangement = " + quotes(web) + ";\n");
}
