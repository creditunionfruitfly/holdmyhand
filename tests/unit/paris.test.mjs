import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { layout, checkPack, checkParis, checkSpan } from "../../tools/stages/check.mjs";

const read = file => JSON.parse(readFileSync("data/" + file + ".json"));
const { set, landmark } = read("paris");
test("the tower, promenade and river fit in the open view", () => {
  const { tower, blockout } = read("stages");
  assert(set.bank - set.frontage >= blockout.trackWidth && set.bank > blockout.trackWidth / 2);
  assert(set.bargeBeam < set.riverWidth && set.water < 0);
  const half = tower.widthFt * landmark.metresPerFoot / 2;
  const extent = Math.hypot(landmark.towerX + half, landmark.towerDistance + half,
    tower.heightFt * landmark.metresPerFoot);
  assert(extent < landmark.skyRadius && landmark.skyRadius < landmark.far);
});

const { placements } = read("hazards");
test("the stage ships with a complete credited material catalogue and collision cues", async () => {
  const stats = await checkParis();
  assert.equal(stats.crossings, placements.length);
});

test("a bad timing, move, or lane fails before loading geometry", () => {
  const first = placements[0];
  assert.throws(() => layout([first, first]), /crossing/);
  assert.throws(() => layout([["piano", 145, 0, "slide"]]), /incompatible/);
  assert.throws(() => layout([["barrel", 145, 3, "left"]]), /carriageway/);
});

test("a damaged print binding, leaf mask or mip chain fails the stage check", () => {
  const bytes = readFileSync("assets/stages/paris.pack");
  assert.throws(() => checkPack(bytes.subarray(0, -1)), /truncated/);
  const events = structuredClone(placements);
  events[0][1]++;
  assert.throws(() => checkPack(bytes, events), /disagree/);
  const paper = bytes.indexOf("Impressions");
  assert(paper>0);
  const binding = paper + "Impressions".length + 44;
  const index = bytes.readInt32LE(binding);
  bytes.writeInt32LE(-1,binding);
  assert.throws(() => checkPack(bytes), /unbound bookstall/);
  bytes.writeInt32LE((index+1) % bytes.readInt32LE(20),binding);
  assert.throws(() => checkPack(bytes), /wrong bookstall/);
  bytes.writeInt32LE(index,binding);
  const at = bytes.indexOf("Canopy");
  assert(at > 0);
  bytes.writeFloatLE(0, at + "Canopy".length + 40);
  assert.throws(() => checkPack(bytes), /mask/);
});


test("a second face on a bridge stone is detected even across a material seam", () => {
  // Separate vertex records with coincident positions and opposite winding.
  const bytes = Buffer.alloc(6*64 + 6*4);
  [0,1,0,1,0,0].forEach((x,i) => bytes.writeFloatLE(x,i*64));
  [0,0,1,0,0,1].forEach((y,i) => bytes.writeFloatLE(y,i*64+4));
  for (let i=0; i<6; ++i) bytes.writeUInt32LE(i,6*64+4*i);
  const seen = new Set();
  checkSpan(bytes,0,6,0,3,seen);
  assert.throws(() => checkSpan(bytes,0,6,3,3,seen), /duplicate triangle/);
  bytes.writeFloatLE(1,5*64+8);
  checkSpan(bytes,0,6,3,3,seen);
  assert.equal(seen.size,2);
});

test("the native stage keeps every lower level and all playtest geometry", async () => {
  const { fullStage, extension } = await import("../../tools/stages/detail.mjs");
  const playtest = readFileSync("assets/stages/paris.pack");
  const extra = readFileSync(extension);
  const records = (bytes, full) => {
    const levels = [];
    checkPack(bytes, placements, { full, visit: info => levels.push(info) });
    return levels;
  };
  const bytes = fullStage(playtest, extra);
  const base = records(playtest, false), complete = records(bytes, true);
  const start = base[0].header;
  assert(bytes.subarray(0, start).equals(playtest.subarray(0, start)));
  for (const [i, first] of base.entries()) {
    const next = complete[i];
    assert.equal(next.name, first.name);
    const length = first.end - first.header - 16;
    assert(bytes.subarray(next.end - length, next.end).equals(playtest.subarray(first.header+16, first.end)));
    assert.equal(next.levels, first.levels + Number(first.upgrade));
  }
  const upgraded = complete.filter(image => image.upgrade);
  const { materials, textures } = read("paris");
  assert.equal(upgraded.length, 1 + textures.nativeSurfaces.length * 3);
  for (const surface of materials) {
    if (!surface.tile) continue;
    for (const [kind, path] of surface.maps) {
      const nativeWidth = Number(path.match(/^(\d+)k\//)[1]) * textures.kitSide;
      assert.equal(complete.find(image => image.name === surface.id + "-" + kind).w, nativeWidth);
    }
  }
  const parent = base.find(item => item.upgrade);
  playtest[parent.end - 1] ^= 1;
  assert.throws(() => fullStage(playtest, extra), /stale Paris layers/);
  playtest[parent.end - 1] ^= 1;
  extra[extra.length - 1] ^= 1;
  assert.throws(() => fullStage(playtest, extra), /damaged Paris layers/);
  assert.throws(() => fullStage(playtest, extra.subarray(0, -1)), /damaged Paris layers/);
});
