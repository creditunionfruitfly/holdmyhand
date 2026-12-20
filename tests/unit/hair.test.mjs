import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { inspectGroom, checkGroom } from "../../tools/hair/check.mjs";

test("every strand binds to the scalp and the fitted guide library", () => {
  assert(checkGroom().rootError >= 0);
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
