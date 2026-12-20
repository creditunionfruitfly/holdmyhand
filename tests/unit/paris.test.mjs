import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { inspect } from "../../tools/stages/library.mjs";

const read = file => JSON.parse(readFileSync("data/" + file + ".json"));
const { set, landmark, materials } = read("paris");
test("the tower, promenade and river fit in the open view", () => {
  const { tower, blockout } = read("stages");
  assert(set.bank - set.frontage >= blockout.trackWidth && set.bank > blockout.trackWidth / 2);
  assert(set.bargeBeam < set.riverWidth && set.water < 0);
  const half = tower.widthFt * landmark.metresPerFoot / 2;
  const extent = Math.hypot(landmark.towerX + half, landmark.towerDistance + half,
    tower.heightFt * landmark.metresPerFoot);
  assert(extent < landmark.skyRadius && landmark.skyRadius < landmark.far);
});

test("every material and sky input has a digest and credit", async () => {
  const ids = await inspect();
  assert.equal(ids.size, materials.length);
  const credits = readFileSync("CREDITS.md", "utf8");
  for (const { id, authors } of materials) {
    assert(credits.includes("https://polyhaven.com/a/" + id));
    for (const author of authors) assert(credits.includes(author));
  }
});
