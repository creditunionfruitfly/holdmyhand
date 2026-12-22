import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { resolve } from "node:path";

const { materials } = JSON.parse(readFileSync("data/paris.json"));
const root = resolve("out/stages/library");
export const inputFile = (id, kind) => resolve(root, id + "-" + kind + (kind === "hdri" ? ".exr" : ".jpg"));

export async function inspect({ download = false } = {}) {
  const ids = new Set();
  if (download) mkdirSync(root, { recursive: true });
  for (const { id, maps, authors, tile } of materials) {
    assert(/^[a-z0-9_]+$/.test(id) && !ids.has(id) && authors.length);
    ids.add(id);
    const sky = tile === undefined;
    if (!sky) assert(tile > 0);
    assert.deepEqual(maps.map(row => row[0]), sky ? ["hdri"] : ["Diffuse", "nor_gl", "arm"]);
    for (const [role, path, digest] of maps) {
      assert(/^[0-9]+k\/(?:[a-z0-9_]+\/)?[a-zA-Z0-9_]+\.(?:jpg|exr)$/.test(path));
      assert(/^[a-f0-9]{64}$/.test(digest));
      const file = inputFile(id, role);
      const local = existsSync(file);
      if (!download && !local) continue;
      let bytes;
      if (local) bytes = readFileSync(file);
      else {
        const base = "https://dl.polyhaven.org/file/ph-assets/" + (sky ? "HDRIs/exr/" : "Textures/jpg/");
        const response = await fetch(base + path, {
          headers: { "User-Agent": "HoldMyHandChaosRun/0.0.0 (https://github.com/creditunionfruitfly/holdmyhand; offline stage build)" }
        });
        if (!response.ok) throw Error("Cannot fetch " + path);
        bytes = Buffer.from(await response.arrayBuffer());
      }
      assert.equal(createHash("sha256").update(bytes).digest("hex"), digest, "Changed input " + path);
      if (!local) writeFileSync(file, bytes, { flag: "wx" });
    }
  }
  return ids;
}

if (import.meta.main) {
  const download = process.argv.includes("--download");
  const ids = await inspect({ download });
  console.log("Paris material sets", ids.size, download ? "ready" : "catalogued");
}
