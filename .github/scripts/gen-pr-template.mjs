import { readFileSync, writeFileSync } from "node:fs";
import { parse } from "yaml";

export function generate(agents) {
  const section = agents.match(/## Roles\s+```yaml\s+([\s\S]*?)```/);
  const done = agents.split("## Definition of done")[1]?.split(/\n## /)[0]?.trim();
  if (!section || !done?.includes("- [ ]")) throw new Error("Missing roles or completion checklist");
  const { roles, shared } = parse(section[1]);
  const path = value => "`" + value + "`";
  const owners = Object.entries(roles).map(([role, rule]) =>
    `- [ ] **${role}** covers ${rule.owns.map(path).join(", ")}`);
  const approvals = shared.map(rule => {
    for (const role of rule.approvers) if (!(role in roles)) throw new Error(`Unknown role ${role}`);
    return `- [ ] ${path(rule.path)} requires ${rule.approvers.join(", ")}`;
  });
  return [
    "<!-- Generated from AGENTS.md by .github/scripts/gen-pr-template.mjs -->",
    "## Task and change", "<!-- Link the task, name the flag and explain the change. -->",
    "## Verification", "<!-- Include commands, results, replay hash and visual or timing evidence as applicable. -->",
    "## Owner sign-off", "Check every applicable owner. The most specific path wins.",
    owners.join("\n"), "## Shared approvals", approvals.join("\n"),
    "## Definition of done", done
  ].join("\n\n") + "\n";
}

if (import.meta.main) {
  const template = ".github/pull_request_template.md";
  const expected = generate(readFileSync("AGENTS.md", "utf8"));
  if (process.argv.includes("--check")) {
    if (readFileSync(template, "utf8") !== expected)
      throw new Error("Stale PR template. Run node .github/scripts/gen-pr-template.mjs");
    console.log("PR template matches AGENTS.md.");
  } else writeFileSync(template, expected);
}
