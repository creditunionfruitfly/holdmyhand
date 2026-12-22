import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, renameSync, writeFileSync } from "node:fs";
import { availableParallelism } from "node:os";
import { PNG } from "pngjs";
import assert from "node:assert/strict";
import { parseDocument } from "yaml";
import { bakeInputs, digest } from "./fingerprint.mjs";
import { checkPack } from "../stages/check.mjs";

const args = process.argv.slice(2).filter(arg => arg !== "--");
if (args.join(" ")==="--stage 10") {
  const {bake} = await import("./orrery.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ")==="--stage 9") {
  const {bake} = await import("./flight.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 8") {
  const {bake} = await import("./polar.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 7") {
  const {bake} = await import("./neva.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 6") {
  const {bake} = await import("./australia.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 5") {
  const {bake} = await import("./miami.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 4") {
  const {bake} = await import("./tokyo.mjs");
  const crossers = await import("./umbrellas.mjs");
  bake();
  crossers.bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 3") {
  const {bake} = await import("./sahara.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") === "--stage 2") {
  const {bake} = await import("./temple.mjs");
  bake();
  process.exit(0);
}
if (args.join(" ") !== "--stage 1") throw Error("Select --stage 1, 2, 3, 4, 5, 6, 7, 8, 9 or 10");
const stage = "assets/stages/paris.pack";
const scene = readFileSync(stage);
checkPack(scene);
const mask = readFileSync("art/stages/paris/canopy.png");
if (mask[0] !== 137) throw Error('Fetch the atlas with git lfs pull --include="art/stages/paris/canopy.png"');
const source = bakeInputs(scene, mask);
const { data, width, height } = PNG.sync.read(mask);
const path = "out/bake";
mkdirSync(path, { recursive: true });
const alpha = Uint8Array.from({ length: width * height }, (_, i) => Number(data[4 * i + 3] > 255 / 2));
writeFileSync(path + "/leaves.bin", alpha);
const jobs = process.env.HMH_BAKE_JOBS ?? Math.max(1, Math.floor(availableParallelism() / 2));
const output = path + "/paris-light.pack";
const field = "assets/stages/paris-light.pack";
// Refresh the C++ constants if the light or layout changed since configure.
execFileSync("cmake", ["--build", "out/cpu", "--target", "bake-quay"], { stdio: "inherit" });
execFileSync("out/cpu/bake-quay" + (process.platform === "win32" ? ".exe" : ""),
  [stage, path + "/leaves.bin", output, String(jobs)], { stdio: "inherit" });
assert.deepEqual(source, bakeInputs(readFileSync(stage), readFileSync("art/stages/paris/canopy.png")),
  "Paris inputs changed during the bake");
const sidecar = field + ".prov.yaml";
const info = parseDocument(readFileSync(sidecar, "utf8"));
assert.deepEqual(info.errors, []);
info.set("bake_sha256", { ...source, field: digest(readFileSync(output)) });
const record = path + "/paris-light.pack.prov.yaml";
writeFileSync(record,info.toString({ lineWidth: 0 }));
renameSync(output,field);
renameSync(record,sidecar);
