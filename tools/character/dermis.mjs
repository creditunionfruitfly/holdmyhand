import { NodeIO } from "@gltf-transform/core";
import {ALL_EXTENSIONS} from "@gltf-transform/extensions";
import { PNG } from "pngjs";
import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const {seed, sfc32, replay: {prime}} = JSON.parse(readFileSync("data/run.json"));
const cfg = JSON.parse(readFileSync("data/dermis.json"));
const diff = (a, b) => a.map((x, i) => x - b[i]);
const dot = (a, b) => a.reduce((s, x, i) => s + x * b[i], 0);
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const unit = v => v.map(x => x / Math.hypot(...v));
const clamp = t => Math.max(0, Math.min(1, t));
const blend = t => t * t * (3 - 2 * t);
const fade = ([a, b], x) => blend(clamp((x - a) / (b - a)));
const channels = [0, 1, 2];

function raster(primitives, size, visit) {
  for (const p of primitives) {
    const xyz = p.getAttribute("POSITION"), st = p.getAttribute("TEXCOORD_0");
    const ids = p.getIndices().getArray();
    const uv = i => st.getElement(ids[i], []).map(t => t * size - .5);
    const pos = i => xyz.getElement(ids[i], []);
    for (let i = 0; i < ids.length; i += 3) {
      const A = uv(i), B = uv(i + 1), C = uv(i + 2);
      const [x, y] = A, [u, v] = diff(B, A), [s, t] = diff(C, A);
      const det = u * t - s * v;
      if (!det) continue;
      const a = pos(i), b = diff(pos(i + 1), a), c = diff(pos(i + 2), a);
      const lo = d => Math.max(0, Math.ceil(Math.min(A[d], B[d], C[d])));
      const hi = d => Math.min(size - 1, Math.floor(Math.max(A[d], B[d], C[d])));
      const first = lo(0), last = hi(0), bottom = hi(1);
      for (let j = lo(1); j <= bottom; j++)
        for (let k = first; k <= last; k++) {
          const p = ((k - x) * t - (j - y) * s) / det, q = (u * (j - y) - v * (k - x)) / det;
          if (p >= 0 && q >= 0 && p + q <= 1) visit(k, j, a.map((r, d) => r + b[d] * p + c[d] * q));
        }
    }
  }
}

async function groups(file) {
  const root = (await new NodeIO().registerExtensions(ALL_EXTENSIONS).read(file)).getRoot();
  const surfaces = new Map();
  for (const mesh of root.listMeshes())
    for (const p of mesh.listPrimitives()) {
      const name = p.getMaterial().getName();
      if (!/^(portrait|(?:forearm|palm)-[lr])$/.test(name)) continue;
      if (!surfaces.has(name)) surfaces.set(name, []);
      surfaces.get(name).push(p);
    }
  const joint = name => root.listNodes().find(n => n.getName() === name).getWorldTranslation();
  return {surfaces, joint};
}

// A dyadic decomposition retains the actual cross-channel statistics at each
// scale. Sample differences from the parent mean, never an image tile.
export function pigment(image, [cx, cy, pitch]) {
  let size = cfg.swatch;
  assert(Number.isInteger(Math.log2(size)) && size > 1);
  assert(
      cx - size / 2 >= 0 && cy - size / 2 >= 0 && cx + size / 2 <= image.width &&
          cy + size / 2 <= image.height,
      "invalid skin swatch");
  let pixels = Array.from({length: size * size}, (_, i) => {
    const u = cx - size / 2 + i % size, v = cy - size / 2 + Math.floor(i / size);
    const offset = 4 * (v * image.width + u);
    return channels.map(c => image.data[offset + c]);
  });
  const bands = [];
  for (let step = pitch; size > 1; step *= 2) {
    const half = size / 2;
    const next = [], rgb = [];
    for (let y = 0; y < size; y += 2)
      for (let x = 0; x < size; x += 2) {
        const i = y * size + x;
        const children = [pixels[i], pixels[i + 1], pixels[i + size], pixels[i + size + 1]];
        const mean = channels.map(k => children.reduce((s, p) => s + p[k], 0) / 4);
        next.push(mean);
        for (const child of children) rgb.push(...diff(child, mean));
      }
    bands.push({step, band: Math.sqrt(pitch / step), table: new Float32Array(rgb)});
    size = half;
    pixels = next;
  }
  return {bands, mean: pixels[0]};
}

// A lattice in bind space keeps the variation continuous at UV cuts
// and prevents it from sliding when the hand rotates.
export function variation({bands}, point) {
  const rgb = [0, 0, 0];
  const mix = (id, x) => Math.imul(id ^ x, prime);
  for (let k = 0; k < bands.length; k++) {
    const {step, table, band} = bands[k];
    const x = point[0] / step, y = point[1] / step, z = point[2] / step;
    const a = Math.floor(x), b = Math.floor(y), c = Math.floor(z);
    const u = blend(x - a), v = blend(y - b), w = blend(z - c);
    const hash = mix(seed, k);
    for (let dz = 0; dz < 2; ++dz) {
      const h = mix(hash, c + dz);
      for (let dy = 0; dy < 2; ++dy) {
        const j = mix(h, b + dy);
        const weight = (dz ? w : 1 - w) * (dy ? v : 1 - v);
        for (let dx = 0; dx < 2; ++dx) {
          let code = mix(j, a + dx);
          code = mix(code, code >>> 16);
          const i = 3 * Math.floor((code >>> 0) / 2 ** 32 * (table.length / 3));
          const f = weight * (dx ? u : 1 - u);
          for (let channel = 0; channel < 3; ++channel) rgb[channel] += f * table[i + channel] * band;
        }
      }
    }
  }
  // Integral of smoothstep(t)^2 + (1-smoothstep(t))^2 is 26/35 on
  // the unit interval. Compensate the variance lost over three axes.
  return rgb.map(n => n * (35 / 26) ** 1.5);
}

// Project the subpixel area of the runner's fine hairs onto a cylinder
// before reducing to the atlas. Wrap the azimuth of every splat.
export function strands(wrist, elbow, axis, side) {
  let a = 0, b = seed, c = 0, d = 1;
  const {shiftRight, shiftLeft, rotation, warmup} = sfc32;
  function roll() {
    const result = (a + b + d++) >>> 0;
    a = b ^ (b >>> shiftRight);
    b = (c + (c << shiftLeft)) >>> 0;
    c = ((c << rotation | c >>> (32 - rotation)) + result) >>> 0;
    return result / 2 ** 32;
  }
  for (let i = 0; i < warmup; i++) roll();
  if (side === "r") roll();
  const {radius, depth, density, length, diameter, lengthSpread, diameterSpread} = cfg.shaft;
  const rows = Math.ceil(2 * Math.PI * radius / cfg.his[2]), pitch = 2 * Math.PI * radius / rows;
  const cols = Math.ceil(Math.hypot(...diff(elbow, wrist)) / pitch);
  const field = new Float32Array(rows * cols);
  const count = Math.round(density * field.length * pitch * pitch);
  function bilinear(x, y, area = 0) {
    const i = Math.floor(x), j = Math.floor(y);
    let value = 0;
    for (let u = 0; u < 2; ++u)
      for (let v = 0; v < 2; ++v) {
        if (i + u < 0 || i + u >= cols) continue;
        const index = cols * ((j + v + rows) % rows) + i + u;
        const weight = (1 - Math.abs(i + u - x)) * (1 - Math.abs(j + v - y));
        value += weight * field[index];
        if (area) field[index] += weight * area;
      }
    return value;
  }
  // A uniform offset with unit variance.
  const random = () => Math.sqrt(3) * (2 * roll() - 1);
  for (let k = 0; k < count; k++) {
    const x = roll() * cols, y = roll() * rows;
    const span = (length + random() * lengthSpread) / pitch;
    const width = (diameter + random() * diameterSpread) / pitch;
    const sweep = (2 * roll() - 1) * depth / pitch;
    const samples = Math.ceil(2 * span);
    for (let s = 0; s < samples; s++) {
      const t = (s + .5) / samples;
      bilinear(x - span * t, y + sweep * t * t, span * width / samples);
    }
  }
  const basis = unit(cross(axis, [0, 1, 0])), up = cross(axis, basis);
  return p => {
    const v = diff(p, wrist);
    const x = dot(v, axis) / pitch;
    if (x < 0 || x >= cols) return 1;
    const angle = Math.atan2(dot(v, up), dot(v, basis));
    const coverage = bilinear(x, angle * radius / pitch);
    // Remove mean absorption to preserve the original palette. Apply
    // the reciprocal sRGB power to the transmission multiplier.
    return Math.exp((density * length * diameter - coverage) / 2.4);
  };
}
function spread(field, mask, n) {
  let border = [];
  for (let i = 0; i < mask.length; i++)
    if (mask[i] && (!mask[i - 1] || !mask[i + 1] || !mask[i - n] || !mask[i + n])) border.push(i);
  for (let radius = 0; radius < cfg.guard && border.length; radius++) {
    const next = [];
    for (const i of border) {
      const push = j => {
        if (j < 0 || j >= mask.length || mask[j]) return;
        mask[j] = 1;
        for (let channel = 0; channel < 3; channel++) field[3 * j + channel] = field[3 * i + channel];
        next.push(j);
      };
      if (i % n) push(i - 1);
      if (i % n + 1 < n) push(i + 1);
      push(i - n);
      push(i + n);
    }
    border = next;
  }
}

const material = primitives => primitives[0].getMaterial().getBaseColorTexture();
const decode = primitives => PNG.sync.read(Buffer.from(material(primitives).getImage()));

export async function skinMaps(file) {
  const {surfaces, joint} = await groups(file);
  const maps = new Map();
  for (const [name, primitives] of surfaces) {
    const image = decode(primitives);
    const n = image.width;
    assert.equal(n, image.height);
    const face = name === "portrait";
    const region = face ? "cheek" : name.startsWith("palm") ? "her" : "his";
    const side = name.endsWith("-r") ? "r" : "l";
    const source = side === "l" ? image : decode(surfaces.get(name.replace(/-r$/, "-l")));
    const field = pigment(source, cfg[region]);
    assert(field.mean[1]>0,"empty pigment sample");
    const wrist = joint("hand_" + side);
    const axis = unit(diff(joint("lowerarm_" + side), wrist));
    const veil = region === "his" ? strands(wrist, joint("lowerarm_" + side), axis, side) : null;
    const delta = new Float32Array(3 * n * n), mask = new Uint8Array(n * n);
    raster(primitives, n, (u, v, p) => {
      const i = v * n + u;
      mask[i] = 1;
      const weight = face ? 1 - fade(cfg.skinTop, p[1]) * fade(cfg.skinStart, p[2]) :
                            fade(cfg.wrist, dot(diff(p, wrist), axis));
      if (!weight) return;
      const colour = variation(field, p);
      const coverage = veil ? veil(p) : 1;
      for (const c of channels) {
        const shift = field.mean[c] * cfg.bare[region][1] / field.mean[1] - cfg.bare[region][c];
        delta[i * 3 + c] =
            weight * (colour[c] * cfg.gain[region] + shift + (coverage - 1) * cfg.bare[region][c]);
      }
    });
    spread(delta, mask, n);
    for (let i = 0; i < mask.length; i++)
      if (mask[i]) {
        for (const c of channels) {
          const rgb = image.data[i * 4 + c] + delta[i * 3 + c];
          image.data[i * 4 + c] = Math.max(0, Math.min(255, Math.round(rgb)));
        }
      }
    maps.set(material(primitives).getName(), PNG.sync.write(image, {colorType: 2}));
  }
  assert.equal(maps.size, surfaces.size, "skin atlas count");
  return maps;
}
