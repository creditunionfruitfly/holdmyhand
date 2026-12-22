import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { inspectGroom, checkGroom } from "../../tools/hair/check.mjs";

test("every strand binds to the scalp and the fitted guide library", () => {
  assert(checkGroom().rootError >= 0);
});

test("reject a root that enters the scalp even when all chord lengths match", () => {
  const bytes = readFileSync("assets/character/her.hair.bin");
  const root = 40 + (bytes.readUInt32LE(12) + bytes.readUInt32LE(16)) * 12;
  // Reflect the guide through its pinned endpoint.
  for (let i = 1; i < bytes.readUInt32LE(24); ++i) {
    for (const axis of [root, root + 4, root + 8]) {
      const at = axis + i * 12;
      bytes.writeFloatLE(2 * bytes.readFloatLE(axis) - bytes.readFloatLE(at), at);
    }
  }
  assert.throws(() => inspectGroom(bytes), /guide 0 points into the scalp/);
});

test("reject a broken segment, missing root, invalid weights and bad guide reference", () => {
  const source = readFileSync("assets/character/her.hair.bin");
  const start = 40 + (source.readUInt32LE(12) + source.readUInt32LE(16)) * 12;
  const root = source.length - 32 * source.readUInt32LE(28);
  function corrupt(offset, error) {
    const bytes = Buffer.from(source);
    bytes.writeUInt32LE(0xffffffff, offset);
    assert.throws(() => inspectGroom(bytes), error);
  }
  corrupt(start + 12, /segment/);
  corrupt(root + 4, /scalp/);
  corrupt(root + 12, /invalid guides/);
  corrupt(root + 24, /weights/);
  assert.throws(() => inspectGroom(source.subarray(0, -1)), /length/);
});
