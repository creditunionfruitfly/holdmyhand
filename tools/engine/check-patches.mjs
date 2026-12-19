import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";

const base = "059f0b58718fab3a8ef3ac75c763f11164610bba";
const engine = "extern/raysynapse";
const git = (...args) => execFileSync("git", args, { encoding: "utf8" }).trim();
const fork = (...args) => git("-C", engine, ...args);

export function checkRows(commits, markdown) {
  const rows = markdown.split(/\r?\n/).map(line => line.split("|").map(cell => cell.trim()));
  for (const sha of commits) {
    const matches = rows.filter(row => row[1]?.replaceAll("`", "") === sha);
    if (matches.length !== 1 || matches[0].length !== 6 || !matches[0].slice(2, 5).every(Boolean))
      throw new Error(`Expected one complete docs/engine/patches.md row for ${sha}`);
  }
}

if (import.meta.main) {
  const [mode, pin] = git("ls-files", "--stage", "--", engine).split(/\s+/);
  if (mode !== "160000" || pin !== fork("rev-parse", "HEAD"))
    throw new Error("Check out the exact RaySynapse gitlink with git submodule update --init");
  const field = name => git("config", "-f", ".gitmodules", `submodule.${engine}.${name}`);
  if (field("branch") !== "holdmyhand" || field("url") !== "https://github.com/creditunionfruitfly/raysynapse.git")
    throw new Error("Unexpected RaySynapse fork or branch");
  fork("merge-base", "--is-ancestor", base, pin);
  const commits = fork("rev-list", `${base}..${pin}`).split(/\s+/).filter(Boolean);
  checkRows(commits, readFileSync("docs/engine/patches.md", "utf8"));
  console.log(`RaySynapse ${pin} with ${commits.length} logged patches.`);
}
