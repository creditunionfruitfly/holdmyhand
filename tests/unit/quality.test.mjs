import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { dimensions, fit, select } from "../../src/platform/web/quality.mjs";

const read = name => JSON.parse(readFileSync("data/"+name+".json"));
const { view } = read("stages");
const { hz } = read("run");
const { widths:{_source,...widths} } = read("presets");
const pixels = view.width*view.height;

test("use channel preference unless a valid explicit mode is present",()=>{
  const pick = (v,saved) => select(new URLSearchParams({quality:v}),saved,widths);
  assert.equal(pick("performance","high"),"performance");
  assert.equal(pick("auto","cinematic"),"auto");
  assert.equal(pick("bad","balanced"),"balanced");
  assert.equal(pick("__proto__","constructor"),"auto");
});

test("fit the actual frame budget, never a vendor name or CPU count",()=>{
  const choose = (cpu,queue)=>fit({cpu,queue,pixels},hz,view,widths);
  // M5, 3b65a62 with the moving startup probe.
  assert.equal(choose(6.3,19.6),widths.performance);
  assert.equal(choose(0,1000/hz),widths.balanced);
  assert.equal(choose(1,1),widths.cinematic);
  assert.equal(choose(1,0),widths.performance);
  assert.equal(choose(1000/hz,1),widths.performance);
  let last = widths.performance;
  for (let ms=1000/hz; ms>0; ms-=.25) {
    const cap = choose(0,ms);
    assert(cap>=last && cap<=widths.cinematic);
    last = cap;
  }
});

test("area scaling keeps aspect and respects the real texture limit and display density",()=>{
  for (const [x,y,scale,max] of [[3024,1964,2,8192],[320,640,1,8192],[1920,1080,2,512]]) {
    for (const cap of Object.values(widths)) {
      const [w,h] = dimensions(x,y,scale,max,view,cap);
      assert(w<=x*scale && h<=y*scale && Math.max(w,h)<=max);
      assert(Math.abs(w*y-h*x)<=(x+y)/2);
      assert((w-.5)*(h-.5)<=cap*cap*view.height/view.width);
    }
  }
});

test("automatic samples a finer grid and Smooth keeps the light mode’s resolution",()=>{
  const p=read("presets");
  assert(widths.performance<p.autoWidth && p.autoWidth<widths.balanced);
  assert.equal(fit({cpu:6.3,queue:19.6,pixels},hz,view,widths,p.autoWidth),p.autoWidth);
  assert.equal(fit({cpu:1,queue:1,pixels},hz,view,widths,p.autoWidth),widths.cinematic);
  assert.equal(widths.smooth,widths.performance);
  assert.equal(p.movingGuides.smooth,p.movingGuides.performance);
  assert.equal(p.Smooth.scene_samples,p.Cinematic.scene_samples);
  assert(p.Smooth.scene_samples>p.Performance.scene_samples);
});
