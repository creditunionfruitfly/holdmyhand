import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const read = file => JSON.parse(readFileSync("data/" + file + ".json"));
const { placements, play } = read("hazards");
const { course, frames, markers } = read("performance");
const { hz, paris } = read("run");
const { standIn } = read("tether");
const chaos = read("chaos");

test("the ten cues fit their crossing, approach, and return to gait", () => {
  assert.equal(placements.length, 10);
  for (const [move, code, prop] of [["jump", "jump", "keg"], ["slide", "slide", "girder"]]) {
    const [first, clear, peak, last, end] = paris[move];
    const [,at] = placements.find(([mesh,,,action]) => mesh === prop && action === code);
    assert.equal(at,peak);
    assert(first + paris.plantFade <= clear && last + paris.plantFade <= end && end < frames);
    const warning = play.warnings[prop === "keg" ? 2 : 3];
    assert(warning * hz / course.cadence > peak-first + play.alignSteps * hz / course.cadence);
  }
  assert.deepEqual(paris.looks.map(x => x[1]),
    [markers.shock,markers.panic,markers.exhilaration,markers.amusement]);
  assert(play.radius > standIn.shoulderWidth / 2 && play.radius < course.dodgeMetres);
  assert(paris.bufferSteps >= play.alignSteps);
});

test("the score has room to grow, with a faster tempo at full chaos", () => {
  const {tiers} = JSON.parse(readFileSync("audio/score/manifest.json"));
  const [from,to] = chaos.tempo.map(id => tiers.find(t => t.id === id).bpm);
  assert(from > 0 && to > from);
  assert(chaos.initial === 0 && chaos.clearPoints > 0 && chaos.nearUnits > 1);
  assert(chaos.chainSteps > 1 && chaos.chainSteps + tiers.length <= placements.length);
});
