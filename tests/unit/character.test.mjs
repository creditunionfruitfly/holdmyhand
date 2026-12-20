import assert from "node:assert/strict";
import test from "node:test";
import { graspData } from "../../tools/character/grasp.mjs";
import { readFileSync } from "node:fs";
import { checkSources, faceNames, skeleton } from "../../tools/character/check.mjs";
import { pigment, variation, strands } from "../../tools/character/dermis.mjs";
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

test("exclude skin covered by the rolled sleeve", () => {
  const bytes = readFileSync("assets/character/runner.rig");
  inspect("runner", bytes, ({ geometry, draws, surfaces, elements }) => {
    const d = draws.find(x => surfaces[x.material].name === "forearm-r");
    const p = geometry + 64 * bytes.readUInt32LE(elements + 4*d.first);
    const { runner } = JSON.parse(readFileSync("art/character/rig/skeleton.json"));
    const [, , elbow] = runner.find(([name]) => name === "lowerarm_r");
    elbow.forEach((x,k) => bytes.writeFloatLE(x, p+4*k));
    assert.throws(() => inspect("runner", bytes), /unmasked upper arm/);
  });
});

test("catch an unpicked cuff stitch on either arm", () => {
  for (const suffix of ["", ".001"]) {
    const bytes = readFileSync("assets/character/runner.rig");
    inspect("runner", bytes, ({ geometry, draws, surfaces, elements }) => {
      const d = draws.find(x => surfaces[x.material].name === "Runner • twill" + suffix);
      const seen = new Map();
      for (let j = d.first; j < d.first + d.size; ++j) {
        const p = geometry + 64 * bytes.readUInt32LE(elements + 4*j);
        const key = bytes.toString("hex", p, p+12);
        if (seen.has(key) && p !== seen.get(key)) {
          bytes[p] ^= 1;
          assert.throws(() => inspect("runner", bytes), /split cuff stitch/);
          return;
        }
        seen.set(key, p);
      }
      assert.fail("no needle entry on " + suffix);
    });
  }
});

test("reject a slipped Twill seam after fitting the costume", () => {
  const bytes = readFileSync("assets/character/her.rig");
  inspect("her", bytes, ({ draws, surfaces, geometry, elements }) => {
    const draw = draws.find(d => surfaces[d.material].name === "Twill");
    const i = bytes.readUInt32LE(elements + 4 * draw.first);
    bytes.writeFloatLE(-1, geometry + 64 * i + 24);
    assert.throws(() => inspect("her", bytes), /Twill fold grid/);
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


test("skin detail has zero mean at each scale and stays in bind space", () => {
  const { swatch, cheek } = JSON.parse(readFileSync("data/dermis.json"));
  const image = { width: swatch, height: swatch, data: Buffer.alloc(swatch * swatch * 4, 128) };
  const patch = [swatch / 2, swatch / 2, cheek[2]];
  const flat = pigment(image, patch);
  assert.deepEqual(flat.mean, [128, 128, 128]);
  assert.deepEqual(variation(flat, [0, 0, 0]), [0, 0, 0]);
  assert.throws(() => pigment(image, [0, 0, cheek[2]]), /swatch/);
  for (let i=0; i<image.data.length; i++) image.data[i] = i%255;
  const field = pigment(image, patch);
  for (const { table } of field.bands) {
    const sum = [0, 0, 0];
    table.forEach((x, i) => sum[i%3] += x);
    assert.deepEqual(sum, [0, 0, 0]);
  }
  const point = [cheek[2], 0, -cheek[2]];
  const v = variation(field, point);
  assert(v.every(Number.isFinite));
  assert(v.some(x => x !== 0));
  assert.deepEqual(v, variation(pigment(image, patch), point));
  // Same limit on both sides of a lattice boundary.
  assert.deepEqual(v, variation(field, [cheek[2], -(Number.EPSILON ** 2), -cheek[2]]));
});

test("projected forearm coverage is repeatable and wraps the cylinder", () => {
  const { shaft: { radius, length } } = JSON.parse(readFileSync("data/dermis.json"));
  const axis = [1, 0, 0];
  const project = side => strands([0,0,0], axis, axis, side);
  const a=project("l"), b=project("l"), c=project("r");
  const p=[length,0,-radius];
  const value=a(p);
  assert(value>0 && Number.isFinite(value));
  assert.equal(a([length,-0,-radius]),value);
  assert.equal(b(p),value);
  assert.notEqual(c(p),value);
  assert.equal(a([-length,0,radius]),1);
});

test("reject a changed opposing wrist or an incomplete finger fit", () => {
  const read = path => JSON.parse(readFileSync(path));
  const model = read("art/character/rig/skeleton.json");
  const grip = read("data/grip.json");
  const sample = read("data/handhold.json");
  const altered = structuredClone(sample);
  altered.samples[0][1][0] += 1;
  assert.throws(() => graspData(model,grip,altered),/unfitted wrists/);
  sample.samples.at(-1)[0].pop();
  assert.throws(() => graspData(model,grip,sample),/incomplete grip/);
});
