import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { checkPack } from "./check.mjs";

export const extension = "assets/stages/paris-detail-full.pack";
const magic = Buffer.from("HMHMIP01");
const digest = data => createHash("sha256").update(data).digest();

// Store only the missing top levels, in the same order as their parent
// textures. Bind each to its existing image and mip chain. A geometry edit
// can reuse these bytes without repeating the entire stage in Git LFS.
function sources(pack) {
  const images = [];
  const hash = createHash("sha256");
  checkPack(pack, undefined, { visit: image => {
    if (!image.upgrade) return;
    const { name, header, end, sky, w, h } = image;
    hash.update(name).update(pack.subarray(header, end));
    images.push({ ...image, length: (2*w) * (2*h) * (sky ? 8 : 1) });
  } });
  assert(images.length > 0);
  return { images, identity: hash.digest() };
}

export function topLevels(pack, encode) {
  const { images, identity } = sources(pack);
  const levels = images.map(image => {
    const bytes = encode(image);
    assert.equal(bytes.length, image.length, "native layer size " + image.name);
    return bytes;
  });
  const body = Buffer.concat(levels);
  return Buffer.concat([magic, identity, digest(body), body]);
}

export function fullStage(pack = readFileSync("assets/stages/paris.pack"),
                          detail = readFileSync(extension)) {
  const { images, identity } = sources(pack);
  const offset = magic.length + identity.length;
  const body = detail.subarray(offset + identity.length);
  assert(detail.subarray(0, magic.length).equals(magic), "fetch the native Paris layers with Git LFS");
  assert(detail.subarray(magic.length, offset).equals(identity), "stale Paris layers");
  assert(detail.subarray(offset, offset + identity.length).equals(digest(body)), "damaged Paris layers");
  const chunks = [];
  let cursor = 0, start = 0;
  for (const { header, length, w, h, levels } of images) {
    const replacement = Buffer.from(pack.subarray(header, header + 16));
    replacement.writeUInt32LE(w * 2);
    replacement.writeUInt32LE(h * 2, 4);
    replacement.writeUInt32LE(levels + 1, 12);
    const mip = body.subarray(start, start + length);
    assert.equal(mip.length, length, "missing native image data");
    chunks.push(pack.subarray(cursor, header), replacement, mip);
    cursor = header + replacement.length;
    start += length;
  }
  assert.equal(start, body.length, "unexpected native image data");
  chunks.push(pack.subarray(cursor));
  const stage = Buffer.concat(chunks);
  checkPack(stage, undefined, { full: true });
  return stage;
}

if (import.meta.main)
  console.log("Full Paris stage validated", fullStage().length, "bytes");
