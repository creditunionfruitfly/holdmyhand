import assert from "node:assert/strict";
import { NodeIO } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";

function positions(prim) {
  const positions = prim.getAttribute("POSITION");
  return Array.from({ length: positions.getCount() }, (_, i) => positions.getElement(i, []).join());
}

// Split custom normals in Blender are quantized in different local bases on the two meshes.
// Copy one frame of reference to every UV duplicate and lock the seam across all expressions.
export async function stitch(input, output) {
  const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
  const doc = await io.read(input);
  const mesh = name => doc.getRoot().listMeshes().find(m => m.getName() === name);
  const neck = mesh("Neck").listPrimitives()[0];
  const face = mesh("Portrait").listPrimitives().find(p => p.getMaterial().getName() === "portrait");
  const normals = new Map();
  const shared = new Set();
  for (const [i, key] of positions(neck).entries()) {
    const n = neck.getAttribute("NORMAL");
    if (!normals.has(key)) normals.set(key, n.getElement(i, []));
    else n.setElement(i, normals.get(key));
  }
  for (const [i, key] of positions(face).entries()) {
    if (!normals.has(key)) continue;
    shared.add(key);
    face.getAttribute("NORMAL").setElement(i, normals.get(key));
    for (const shape of face.listTargets()) {
      assert.deepEqual(shape.getAttribute("POSITION").getElement(i, []), [0, 0, 0], "moving neck seam");
      shape.getAttribute("NORMAL")?.setElement(i, [0, 0, 0]);
    }
  }
  assert(shared.size, "disconnected head");
  await io.write(output, doc);
  return output;
}
