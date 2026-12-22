import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { shapes } from "./names.mjs";

const json = file => JSON.parse(readFileSync(file, "utf8"));
const skeleton = json("art/character/rig/skeleton.json");
const perf = json("data/performance.json");
const smile = json("data/smile.json");
const { hz } = json("data/run.json");

// Character-specific checks on top of RaySynapse's pack and animation validation.
// Field sizes follow engine/animation/pack.mjs and engine/assets/pack.mjs.
export function inspect(actor, bytes, onGeometry) {
  let cursor = 0;
  function take(n) {
    const p = cursor;
    cursor += n;
    assert(cursor <= bytes.length, "truncated rig");
    return p;
  }
  const u = () => bytes.readUInt32LE(take(4));
  const f = () => bytes.readFloatLE(take(4));
  const word = (n = u()) => bytes.toString("utf8", take(n), cursor);
  const many = (n, read) => Array.from({ length: n }, () => read());
  const lead = actor === "her";
  assert.equal(word(8), "SKIN0001", "missing rig, check git lfs pull");
  const [nodes, bindings, vertices, morphs, clips] = many(5, u);
  const model = skeleton[actor];
  assert.equal(bindings, model.length);
  assert.equal(morphs, lead ? shapes.length : 0);
  assert.equal(clips, perf.clips.length);
  const bones = many(nodes, () => ({ name: word(), parent: bytes.readInt32LE(take(44)) }));
  const bound = many(bindings, () => bones[bytes.readUInt32LE(take(68))]);
  for (const [name, parent] of model) {
    const bone = bound.find(b => b.name === name);
    assert(bone, `unbound ${name}`);
    if (parent) assert.equal(bones[bone.parent]?.name, parent, `reparented ${name}`);
  }
  const weights = take(64 * vertices);
  const moved = new Set();
  for (const name of shapes.slice(0, morphs)) {
    assert.equal(word(), name);
    assert.equal(f(), 0);
    const count = u();
    let deforms = false;
    for (let i = 0; i < count; ++i) {
      const vertex = u();
      moved.add(vertex);
      const p = take(36);
      if (!deforms) deforms = [0, 4, 8].some(d => bytes.readFloatLE(p + d) !== 0);
    }
    assert(deforms, `empty shape ${name}`);
  }
  const names = many(clips, () => {
    const name = word();
    assert.equal(f(), Math.fround((perf.frames - 1) / hz));
    const tracks = u();
    assert.equal(tracks, bindings + 1 + morphs);
    const keys = new Set();
    for (let i = 0; i < tracks; ++i) {
      const [kind, target, mode, samples] = many(4, u);
      assert.equal(mode, 1, "expected linear interpolation");
      assert.equal(samples, perf.frames, "incomplete take");
      keys.add(`${kind}/${target}`);
      for (let k = 0; k < samples; ++k) assert.equal(f(), Math.fround(k / hz), "misaligned take");
      take(16 * samples);
    }
    for (const joint of bound) assert(keys.has("1/" + bones.indexOf(joint)), `unkeyed ${joint.name}`);
    assert(keys.has("0/" + bones.findIndex(b => b.name === "Root")), "missing root motion");
    for (let i = 0; i < morphs; ++i) assert(keys.has("3/" + i), `unkeyed ${shapes[i]}`);
    return name;
  });
  assert.deepEqual(names.sort(), perf.clips);

  assert.equal(word(8), "SCENE001");
  const [objects, batches, materials, maps, count, indices] = many(6, u);
  assert.equal(objects, 1);
  assert.equal(count, vertices);
  word();
  take(68);
  const draws = many(batches, () => {
    const [, material, first, size] = many(4, u);
    take(24);
    return { material, first, size };
  });
  const surfaces = many(materials, () => {
    const name = word();
    take(44);
    const slots = many(3, () => bytes.readInt32LE(take(4)));
    take(8);
    return { name, slots };
  });
  const geometry = take(64 * vertices);
  const elements = take(4 * indices);
  const formats = many(maps, () => {
    word();
    const [w, h, format, levels] = many(4, u);
    assert.equal(w, perf.texture_side);
    assert.equal(h, w);
    assert.equal(levels, Math.log2(w) + 1);
    assert([3, 4].includes(format), "expected BC7");
    for (let i = 0; i < levels; ++i) take(16 * Math.ceil((w >> i) / 4) ** 2);
    return format;
  });
  assert.equal(cursor, bytes.length, "unexpected rig payload");
  for (const side of ["l", "r"]) {
    const mat = surfaces.find(m => m.name === (lead ? "palm-" : "forearm-") + side);
    assert.deepEqual(mat.slots.slice(0, 2).map(i => formats[i]), [4, 3], "missing colour or normal map");
  }
  const byName = name => draws.filter(d => surfaces[d.material].name === name);
  function eachVertex(draw, fn) {
    assert(draw, "missing fitted surface");
    for (let i = 0; i < draw.size; ++i) fn(bytes.readUInt32LE(elements + 4 * (draw.first + i)));
  }
  function stitches(draw) {
    // The needle enters the cloth at a shared position. Separate ends
    // keep the two normals because each arch bends in its own direction.
    const links = new Map(), at = new Map(), coord = new Map();
    let tri = [];
    eachVertex(draw, i => {
      if (!links.has(i)) {
        const p = [0, 4, 8].map(k => bytes.readFloatLE(geometry + 64*i + k));
        links.set(i, new Set());
        coord.set(i, p);
        const key = p.join();
        at.set(key, (at.get(key) ?? 0) + 1);
      }
      tri.push(i);
      if (tri.length === 3) {
        for (const a of tri) for (const b of tri) if (a !== b) links.get(a).add(b);
        tri = [];
      }
    });
    const seam = new Map(), [min, max] = perf.topstitch.pitch_m;
    while (links.size) {
      const stack = [links.keys().next().value], holes = [];
      let count = 0;
      while (stack.length) {
        const i = stack.pop();
        if (!links.has(i)) continue;
        stack.push(...links.get(i));
        links.delete(i);
        const p = coord.get(i);
        if (at.get(p.join()) === 2) holes.push(p);
        ++count;
      }
      assert(count === 6 && holes.length === 2, "split cuff stitch");
      const [a, b] = holes, gap = Math.hypot(...a.map((x, k) => x-b[k]));
      assert(gap >= min && gap <= max, "cuff stitch pitch");
      for (const [x, y] of [[a.join(), b.join()], [b.join(), a.join()]]) {
        if (!seam.has(x)) seam.set(x, new Set());
        seam.get(x).add(y);
      }
    }
    const rows = [];
    while (seam.size) {
      let count = 0, next = seam.keys().next().value;
      const first = next;
      do {
        const adjacent = seam.get(next);
        assert.equal(adjacent?.size, 2, "open cuff stitching");
        seam.delete(next);
        next = [...adjacent].find(key => seam.has(key)) ?? first;
        ++count;
      } while (next !== first);
      rows.push(count);
    }
    assert.deepEqual(rows.sort((a, b) => a-b), perf.topstitch.rows, "cuff stitch rows");
  }

  // At a material boundary the exporter duplicates vertices. The two
  // copies must deform identically under every clip and facial shape.
  function seam(label, a, b, count) {
    const rest = new Map(), shared = new Set();
    const xyz = i => bytes.toString("hex", geometry + 64 * i, geometry + 64 * i + 12);
    const diff = (base, size, i, j) => Buffer.compare(
      bytes.subarray(base + 64 * i, base + 64 * i + size),
      bytes.subarray(base + 64 * j, base + 64 * j + size));
    eachVertex(a, i => rest.set(xyz(i), i));
    eachVertex(b, i => {
      const key = xyz(i), j = rest.get(key);
      if (j === undefined) return;
      shared.add(key);
      assert(!moved.has(i) && !moved.has(j), `morph crosses ${label} seam`);
      assert(!diff(geometry, 24, i, j) && !diff(weights, 64, i, j), `split ${label} seam`);
    });
    assert.equal(shared.size, count, `missing ${label} vertices`);
  }
  if (lead) {
    const { repeat, columns, rows } = perf.pinstripe;
    const u = new Set(), v = new Set();
    for (const draw of byName("Twill")) eachVertex(draw, i => {
      u.add(bytes.readFloatLE(geometry + 64*i + 24));
      v.add(bytes.readFloatLE(geometry + 64*i + 28));
    });
    assert.deepEqual([u.size, v.size, Math.min(...u), Math.max(...u)],
                     [columns, rows, 0, repeat], "Twill fold grid or texture repeat");

    const [enamel] = byName("Enamel");
    // Inspect the actual glTF triangles without assuming Blender vertex
    // order or the diagonal chosen when a quad is split.
    const neighbours = new Map(), crowns = [];
    let face = [];
    eachVertex(enamel, id => {
      face.push(id);
      if (face.length !== 3) return;
      for (const i of face) {
        if (!neighbours.has(i)) neighbours.set(i, new Set());
        for (const j of face) if (i !== j) neighbours.get(i).add(j);
      }
      face = [];
    });
    while (neighbours.size) {
      const stack = [neighbours.keys().next().value], x = [], y = [];
      while (stack.length) {
        const id = stack.pop(), adjacent = neighbours.get(id);
        if (!adjacent) continue;
        stack.push(...adjacent);
        neighbours.delete(id);
        x.push(bytes.readFloatLE(geometry + 64 * id));
        y.push(bytes.readFloatLE(geometry + 64 * id + 4));
      }
      assert.equal(x.length, smile.sides * smile.rings, "split enamel island");
      crowns.push({ centre: (Math.min(...x) + Math.max(...x)) / 2, edge: Math.min(...y) });
    }
    const n = smile.islands_per_quadrant;
    assert.equal(crowns.length, 4 * n);
    for (const sign of [-1, 1]) {
      const row = crowns.filter(c => c.centre * sign > 0);
      assert.equal(row.length, 2 * n);
      row.sort((a, b) => b.edge - a.edge);
      const [central, lateral] = row.slice(0, n).sort((a, b) => (a.centre - b.centre) * sign);
      // At 1–2 metres the two binary32 roundings cost at most one ULP.
      assert(Math.abs(lateral.edge - central.edge - smile.lateral_step_m) <= 2 ** -23, "incisal step");
    }
    const [neck, head] = byName("portrait");
    assert.equal(formats[surfaces[head.material].slots[0]], 4);
    seam("neck", neck, head, perf.neck_vertices);
    const facial = new Set();
    for (const part of [head, ...["Upper lashes", "Tearline", "Tongue"].flatMap(byName)])
      eachVertex(part, i => facial.add(i));
    for (const i of moved) assert(facial.has(i), "morph on body");
  } else {
    for (const [side, suffix] of [["l", ""], ["r", ".001"]]) {
      const [, , elbow, wrist] = model.find(([name]) => name === "lowerarm_" + side);
      const axis = wrist.map((x, k) => x-elbow[k]);
      const reach = Math.hypot(...axis);
      const [skin] = byName("forearm-" + side);
      eachVertex(skin, i => {
        const z = axis.reduce((sum, d, k) =>
          sum + d * (bytes.readFloatLE(geometry + 64*i + 4*k) - elbow[k]), 0) / reach;
        assert(z >= perf.topstitch.mask_m, "unmasked upper arm");
      });
      const [body] = byName("Runner • indigo" + suffix);
      const [fold] = byName("Runner • chambray" + suffix);
      seam("cuff", body, fold, perf.cuff_vertices);
      stitches(byName("Runner • twill" + suffix)[0]);
    }
  }
  if (onGeometry) onGeometry({ actor, vertices, draws, surfaces, geometry, elements, bytes });
  return { actor, bindings, vertices, morphs, maps, frames: perf.frames, clips };
}

export function checkRigs() {
  return ["her", "runner"].map(actor => inspect(actor, readFileSync(`assets/character/${actor}.rig`)));
}
