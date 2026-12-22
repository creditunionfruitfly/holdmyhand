import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { checkFolder } from "../provenance/check.mjs";
import { checkGroom } from "../hair/check.mjs";
import { shapes, expressions, visemes } from "./names.mjs";
import { checkRigs } from "./rig.mjs";
import { graspData } from "./grasp.mjs";
import { checkHands } from "./hands.mjs";

const read = file => JSON.parse(readFileSync(file, "utf8"));
const length = (a, b) => Math.hypot(...a.map((v, i) => b[i] - v));

export function skeleton(model, actor) {
  assert.equal(model.units, "m", "rig must be in metres");
  assert.equal(model.up, "+Y");
  assert.equal(model.forward, "+Z");
  assert.equal(model.rest, "A-pose");
  assert.deepEqual(model.layout, ["name", "parent", "start", "end"]);
  const bones = new Map();
  for (const [name, parent, a, b] of model[actor]) {
    assert(typeof name === "string" && name && !bones.has(name), `duplicate or invalid bone ${name}`);
    assert(name === "Root" ? parent === null : bones.has(parent), `invalid parent for ${name}`);
    for (const p of [a, b]) {
      assert(Array.isArray(p) && p.length === 3 && p.every(Number.isFinite), `invalid joint at ${name}`);
    }
    assert(length(a, b) > 0, `zero length bone ${name}`);
    bones.set(name, { parent, a, b });
  }
  function chain(first, ...names) {
    assert(bones.has(first), `missing ${first}`);
    for (const name of names) {
      assert.equal(bones.get(name)?.parent, first, `broken chain at ${name}`);
      first = name;
    }
  }
  chain("Root", "pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "head", "jaw");
  for (const side of ["l", "r"]) {
    chain("head", "eye_" + side.toUpperCase());
    chain("pelvis", "thigh_" + side, "calf_" + side, "foot_" + side, "ball_" + side);
    chain("spine_03", "clavicle_" + side, "upperarm_" + side, "lowerarm_" + side, "hand_" + side);
    for (const digit of ["thumb", "index", "middle", "ring", "pinky"]) {
      chain("hand_" + side, ...["01", "02", "03"].map(n => [digit, n, side].join("_")));
    }
    for (const a of ["upperarm_", "lowerarm_"]) {
      const child = (a === "upperarm_" ? "lowerarm_" : "hand_") + side;
      assert.deepEqual(bones.get(a + side).b, bones.get(child).a, `disconnected ${child}`);
    }
  }
  return bones;
}

export function faceNames(names) {
  assert.equal(expressions.length, 52);
  assert.equal(visemes.length, 15);
  assert.equal(names.length, shapes.length, "expected exactly 67 face channels");
  assert.equal(new Set(names).size, shapes.length, "expected 67 unique face channels");
  for (const name of names) assert(shapes.includes(name), `unexpected face channel ${name}`);
}

export function checkSources() {
  checkFolder("art/character");
  checkFolder("assets/character");
  const model = read("art/character/rig/skeleton.json");
  const spec = readFileSync("README.md", "utf8").split("**Face rig: 67 morph targets.**")[1];
  const block = spec.match(/```text([\s\S]*?)```/)[1];
  const channels = block.replace(/^[^:\n]*:/gm, "").trim().split(/\s+/);
  faceNames(channels);
  assert.deepEqual(shapes, channels);
  const grip = read("data/grip.json");
  graspData(model, grip, read("data/handhold.json"));
  assert.deepEqual(grip.rig_order, ["her", "runner"]);
  assert.equal(grip.wrists_m.length, grip.stations);
  let previous = 0;
  for (const gap of grip.wrists_m) {
    assert(Number.isFinite(gap) && gap > previous, "invalid wrist spacing");
    previous = gap;
  }
  for (const [i, actor] of grip.rig_order.entries()) {
    const bones = skeleton(model, actor);
    const arm = ["upperarm_l", "lowerarm_l"].map(n => {
      const { a, b } = bones.get(n);
      return length(a, b);
    });
    // Joint coordinates and measured lengths are rounded independently to nine decimal places.
    for (const j of [0, 1]) assert(Math.abs(arm[j] - grip.reach_m[actor][j]) < grip.rounding_m, "changed reach");
    assert.equal(bones.get("eye_L").a[1], grip.eyes_m[i], "changed rest eye height");
  }
}

if (import.meta.main) {
  checkSources();
  checkGroom();
  console.table(checkRigs());
  checkHands();
  console.log("Skeletons, incisal steps, grip, hand masks, groom, cuff stitching, sleeve and neck seams, expressions, clip timing, BC7 maps and provenance verified.");
}
