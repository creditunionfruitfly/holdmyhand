import { test } from "node:test";
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

test("the host and shader use identical material codes and measured positive widths", t => {
  const folder = mkdtempSync(join(tmpdir(), "hmh-shading-"));
  t.after(() => rmSync(folder, { recursive: true }));
  execFileSync(process.execPath, ["tools/configure.mjs", folder]);
  const cpp = readFileSync(join(folder, "programs.hpp"), "utf8");
  const slang = readFileSync(join(folder, "portrait.slang"), "utf8");
  const { programs, finish, plates } = JSON.parse(readFileSync("data/portrait.json", "utf8"));
  assert.equal(programs[0], "ordinary");
  assert.deepEqual(/Program \{ ([a-z, ]+) \}/.exec(cpp)[1].split(", "), programs);
  for (const [index, name] of programs.entries())
    assert(slang.includes(`uint SURFACE_${name} = ${index};`));
  for (const [key, value] of Object.entries(finish)) {
    if (key === "_source") continue;
    if (!Array.isArray(value)) assert(value > 0, key);
    else if (["sampleX", "sampleY", "creaseCentre", "creaseWidth", "creaseTint"].includes(key)) {
      assert.equal(value.length, 4, key);
      assert(slang.includes(`float4 ${key} = float4(${value.join(", ")});`));
    } else assert.equal(value.length, 3, key);
  }
  for (const [i, centre] of finish.creaseCentre.entries()) {
    const width = finish.creaseWidth[i], tint = finish.creaseTint[i];
    assert(width > 0 && Math.abs(centre) + width/2 < finish.creaseRange);
    assert(tint > 0 && tint < 1);
    if (i) assert(finish.creaseCentre[i-1] < centre);
  }
  for (const weights of [plates.herFolds, plates.hisFolds]) {
    assert.equal(weights.length, 3);
    assert(weights.every(v => v > 0 && v <= 1));
  }
});


test("rotated coverage preserves flat colour without ringing or directional bias", () => {
  const { finish: { sampleUnit, sampleX, sampleY, phaseCubic, historyScale } } =
    JSON.parse(readFileSync("data/portrait.json", "utf8"));
  const samples = sampleX.map((x,i) => [x*sampleUnit, sampleY[i]*sampleUnit]);
  assert.equal(samples.length, 4);
  for (const axis of [0, 1]) {
    const offsets = samples.map(s => s[axis]).sort((a,b) => a-b);
    assert.deepEqual(offsets, offsets.map((_, i) => (i+.5)/samples.length-.5));
  }
  const mean = fn => samples.reduce((total,[x,y]) => total + fn(x,y), 0) / samples.length;
  assert.equal(mean((x,y) => x*y), 0);
  assert(phaseCubic >= 0 && phaseCubic <= 1 && historyScale > 0 && historyScale <= 1);
  const weight = t => t + phaseCubic * (t*t*(3-2*t)-t);
  // Every phase must interpolate two adjacent samples. Reversing the
  // displacement exchanges the weights, including at cell boundaries.
  const p = (j, x) => {
    const v = j-x, a = Math.floor(v), t = weight(v-a);
    assert(t >= 0 && t <= 1 && a >= -1 && a <= 0);
    return a+t+x;
  };
  for (let j=-4; j<=4; ++j) for (let i=-4; i<=4; ++i) {
    const f = i/8, g = j/8;
    const result = mean((x,y) => p(f,x) + 2*p(g,y));
    assert.equal(result + mean((x,y) => p(-f,x) + 2*p(-g,y)), 0);
    for (const [x,y] of samples) {
      const a = p(f,x)-x, b = p(g,y)-y;
      assert.equal((1-a)*(1-b)+a*(1-b)+(1-a)*b+a*b,1);
    }
  }
});


test("filtered hair preserves uniform masks and uses every subsample at most once", () => {
  const mask = (opacity, roll) => {
    const score = opacity.map((a,k) => a+.5-(((4+roll-k)&3)+.5)/4);
    const count = Math.round(opacity.reduce((sum,v) => sum+v,0));
    return score.reduce((bits,v,k) => {
      const ahead = score.filter((s,i) => s>v || (s===v && i<k)).length;
      return bits | (ahead<count ? 1<<k : 0);
    }, 0);
  };
  for (let roll=0; roll<4; ++roll) {
    for (const [count,base] of [0,1,9,13,15].entries()) {
      const bits = ((base<<roll)|(base>>(4-roll)))&15;
      assert.equal(mask(Array(4).fill(count/4),roll),bits);
    }
    // A resolved edge must keep each fully covered sample irrespective of roll.
    for (let bits=0; bits<16; ++bits)
      assert.equal(mask([0,1,2,3].map(k => (bits>>k)&1),roll),bits);
    // All four positions have exactly the same score.
    const tie = [0,1,2,3].map(k => (((4+roll-k)&3)+.5)/4);
    assert.equal(mask(tie,roll),3);
  }
});

test("single-sample fibre phases stratify coverage and settle without screen-space noise", () => {
  const { finish:{sampleUnit,sampleX} } = JSON.parse(readFileSync("data/portrait.json"));
  const phases = sampleX.map((_,j)=>(j*2+1)*sampleUnit);
  for (const jitter of [-.5,-sampleUnit,0,sampleUnit,.5]) {
    const thresholds = phases.map(x=>x+jitter-Math.floor(x+jitter));
    assert.equal(new Set(thresholds).size,phases.length);
    for (let i=0; i<=255; ++i) {
      const alpha = i/255;
      const actual = thresholds.filter(x=>alpha>x).length / phases.length;
      assert(Math.abs(actual-alpha) <= (jitter ? 1 : .5)/phases.length);
      if (!i || i===255) assert.equal(actual,alpha);
    }
  }
});

test("the quadratic edge filter has constant spread at every subpixel phase", () => {
  for (let j=-64; j<=64; ++j) {
    const t=j/128;
    const [a,b,c]=[.5*(.5-t)**2,.75-t*t,.5*(.5+t)**2];
    assert(a>=0 && b>=0 && c>=0);
    assert.equal(a+b+c,1);
    assert.equal(c-a,t);
    assert.equal(a+c-t*t,.25);
  }
});

test("the quay print preserves grey and keeps the exposure ramp monotone", () => {
  const { grade: g } = JSON.parse(readFileSync("data/daylight.json", "utf8"));
  for (const channel of ["Red", "Green", "Blue"]) {
    for (const basis of ["input", "output"]) {
      const row = g[basis+channel];
      // The fitted matrices in the file are given to eight decimal places.
      assert(Math.abs(row[0] + row[1] + row[2] - 1) < 2e-8);
      if (basis === "input") assert(row.every(x => x >= 0));
    }
  }
  assert([g.printChroma,g.neutralShare].every(x => x >= 0 && x <= 1));
  const [a,b] = g.curveTop, [d,f,k] = g.curveBase;
  assert([a,b,d,f,k].every(x => x > 0));
  // The highest term of the derivative numerator is the only difference.
  assert(b*f >= a*k);
  const [start, end] = g.shoulderRange;
  assert(start >= 0 && end > start);
  const mix = (a,b,t) => a + (b-a)*t;
  function grey(x) {
    const t = Math.sqrt(x), p = t*x;
    const n = Math.min(1,p*(a+t*b)/(1+d*t+p*(f+t*k)));
    const u = Math.min(1,Math.max(0,(x-start)/(end-start)));
    const mapped = mix(n, x/(1+x), g.neutralShare);
    // Scalar shoulderGain from RaySynapse display.slang on a neutral input.
    return mix(mapped,x*(x+.15)/(x*x+.7*x+.25),u*u*(3-2*u));
  }
  let previous = grey(0);
  assert.equal(previous,0);
  // Sweep positive finite half floats as used for the HDR target.
  for (let i=1;i<0x7c00;++i) {
    const e = i >> 10, m = (i & 1023)/1024;
    const x = e ? (1+m)*2**(e-15) : m*2**-14;
    const y = grey(x);
    assert(previous <= y && y <= 1, `reversed tone at ${x}`);
    previous = y;
  }
});


test("unresolved Seine waves broaden the lobe continuously through Nyquist", () => {
  const { surface: s } = JSON.parse(readFileSync("data/daylight.json", "utf8"));
  const { set } = JSON.parse(readFileSync("data/paris.json", "utf8"));
  const { quay: q } = JSON.parse(readFileSync("data/gi.json", "utf8"));
  const { chunk_m } = JSON.parse(readFileSync("data/stages.json", "utf8"));
  assert.equal(q.riverClearance, chunk_m);
  assert(q.water[0] > set.bank && q.water[0] < set.bank + set.riverWidth);
  assert(q.water[1] > set.water && q.water[2] < set.bridgeCentre - set.bridgeDeck / 2);
  const wake = Math.floor(Math.log2(set.bargeBeam * s.rippleScale));
  assert(wake > 0 && s.rippleDetail > 0);
  const amplitudes = [];
  for (let j=-wake; j<Math.ceil(s.rippleDetail); j++) {
    const a = s.rippleSlope * s.rippleFalloff**Math.max(0,j) / Math.SQRT2;
    amplitudes.push(a, a);
  }
  let previous = s.waterRough;
  for (const a of amplitudes) assert(a > 0 && a < 1);
  // One continuous roll-off. Sample once per angular degree of phase.
  for (let i=0; i<=180; ++i) {
    const u = Math.max(0, i/90-1), t = u*u*(3-2*u);
    let v = 0;
    for (const a of amplitudes) {
      const x = a*a*t*t;
      const variance = x/(1+Math.sqrt(1-x));
      assert(Math.abs(variance - (1-Math.sqrt(1-x))) < Number.EPSILON);
      v += variance;
    }
    const rough = Math.sqrt(Math.sqrt(s.waterRough**4 + v/2));
    assert(rough >= previous && rough < 1);
    if (i <= 90) assert.equal(rough,s.waterRough);
    previous = rough;
  }
  assert(previous > s.waterRough);
});


test("the portrait return matches the warm panel and preserves the iris gradient", () => {
  const { surface: { panel, panelWidth, silk, panelPower } } = JSON.parse(readFileSync("data/daylight.json"));
  const { finish: { irisNeutral, irisGain } } = JSON.parse(readFileSync("data/portrait.json"));
  const { sampler: { red, green, blue } } = JSON.parse(readFileSync("data/gi.json"));
  const area = p => p.reduce((a, x) => a + x*x,(panelWidth/2)**2);
  const card = [-panel[0], -panel[1], silk[2]];
  const gain = area(card)/area(panel);
  assert(card[1]<0 && card[2]>0 && gain>0 && gain<1);
  assert(Math.abs(panelPower*gain/area(card) - panelPower/area(panel)) < 1e-12);
  const y = rgb => red*rgb[0] + green*rgb[1] + blue*rgb[2];
  assert(irisNeutral>0 && irisNeutral<1 && irisGain>0);
  for (let j=0; j<8; ++j) {
    const rgb = [0,1,2].map(k => (j>>k)&1);
    const grey = y(rgb);
    const out = rgb.map(x => ((1-irisNeutral)*x+irisNeutral*grey)*irisGain);
    assert(Math.abs(y(out) - grey*irisGain) < 1e-12);
    assert.equal(Math.sign(out[2]-out[0]), Math.sign(rgb[2]-rgb[0]));
  }
});

test("the Paris turns cover equal time and bound the axial history correction", () => {
  const { finish: { absoluteDepth, relativeDepth, axialGain, historyScale, velocityWeight } } =
    JSON.parse(readFileSync("data/portrait.json"));
  const { markers, frames } = JSON.parse(readFileSync("data/performance.json"));
  const left = JSON.parse(readFileSync("data/temporal.json"));
  const { right } = left;
  for (const key of ["preroll", "first", "last"])
    assert.equal(left[key]-markers.shock, right[key]-markers.exhilaration);
  assert(left.preroll >= 0 && right.last < frames);
  assert(right.regions.teeth && right.regions.grip);
  const { view: { width, height } } = JSON.parse(readFileSync("data/stages.json"));
  for (const { regions } of [left, right]) {
    for (const name of Object.keys(regions).filter(name => name !== "_source")) {
      const [x,y,w,h] = regions[name];
      assert([x,y,w,h].every(n => Number.isInteger(n) && n > 0));
      assert(x+w <= width && y+h <= height);
    }
  }
  assert(absoluteDepth > 0 && relativeDepth > 0 && relativeDepth < 1);
  assert(historyScale > 0 && historyScale <= 1 && velocityWeight > 0);
  // A Catmull–Rom axis has total outer magnitude t(1-t)/2 and inner
  // weight 1+t(1-t)/2. Both peak halfway between adjacent pixels.
  // Even with all depth taps valid, the four outer differences must
  // contribute less than one full unit of local contrast before clipping.
  const peak = .5*.5/2;
  assert(axialGain > 0 && 2*peak*(1+peak)*axialGain < 1);
});
