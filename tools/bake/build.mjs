import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, renameSync, writeFileSync } from "node:fs";
import { availableParallelism } from "node:os";
import { PNG } from "pngjs";
import { checkPack } from "../stages/check.mjs";

const args = process.argv.slice(2).filter(arg => arg !== "--");
if (args.join(" ") !== "--stage 1") throw Error("Usage: pnpm bake --stage 1");
const stage = "assets/stages/paris.pack";
checkPack(readFileSync(stage));
const mask = readFileSync("art/stages/paris/canopy.png");
if (mask[0] !== 137) throw Error('Fetch the atlas with git lfs pull --include="art/stages/paris/canopy.png"');
const { data, width, height } = PNG.sync.read(mask);
const path = "out/bake";
mkdirSync(path, { recursive: true });
const alpha = Uint8Array.from({ length: width * height }, (_, i) => Number(data[4 * i + 3] > 255 / 2));
writeFileSync(path + "/leaves.bin", alpha);
const jobs = process.env.HMH_BAKE_JOBS ?? Math.max(1, Math.floor(availableParallelism() / 2));
const output = path + "/paris-light.pack";
execFileSync("out/cpu/bake-quay" + (process.platform === "win32" ? ".exe" : ""),
  [stage, path + "/leaves.bin", output, String(jobs)], { stdio: "inherit" });
renameSync(output, "assets/stages/paris-light.pack");
