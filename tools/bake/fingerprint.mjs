import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";

const data = key => JSON.parse(readFileSync("data/" + key + ".json"));
export const digest = bytes => createHash("sha256").update(bytes).digest("hex");

// CI fetches only assets/**. The canopy object ID in the unsmudged art
// pointer must agree with a full checkout used for the offline bake.
export function imageHash(bytes) {
  const head = bytes.subarray(0, 128).toString("ascii");
  if (!head.startsWith("version https://git-lfs.github.com/spec/v1")) return digest(bytes);
  const pointer = /^version https:\/\/git-lfs.github.com\/spec\/v1\r?\noid sha256:([a-f0-9]{64})\r?\nsize [1-9]\d*\r?\n?$/;
  const id = pointer.exec(bytes.toString("utf8"));
  assert(id, "invalid LFS pointer for the canopy");
  return id[1];
}

export function bakeInputs(stage, canopy) {
  const { seed, sfc32 } = data("run");
  const { mean, sun } = data("daylight");
  const { set, textures: { skyRange } } = data("paris");
  const { chunk_m } = data("stages");
  const inputs = { seed, sfc32, mean, sun, set, skyRange, chunk_m, gi: data("gi") };
  // Keep source annotations, CRLF conversion and whitespace out of the digest.
  const numeric = JSON.stringify(inputs,(key,v) => key === "_source" ? undefined : v);
  return { stage: digest(stage), canopy: imageHash(canopy), settings: digest(numeric) };
}

export function checkBake(stamp, inputs, field) {
  for (const [key, value] of Object.entries({ ...inputs, field: digest(field) }))
    assert.equal(stamp?.[key], value, "stale Paris light " + key + " — run pnpm bake --stage 1");
}
