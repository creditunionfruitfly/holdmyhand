import assert from "node:assert/strict";
import test from "node:test";
import { readFileSync } from "node:fs";
import { checkSources, faceNames, skeleton } from "../../tools/character/check.mjs";
import { shapes } from "../../tools/character/names.mjs";

test("the fitted rigs and channels match the character specification", checkSources);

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
