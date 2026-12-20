import assert from "node:assert/strict";
import test from "node:test";
import { readFileSync } from "node:fs";
import { checkSources, faceNames, skeleton } from "../../tools/character/check.mjs";
import { shapes } from "../../tools/character/names.mjs";
import { checkHands } from "../../tools/character/hands.mjs";
import { inspect, checkRigs } from "../../tools/character/rig.mjs";

test("the fitted rigs and channels match the character specification", checkSources);
test("both compiled performances match the skeleton, face, textures and timeline", () => {
  assert.equal(checkRigs().length, 2);
});

test("hand masks cover both actors and match current scene vertex order", () => {
  const bytes = readFileSync("assets/character/hands.pack");
  checkHands(bytes);
  assert.throws(() => checkHands(bytes.subarray(0, -1)), /stale/);
  bytes[bytes.length-1] ^= 1;
  assert.throws(() => checkHands(bytes), /damaged/);
});

test("reject a missing texture tail and a generated name in a compiled rig", () => {
  const bytes = readFileSync("assets/character/her.rig");
  assert.throws(() => inspect("her", bytes.subarray(0, -1)), /truncated rig/);
  const at = bytes.indexOf("eyeBlinkLeft");
  assert(at >= 0);
  bytes.write("Shape0", at);
  assert.throws(() => inspect("her", bytes), /Shape0/);
});

test("reject a disconnected elbow and a missing fingertip", () => {
  const model = JSON.parse(readFileSync("art/character/rig/skeleton.json", "utf8"));
  model.her.find(([n]) => n === "lowerarm_l")[2][0] += 1;
  assert.throws(() => skeleton(model, "her"), /disconnected lowerarm_l/);
  model.runner = model.runner.filter(([n]) => n !== "ring_03_r");
  assert.throws(() => skeleton(model, "runner"), /ring_03_r/);
});

test("reject generated or duplicated morph labels", () => {
  assert.throws(() => faceNames(shapes.with(0, "Shape0")), /Shape0/);
  assert.throws(() => faceNames(shapes.with(0, shapes[1])), /unique/);
  assert.throws(() => faceNames([...shapes, shapes[0]]), /exactly/);
});
