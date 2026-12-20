import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const read = path => JSON.parse(readFileSync(path, "utf8"));
export function audioSettings(write, target) {
  const score = read("audio/score/manifest.json");
  const { stereo, mono } = read("audio/sfx/manifest.json");
  const { rate, editBits } = read("data/audio.json");
  const { level, steps, spot, clock, cuffs, room } = read("data/mix.json");
  const names = mono.clips.map(c => c.name);
  assert(names.every(n => /^[a-z]+[0-9]*$/.test(n)));
  assert.equal(new Set(names).size, names.length);
  const files = [mono.file, stereo.file, ...score.tiers.flatMap(t => t.stems.map(s => s.file))];
  assert(files.every(f => /^[a-z-]+\.wav$/.test(f)));
  const buses = ["effects","voice"];
  assert(mono.clips.every(c => buses.includes(c.bus)));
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
    "#pragma once", "#include <array>", "namespace hmh::audio {",
    "inline constexpr unsigned editBits=" + editBits + ";",
    "inline constexpr const char* cueNames[]{" + names.map(quotes).join(",") + "};",
    "enum class Sound { " + names.join(",") + " };",
    "enum class Bus { effects, voice, score, street };",
    "struct Clip { const char* name; unsigned offset, frames; Bus bus; };",
    "inline constexpr Clip clips[]{",
    ...mono.clips.map(c => "{" + quotes(c.name) + "," + array([c.offset,c.frames],"unsigned") +
      ",Bus::" + c.bus + "},"),
    "};", "struct Tier { unsigned bar; std::array<const char*,3> files; };",
    "inline constexpr Tier tiers[]{",
    ...score.tiers.map(t => "{" + t.bar + ",{" + t.stems.map(s => quotes(s.file)).join(",") + "}},"),
    "};", "inline constexpr unsigned takeTier=" + active + ", bars=" + score.bars + ", rate=" + rate + ";",
    "inline constexpr auto bedFile=" + quotes(stereo.file) + ", bankFile=" + quotes(mono.file) + ";",
    "inline constexpr unsigned bedLength=" + stereo.frames + ";",
    ...settings("level",level),
    ...settings("steps",steps,["offsetHer","offsetHim","advance"]),
    ...settings("spot",spot,["intake","alarm","laugh","exhale","skid"]),
    ...settings("cuffs",cuffs,["strong","peaks"]),
    ...settings("room",room), ...settings("timing",clock),"}"
  ];
  write(target + "/audio-plan.hpp",header.join("\n") + "\n");
  const web = { rate, score, active, stereo, mono, clock, room };
  write(target + "/arrangement.mjs","export const arrangement = " + quotes(web) + ";\n");
}
