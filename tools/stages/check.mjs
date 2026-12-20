import assert from "node:assert/strict";
import { crc32 } from "node:zlib";
import { readFileSync } from "node:fs";
import { parse } from "yaml";
import { bakeInputs, checkBake } from "../bake/fingerprint.mjs";
import { inspect } from "./library.mjs";
import { checkFolder } from "../provenance/check.mjs";

const read = file => JSON.parse(readFileSync("data/" + file + ".json"));
const { set, textures, materials, bookstalls } = read("paris");
const { course, frames } = read("performance");
const { hz } = read("run");
const { link_m: link } = read("tether");
const { placements, piano, barrel, girder } = read("hazards");

export function layout(events) {
  const nodes = new Map();
  const width = read("stages").blockout.trackWidth;
  const kinds = {
    barrel: [barrel.large[0], barrel.large[1] / 2, ["left", "right", "centre"]],
    keg: [barrel.small[0], barrel.small[1] / 2, ["jump"]],
    girder: [link * girder.links, piano.height, ["pass", "slide"]],
    piano: [piano.width, set.lampHeight, ["left", "right", "centre"]]
  };
  let previous = 0;
  for (const [i, [model, frame, x, move]] of events.entries()) {
    assert(Object.hasOwn(kinds, model), "unknown hazard");
    const [span, height, choices] = kinds[model];
    assert(choices.includes(move), "action incompatible with hazard");
    assert(Number.isInteger(frame) && frame > previous && frame < frames, "invalid crossing");
    assert(Number.isFinite(x) && Math.abs(x) + span / 2 <= width / 2, "outside carriageway");
    let d = course.takeSpeed * (frame / hz - course.rampSteps / course.cadence / 2);
    if (model === "barrel" || model === "keg") d += 2 * link;
    if (move === "pass") {
      const length = set.lampHeight - piano.height;
      d += Math.sqrt(length ** 2 - (length - course.dodgeMetres) ** 2);
    }
    const point = [x, height, -d].map(Math.fround);
    nodes.set("Pass-" + i, point);
    if (model === "girder") nodes.set("Line-" + i, point);
    previous = frame;
  }
  return nodes;
}

// Inspect the SCENE001 envelope without allocating a second copy of its geometry.
// Edges of a textured triangle must stay on the same print or spine.
// Check every instance. The same UV data may have multiple placements.
function checkBooks(bytes, material, draws, count, mesh, vertices, indices) {
  const { columns, rows, spines, stalls, volumes, gutter } = bookstalls;
  const side = textures.kitSide, width = side / columns, split = side-width;
  const used = new Set();
  const books = new Map();
  function tile(index) {
    assert(index < vertices);
    const uv = mesh + 64*index + 24;
    const x = bytes.readFloatLE(uv)*side, y = bytes.readFloatLE(uv+4)*side;
    const binding = y >= split;
    const w = binding ? side/spines : width;
    const h = binding ? width : split/rows;
    const g = gutter[Number(binding)];
    const u = x % w, v = (binding ? y-split : y) % h;
    assert(x < side && y < side && u>=g && v>=g && w-u>=g && h-v>=g, "bookstall gutter");
    const row = Math.floor(y/h);
    const id = (binding ? columns*rows : row*columns) + Math.floor(x/w);
    used.add(id);
    return id;
  }
  for (let i=0; i<count; ++i) {
    const d = draws + 40*i;
    if (bytes.readUInt32LE(d+4) !== material) continue;
    const node = bytes.readUInt32LE(d);
    const first = bytes.readUInt32LE(d+8), size = bytes.readUInt32LE(d+12);
    assert(first+size<=indices && size%3===0);
    const at = j => tile(bytes.readUInt32LE(mesh+64*vertices+4*(first+j)));
    for (let j=0; j<size; j+=3) {
      const id = at(j);
      assert(at(j+1)===id && at(j+2)===id, "crossed print boundary");
      if (id>=columns*rows) books.set(node,(books.get(node) ?? 0)+1);
    }
  }
  assert.equal(used.size, columns*rows+spines, "missing bookstall artwork");
  assert.equal(books.size, stalls, "missing bookstall");
  for (const faces of books.values())
    assert.equal(faces, volumes * 3 * 2, "each spine has a centre and two bevels");
}

// The cutwater and arch must remain single surfaces. Identical triangles
// on the two sides of the crossing competed for depth in the old model.
export function checkSpan(bytes, mesh, vertices, first, size, faces) {
  const base = mesh + 64*vertices;
  const point = i => {
    const id = bytes.readUInt32LE(base + 4*i);
    assert(id < vertices, "missing bridge vertex");
    const pos = mesh + 64*id;
    return bytes.toString("hex", pos, pos+12);
  };
  for (let i=first; i<first+size; i+=3) {
    const tri = [point(i), point(i+1), point(i+2)].sort().join("");
    assert(!faces.has(tri), "duplicate triangle in a bridge span");
    faces.add(tri);
  }
}

function checkArchitecture(bytes, records, count, nodes, materials, mesh, vertices, indices) {
  const bridge = new Map(), shops = new Map();
  const { facades, arches, frontage, recess } = read("paris").arcade;
  for (let j=0; j<count; ++j) {
    const at = records + 40*j;
    const node = nodes[bytes.readUInt32LE(at)], material = materials[bytes.readUInt32LE(at+4)];
    const id = node.split(".")[0];
    if (facades.includes(id)) {
      if (!shops.has(node)) shops.set(node,new Set());
      // The glass must sit behind the street-side mouldings. The bounds
      // are local, so identical shop kits can move anywhere on the quay.
      if (material === "Glazing") assert(bytes.readFloatLE(at+16)<=-recess, "flat shop window");
      shops.get(node).add(material);
    }
    if (id !== "Cinq arches") continue;
    if (!bridge.has(node)) bridge.set(node,new Set());
    assert(material !== "Silhouette", "untextured arch");
    const first = bytes.readUInt32LE(at+8), size = bytes.readUInt32LE(at+12);
    assert(first+size<=indices && size%3===0);
    checkSpan(bytes,mesh,vertices,first,size,bridge.get(node));
  }
  assert.equal(bridge.size, arches, "missing span");
  assert.equal(shops.size, frontage, "incomplete near bank");
  for (const id of facades) assert(shops.has(id), "missing facade " + id);
  for (const shop of shops.values())
    for (const m of ["Brasserie", "Brass", "Glazing", "Walnut"])
      assert(shop.has(m), "missing arcade material " + m);
}

// The native loader owns triangle, index, UV and transform validation.
export function checkPack(bytes, events = placements, { full = false, visit } = {}) {
  assert.equal(bytes.toString("ascii", 0, 8), "SCENE001", "fetch assets/stages with Git LFS");
  let offset = 8;
  function take(n) {
    assert(n >= 0 && offset + n <= bytes.length, "truncated stage");
    offset += n;
    return offset - n;
  }
  const int = () => bytes.readInt32LE(take(4));
  const name = () => bytes.toString("utf8", take(int()), offset);
  const [nodes, draws, surfaces, images, vertices, indices] = Array.from({ length: 6 }, int);
  for (const size of [nodes, draws, surfaces, images, vertices, indices]) assert(size > 0);
  const expected = layout(events), labels = [];
  for (let i = 0; i < nodes; ++i) {
    const key = name();
    labels.push(key);
    assert.equal(int(), -1, "stage transforms must be absolute");
    const at = take(64);
    if (/^(Pass|Line)-/.test(key)) {
      const position = [12, 13, 14].map(k => bytes.readFloatLE(at + k * 4));
      assert.deepEqual(position, expected.get(key), "stage and hazard layout disagree at " + key);
      expected.delete(key);
    }
  }
  assert(!expected.size, "missing hazards or suspension cables");
  const records = take(draws * 40);
  const names = new Set();
  let editions = -1, printed = -1;
  for (let i = 0; i < surfaces; ++i) {
    const key = name();
    assert(!names.has(key));
    names.add(key);
    const at = take(64);
    if (key === "Impressions") {
      printed = i;
      editions = bytes.readInt32LE(at + 44);
      assert(editions >= 0 && editions < images, "unbound bookstall prints");
    }
    if (key === "Canopy") {
      assert(bytes.readFloatLE(at + 40) > 0 && bytes.readInt32LE(at + 44) >= 0, "missing leaf mask");
      assert.equal(bytes.readInt32LE(at + 60), 1, "one-sided foliage");
    }
  }
  for (const key of ["Setts", "La Seine", "Heavens", "Canopy", "Lutetian stone", "Impressions"]) assert(names.has(key));
  const mesh = take(vertices * 64 + indices * 4);
  checkBooks(bytes, printed, records, draws, mesh, vertices, indices);
  checkArchitecture(bytes, records, draws, labels, [...names], mesh, vertices, indices);
  const missing = new Set(["Foliage", "Editions-Diffuse", "Sky radiance"]);
  for (const { id, maps, tile } of materials) if (tile)
    for (const [kind] of maps) missing.add(id + "-" + kind);
  for (let i = 0; i < images; ++i) {
    const key = name();
    assert(missing.delete(key), "unexpected texture " + key);
    if (i === editions) assert.equal(key, "Editions-Diffuse", "wrong bookstall texture");
    const sky = key === "Sky radiance";
    const colour = key === "Foliage" || key.endsWith("-Diffuse");
    const close = key === "Foliage" || key.startsWith("cobblestone_pavement-");
    const upgrade = sky || textures.nativeSurfaces.some(id => key.startsWith(id + "-"));
    const base = sky ? textures.skySide : close ? textures.closeSide : textures.kitSide;
    const side = full && upgrade ? base * 2 : base;
    const header = offset;
    let w = int(), h = int();
    const format = int(), levels = int();
    assert.deepEqual([w, h, format, levels],
      [side, sky ? side / 4 : side, sky ? 2 : colour ? 4 : 3, 1 + Math.log2(side)], key);
    for (let level = 0; level < levels; ++level) {
      take(sky ? w * h * 8 : Math.ceil(w / 4) * Math.ceil(h / 4) * 16);
      w = Math.max(1, w >> 1);
      h = Math.max(1, h >> 1);
    }
    visit?.({ name: key, header, end: offset, sky, upgrade, levels, format, w: side, h: sky ? side / 4 : side });
  }
  assert(!missing.size && offset === bytes.length, "missing image or trailing content");
  return { nodes, draws, surfaces, images, vertices, crossings: events.length };
}

export async function checkParis() {
  await inspect();
  checkFolder("art/stages");
  checkFolder("assets/stages");
  const credits = readFileSync("CREDITS.md", "utf8");
  const dossier = readFileSync("docs/references/paris.md", "utf8");
  assert(dossier.includes("Paris") && dossier.includes("https://"));
  for (const { id, authors } of materials) {
    assert(credits.includes("https://polyhaven.com/a/" + id));
    for (const author of authors) assert(credits.includes(author));
  }
  const field = readFileSync("assets/stages/paris-light.pack");
  const { atlasSize: size } = read("gi").quay;
  assert.equal(field.toString("ascii", 0, 4), "RSE1");
  assert.deepEqual([field.readUInt32LE(4), field.readUInt32LE(8)], [4 * size, 3 * size]);
  assert.equal(field.length, 16 + 8 * 12 * size * size);
  assert.equal(field.readUInt32LE(12), crc32(field.subarray(16)), "damaged light field");
  const scene = readFileSync("assets/stages/paris.pack");
  const stamp = parse(readFileSync("assets/stages/paris-light.pack.prov.yaml","utf8")).bake_sha256;
  checkBake(stamp, bakeInputs(scene, readFileSync("art/stages/paris/canopy.png")), field);
  return checkPack(scene);
}

if (import.meta.main) console.log("Paris", await checkParis());
