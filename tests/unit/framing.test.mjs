import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { project } from "../../docs/reference/framing.mjs";

test("photo landmarks preserve height and mirror around the centre", () => {
  const { framing } = JSON.parse(readFileSync("data/character.json", "utf8"));
  const { width, height } = JSON.parse(readFileSync("data/stages.json", "utf8")).view;
  for (const { size_px: size, grip_px, crown_px } of framing) {
    const [w, h] = size;
    for (const p of [grip_px, crown_px]) {
      const [x, y] = project(p, size, width / height);
      const [mx, my] = project(p, size, width / height, true);
      assert.equal(y, p[1] / h);
      assert.equal(y, my);
      assert.equal(x + mx, 1);
      assert.equal(Math.round(project(p, size, w / h)[0] * w), p[0]);
      assert.equal(Math.round((x - 0.5) * width * h / height + w / 2), p[0]);
    }
  }
});
