import { bakeInputs, digest, checkBake, imageHash } from "../../tools/bake/fingerprint.mjs";
import test from "node:test";
import assert from "node:assert/strict";

test("a lighting bake follows its inputs even with an LFS pointer in CI", () => {
  const mask = Buffer.from("opaque leaf");
  const hash = digest(mask);
  const pointer = Buffer.from("version https://git-lfs.github.com/spec/v1\noid sha256:" + hash +
    "\nsize " + mask.length + "\n");
  assert.equal(imageHash(pointer), hash);
  assert.throws(() => imageHash(pointer.subarray(0,60)), /invalid LFS pointer/);
  const scene = Buffer.from("bridge");
  const field = Buffer.from("lighting");
  const input = bakeInputs(scene,mask);
  const stamp = { ...input, field: digest(field) };
  checkBake(stamp,bakeInputs(scene,pointer),field);
  for (const key of Object.keys(stamp))
    assert.throws(() => checkBake({ ...stamp, [key]: null },input,field),new RegExp("stale Paris light " + key));
  assert.throws(() => checkBake(stamp,bakeInputs(Buffer.from("other"),mask),field), /light stage/);
  assert.throws(() => checkBake(stamp,input,Buffer.from("other")), /light field/);
});
