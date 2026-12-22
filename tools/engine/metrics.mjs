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

// Beyond the opening ramp, integrate at constant distance per course frame.
// This is the same inversion used in tools/configure.mjs, including the ramp.
const {join,finish}=read("world");
const {takeSpeed,cadence,rampSteps}=read("performance").course;
const {chunk_m}=read("stages");
const {hz}=read("run");
const at=chunk=>hz*(chunk*chunk_m/takeSpeed+rampSteps/(2*cadence));
const lock=join.map(n=>n*chunk_m);
const flight=read("flight");
const regions = {
  play: {stage:"paris",route:"Paris",smoke:read("run").paris.smoke},
  journey: {stage:"temple",route:"Journey",smoke:read("world").smoke,join:lock,finish:finish*chunk_m},
  sahara: {...read("sahara"),stage:"sahara",route:"Sahara"},
  tokyo: {...read("tokyo"),stage:"tokyo",route:"Tokyo"},
  miami: {...read("miami"),stage:"miami",route:"Miami Beach"},
  australia: {...read("australia"),stage:"australia",route:"Australia"},
  neva: {...read("neva"),stage:"neva",route:"St. Petersburg"},
  polar: {...read("polar"),stage:"polar",route:"Antarctica"},
  finale: {...flight,stage:"return",hazards:"flight",route:"Home",finish:flight.home[1]}
};
const order=Object.keys(regions);

export function routeInfo(scene) {
  const stages=order.slice(0,Math.max(0,order.indexOf(scene))+1);
  const {stage,route,smoke}=regions[stages.at(-1)];
  const hazards=read("hazards");
  const crossings=stages.slice(1).reduce((sum,key)=>sum+hazards[regions[key].hazards??regions[key].stage].crossings.length,
    hazards.placements.length);
  return {polar:stages.includes("polar"),neva:stages.includes("neva"),australia:stages.includes("australia"),miami:stages.includes("miami"),tokyo:stages.includes("tokyo"),
    desert:stages.includes("sahara"),journey:stages.includes("journey"),
    stage,route,smoke,crossings,number:stages.length+Number(scene==="finale")};
}

export function crossing(frames,report,scene="journey",transition=regions[scene].join) {
  const [start,end]=transition;
  const entry=at(start/chunk_m), leave=at(end/chunk_m);
  // Include both straddling intervals. A pause just as the new set
  // becomes visible should never disappear at a sample boundary.
  const i=frames.findIndex(r=>r.tick>=entry);
  const j=frames.findIndex(r=>r.tick>=leave);
  assert(i>0 && j>i && j<frames.length-1,"Incomplete transition");
  const span=frames.slice(i-1,j+1);
  const limit=budget.longMultiple*report.data.delivery[0];
  const intervals=span.slice(1).map((s,k)=>s.ms-span[k].ms);
  const stats=summarize(span,scene);
  const long=intervals.filter(t=>t>limit).length;
  return {start,end,limit,worst:Math.max(...intervals),
    ...stats,long,perMinute:long*60000/stats.elapsed};
}

// Give the last stretch before each handoff to the incoming dissolve.
export function district(frames,scene="tokyo",through=false) {
  const region=regions[scene],next=regions[order[order.indexOf(scene)+1]];
  return section(frames,scene,region.join[1],through?next.join[0]:region.finish,through);
}

export function finale(frames,through=false) {
  const {action,finish}=regions.neva;
  return section(frames,"neva",action.streak,finish,through);
}

export function passage(frames,through=false) {
  const {sections,finish}=regions.polar;
  return {cave:section(frames,"polar",sections[1],sections[4],true),
          calving:section(frames,"polar",sections[5],finish,through)};
}

// Attribute each sample to the leg the player can see. A single
// destination has two dives and three distinct handoffs to measure.
export function descent(frames,report) {
  const {join,collar,shield,home}=flight;
  return {
    leap:crossing(frames,report,"finale"),
    dive:section(frames,"finale",join[1],collar[0],true),
    sleeve:crossing(frames,report,"finale",collar),
    station:section(frames,"finale",collar[1],shield[0],true),
    heat:crossing(frames,report,"finale",shield),
    encore:section(frames,"finale",shield[1],home[0],true),
    landing:section(frames,"finale",home[0],home[1],false)
  };
}

function section(frames,scene,start,end,through) {
  const entry=at(start/chunk_m), i=frames.findIndex(r=>r.tick>=entry);
  const j=through?frames.findIndex(r=>r.tick>=at(end/chunk_m)):frames.length;
  assert(i>0 && j>i && frames[j-1].tick>=at((end-chunk_m)/chunk_m),"Incomplete city");
  return {start,end,...summarize(frames.slice(i,j),scene)};
}

export function summarize(frames,scene="lookdev") {
  assert(frames.length >= 2,"Need two or more frames");
  const end=Object.hasOwn(regions,scene) && regions[scene].finish;
  const maximum=end?Math.ceil(at(end/chunk_m)):last;
  const intervals = [];
  for (const [i,s] of frames.entries()) {
    assert(s.cpu.length === cpuPasses.length && s.passes.length === webPasses.length && s.gpu > 0);
    assert(s.tick > 0 && Number.isFinite(s.ms) && s.tick <= maximum, "Invalid frame");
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

export function windowsResult(output,quality,scene="play") {
  const {route,smoke,crossings}=routeInfo(scene);
  const adapter = output.match(/^D3D12 adapter=(.+) tracing=false/m)?.[1];
  const name = hardware({adapter,isFallbackAdapter:false}); // D3D12 skips software devices.
  let viewport;
  if(quality){
    const match=output.match(new RegExp("^"+RegExp.escape(route)+" window=(\\d+)x(\\d+)$","m"));
    const {hearts}=read("run").paris;
    assert(match && output.includes(route+" complete ticks="+smoke.ticks+" passed="+crossings+
      " hearts="+hearts+" score="+smoke.score+" hand="),"Missing "+route+" finish");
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
  if(quality) assert.equal(frames.length,smoke.ticks,"Incomplete "+route+" profile");
  return {adapter:name,...viewport,frames};
}

export function markdown(entry) {
  const {date,commit,build,adapter,machine,width,height,hand,audio,report:r} = entry;
  const gpu = r.data.gpu[1] <= budget.gpu95 && r.data.gpu[2] < budget.gpu99;
  const overview = r.within ? "GPU and submission passed." : gpu ? "Only GPU passed." :
    r.data.submit[1] <= budget.submission95 ? "Only submission passed." : "GPU and submission missed their budgets.";
  const view = build==="windows" ? "Direct3D 12, serialized" : "WebGPU, asynchronous";
  const scene = order.includes(entry.scene) ? "live run" : "scripted take";
  const mode = audio ? "sound enabled" : "silent playback";
  const row = ([label,values]) => "| "+label+" | "+values.map(n=>n.toFixed(2)).join(" | ")+" |";
  return [
    "## "+(entry.landing?"Home in Paris":entry.freeze?"Antarctica":entry.quay?"St. Petersburg":entry.squall?"Australia":entry.breaker?"Miami Beach":entry.canyon?"Tokyo":entry.dial?"Sahara":entry.sweep?"Journey":"Paris")+" · "+date+" · "+hand+" hand",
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
    ...[entry.sweep,entry.dial,entry.canyon,entry.breaker,entry.squall,entry.quay,entry.freeze,entry.leap,entry.sleeve,entry.heat].filter(Boolean).flatMap(sweep=>[
      "From "+sweep.start+" to "+sweep.end+" m the transition ran at "+sweep.fps.toFixed(1)+
      " fps. The worst interval was "+sweep.worst.toFixed(2)+" ms. "+
      sweep.long+" exceeded twice the full run median ("+sweep.limit.toFixed(2)+" ms).",
      "",
      "| Transition in ms | p50 | p95 | p99 |",
      "| --- | ---: | ---: | ---: |",
      ...Object.entries(sweep.data).map(row),
      ""
    ]),
    ...[["Electric Rain","Tokyo",entry.district],["Riptide Radio","Miami Beach",entry.beach],
        ["Ember Creek","Australia",entry.creek],["White Night","St. Petersburg",entry.pier],
        ["Asteroid and hinge","Neva finale",entry.impact],["Blue Passage","Antarctica",entry.shelf],
      ["Skylights","Ice cave",entry.cave],["Calving","Last fracture",entry.calving],
      ["Open the Air","Skydive",entry.dive],["A Choir of Windows","Station",entry.station],
      ["All the Way Home","Second dive",entry.encore],["Touchdown","Paris",entry.landing]]
      .flatMap(([name,place,area])=>area ? [
        name+" from "+area.start+" to "+area.end+" m averaged "+
          area.fps.toFixed(1)+" fps with "+area.long+" long intervals.",
        "",
        "| "+place+" in ms | p50 | p95 | p99 |",
        "| --- | ---: | ---: | ---: |",
        ...Object.entries(area.data).map(row),""
      ] : []),
    ...(r.data.worker ? ["The worker builds the groom in parallel. The locks row measures main-thread dispatch and final wait. The worker interval overlaps body deformation.", ""] : []),
    "The intervals measure calls to draw the moving picture. GPU passes may overlap. " +
      "Static light probes load from the bake. The run has no live probe solves.",
    "",""
  ].join("\n");
}
