import { readFileSync, readdirSync, statSync } from "node:fs";
import { join } from "node:path";
import { parse } from "yaml";

const licenses = new Set(["original", "CC0-1.0", "CC-BY-4.0", "MIT", "Apache-2.0", "OFL-1.1", "owner-licensed"]);
const suffix = ".prov.yaml";
const filled = value => typeof value === "string" && value.trim() !== "";

export function validate(record) {
  for (const field of ["source", "tool", "date", "license", "author_role"])
    if (!filled(record?.[field])) throw new Error(`missing ${field}`);
  const date = new Date(record.date);
  if (!Number.isFinite(+date) || date.toISOString().slice(0, 10) !== record.date)
    throw new Error("expected a calendar date in YYYY-MM-DD format");
  if (!licenses.has(record.license)) throw new Error(`unknown license ${record.license}`);
  if ("derived_from_photos" in record && typeof record.derived_from_photos !== "boolean")
    throw new Error("derived_from_photos must be a boolean");
  if (record.derived_from_photos && !filled(record.likeness_release))
    throw new Error("photo-derived asset requires likeness_release");
}

export function checkFolder(root) {
  for (const entry of readdirSync(root, { withFileTypes: true })) {
    const path = join(root, entry.name);
    if (entry.isDirectory()) { checkFolder(path); continue; }
    if (!entry.isFile()) throw new Error(`Unexpected link or special file at ${path}`);
    if (entry.name === ".gitkeep" && statSync(path).size === 0) continue;
    if (entry.name.endsWith(suffix)) {
      if (!statSync(path.slice(0, -suffix.length), { throwIfNoEntry: false })?.isFile())
        throw new Error(`Orphan sidecar ${path}`);
      continue;
    }
    try { validate(parse(readFileSync(path + suffix, "utf8"))); }
    catch (error) { throw new Error(`${path}: ${error.message}`); }
  }
}

if (import.meta.main) {
  for (const root of ["art", "audio", "assets"]) checkFolder(root);
  console.log("Asset provenance verified.");
}
