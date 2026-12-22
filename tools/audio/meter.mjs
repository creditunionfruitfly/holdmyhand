import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

export const audio = JSON.parse(readFileSync("data/audio.json"));

// Both backends consume exactly the same PCM. Accept just the canonical
// RIFF layout printed by this session so a bad offset cannot move a loop.
export function pcm(bytes, channels = 2) {
  const stride = channels * audio.bits / 8;
  assert(bytes.length > 44);
  assert.equal(bytes.toString("ascii", 0, 4), "RIFF");
  assert.equal(bytes.readUInt32LE(4), bytes.length - 8);
  assert.equal(bytes.toString("ascii", 8, 16), "WAVEfmt ");
  assert.equal(bytes.readUInt32LE(16), 16);
  assert.equal(bytes.readUInt16LE(20), 1);
  assert.equal(bytes.readUInt16LE(22), channels);
  assert.equal(bytes.readUInt32LE(24), audio.rate);
  assert.equal(bytes.readUInt32LE(28), audio.rate * stride);
  assert.equal(bytes.readUInt16LE(32), stride);
  assert.equal(bytes.readUInt16LE(34), audio.bits);
  assert.equal(bytes.toString("ascii", 36, 40), "data");
  assert.equal(bytes.readUInt32LE(40), bytes.length - 44);
  assert.equal((bytes.length - 44) % stride, 0);
  const frames = (bytes.length - 44) / stride;
  const fullScale = 2 ** (audio.bits - 1);
  return Array.from({length:channels}, (_, ch) => {
    const v = new Float64Array(frames);
    for (let i = 0; i < frames; ++i)
      v[i] = bytes.readInt16LE(44 + stride * i + ch * audio.bits / 8) / fullScale;
    return v;
  });
}

function filter(input, [b0,b1,b2,a1,a2]) {
  const data = new Float64Array(input.length);
  let m1 = 0, m2 = 0;
  for (let i = 0; i < input.length; ++i) {
    const x = input[i], y = x * b0 + m1;
    m1 = b1 * x - a1 * y + m2;
    m2 = b2 * x - a2 * y;
    data[i] = y;
  }
  return data;
}

// ITU-R BS.1770, Annex 1. Unity channel weights for mono and stereo.
// Discard a partial final block. Pad a short isolated cue to one block.
export function measure(channels) {
  const { rate, meter: m } = audio;
  const count = channels[0].length;
  const size = Math.round(m.block * rate), hop = Math.round(size * (1 - m.overlap));
  const energy = new Float64Array(Math.max(size, count) + 1);
  let peak = 0, seam = 0;
  for (const samples of channels) {
    assert(samples.length === count && count > 0);
    seam = Math.max(seam, Math.abs(samples.at(-1) - samples[0]));
    const padded = new Float64Array(energy.length - 1);
    padded.set(samples);
    const signal = filter(filter(padded, m.pre), m.rlb);
    for (let i = 0; i < signal.length; ++i) {
      energy[i+1] += signal[i] * signal[i];
      peak = Math.max(peak, Math.abs(padded[i]));
    }
  }
  for (let i = 1; i < energy.length; ++i) energy[i] += energy[i-1];
  const loudness = power => m.reference + 10 * Math.log10(power);
  function gated(threshold) {
    let sum = 0, included = 0;
    for (let end = size; end < energy.length; end += hop) {
      const power = (energy[end] - energy[end-size]) / size;
      if (loudness(power) > threshold) { sum += power; ++included; }
    }
    return included ? loudness(sum/included) : -Infinity;
  }
  const lufs = gated(Math.max(m.absolute, gated(m.absolute) + m.relative));
  return {frames:count, lufs, peak:20*Math.log10(peak), seam:20*Math.log10(seam)};
}
