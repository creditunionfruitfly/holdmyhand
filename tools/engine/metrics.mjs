import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

export const read = name => JSON.parse(readFileSync("data/"+name+".json"));
const budget = read("performance-budget");
const { cpuPasses, webPasses } = budget;
const last = read("performance").frames-1;
export function hardware(info) {
  const name = info?.adapter?.trim();
  assert(info?.isFallbackAdapter === false && name &&
    !/software|swiftshader|llvmpipe|lavapipe|\bwarp\b|basic render/i.test(name),
    "Hardware timing needs an identifiable physical GPU");
  return name;
}

// Nearest rank, in milliseconds. Never add overlapping GPU intervals.
export function percentiles(values) {
  assert(values.length && values.every(n => Number.isFinite(n) && n >= 0), "Invalid samples");
  const sorted = values.toSorted((a,b) => a-b);
  return [50,95,99].map(p => sorted[Math.ceil(p*sorted.length/100)-1]);
}

export function summarize(frames) {
  assert(frames.length >= 2,"Need two or more frames");
  const intervals = [];
  for (const [i,s] of frames.entries()) {
    assert(s.cpu.length === cpuPasses.length && s.passes.length === webPasses.length && s.gpu > 0);
    assert(s.tick > 0 && Number.isFinite(s.ms) && s.tick <= last, "Invalid frame");
    if (i===0) continue;
    assert(s.ms > frames[i-1].ms && s.tick >= frames[i-1].tick, "Frame order");
    intervals.push(s.ms-frames[i-1].ms);
  }
  const delivery = percentiles(intervals);
  const long = intervals.filter(n => n > budget.longMultiple * delivery[0]).length;
  const elapsed = frames.at(-1).ms-frames[0].ms;
  const series = callback => percentiles(frames.map(callback));
  const data = {delivery, gpu:series(s=>s.gpu), cpu:series(s=>s.cpu.reduce((a,b)=>a+b))};
  for (const [i,label] of ["light","scene","resolve"].entries())
    data[label] = series(s=>s.passes[i]);
  for (const [i,label] of cpuPasses.entries()) data[label] = series(s=>s.cpu[i]);
  const concurrent = frames.flatMap(s => s.worker === undefined ? [] : [s.worker]);
  if (concurrent.length) data.worker = percentiles(concurrent);
  const within = data.gpu[1] <= budget.gpu95 && data.gpu[2] < budget.gpu99 && data.submit[1] <= budget.submission95;
  return {count:frames.length, long, perMinute:long*60000/elapsed,
    fps:intervals.length*1000/elapsed, elapsed, within, data};
}

export function windowsResult(output,quality) {
  const adapter = output.match(/^D3D12 adapter=(.+) tracing=false/m)?.[1];
  const name = hardware({adapter,isFallbackAdapter:false}); // D3D12 skips software devices.
  let viewport;
  if(quality){
    const match=output.match(/^Paris window=(\d+)x(\d+)$/m);
    const {hearts,smoke}=read("run").paris;
    const crossings=read("hazards").placements.length;
    assert(match && output.includes("Paris complete ticks="+smoke.ticks+" passed="+crossings+
      " hearts="+hearts+" score="+smoke.score+" hand="),"Missing Paris finish");
    const w=Number(match[1]),h=Number(match[2]);
    const side=read("presets").widths[quality];
    assert(w>0 && h>0 && side>0);
    const view=read("stages").view;
    const scale=Math.min(1,Math.sqrt(side*side*view.height/(view.width*w*h)));
    viewport={width:Math.round(w*scale),height:Math.round(h*scale)};
  } else assert(output.includes("Performance complete"), "Missing final pose");
  const frames = output.split(/\r?\n/).filter(line=>line.startsWith("FRAME ")).map(line=>{
    const [tick,ms,gpu,light,scene,resolve,videoBytes,...cpu] = line.slice(6).split(" ").map(Number);
    return {tick,ms,gpu,passes:[light,scene,resolve],videoBytes,cpu};
  });
  if(quality) assert.equal(frames.length,read("run").paris.smoke.ticks,"Incomplete Paris profile");
  return {adapter:name,...viewport,frames};
}

export function markdown(entry) {
  const {date,commit,build,adapter,machine,width,height,hand,audio,report:r} = entry;
  const gpu = r.data.gpu[1] <= budget.gpu95 && r.data.gpu[2] < budget.gpu99;
  const overview = r.within ? "GPU and submission passed." : gpu ? "Only GPU passed." :
    r.data.submit[1] <= budget.submission95 ? "Only submission passed." : "GPU and submission missed their budgets.";
  const view = build==="windows" ? "Direct3D 12, serialized" : "WebGPU, asynchronous";
  const scene = entry.scene==="play" ? "live run" : "scripted take";
  const mode = audio ? "sound enabled" : "silent playback";
  const row = ([label,values]) => "| "+label+" | "+values.map(n=>n.toFixed(2)).join(" | ")+" |";
  return [
    "## Paris · "+date+" · "+hand+" hand",
    "",
    [commit,view,adapter,machine,width+"×"+height,scene,entry.quality??"cinematic",mode].join(" · "),
    "",
    r.count+" frames at "+r.fps.toFixed(1)+" fps on average. "+
      r.long+" long interval"+(r.long===1?"":"s")+" ("+r.perMinute.toFixed(1)+" per minute). "+overview,
    "",
    "| Elapsed time in ms | p50 | p95 | p99 |",
    "| --- | ---: | ---: | ---: |",
    ...Object.entries(r.data).map(row),
    "",
    ...(r.data.worker ? ["The worker builds the groom in parallel. The locks row measures main-thread dispatch and final wait. The worker interval overlaps body deformation.", ""] : []),
    "The intervals measure calls to draw the moving picture. GPU passes may overlap. " +
      "Static Paris light probes load from the bake. The run has no live probe solves.",
    "",""
  ].join("\n");
}
