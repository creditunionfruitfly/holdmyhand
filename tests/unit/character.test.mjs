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

test("the rolled cuff and its sleeve stay sewn across the draw boundary", () => {
  const bytes = readFileSync("assets/character/runner.rig");
  inspect("runner", bytes, ({ geometry, draws, surfaces, elements }) => {
    const vertices = name => {
      const d = draws.find(x => surfaces[x.material].name === "Runner • " + name);
      return Array.from({ length: d.size }, (_, j) =>
        geometry + 64 * bytes.readUInt32LE(elements + 4 * (d.first + j)));
    };
    const xyz = i => bytes.toString("hex", i, i + 12);
    const sleeve = new Set(vertices("indigo").map(xyz));
    const hem = vertices("chambray").find(i => sleeve.has(xyz(i)));
    assert(hem);
    bytes[hem + 12] ^= 1;
    assert.throws(() => inspect("runner", bytes), /split cuff seam/);
    bytes[hem] ^= 1;
    assert.throws(() => inspect("runner", bytes), /missing cuff vertices/);
  });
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
