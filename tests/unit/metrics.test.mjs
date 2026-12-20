import { test } from "node:test";
import assert from "node:assert/strict";
import { hardware, percentiles, summarize, markdown, windowsResult, read } from "../../tools/engine/metrics.mjs";
const budget = read("performance-budget");

test("timing refuses unverified or fallback adapters", () => {
  for (const adapter of ["","WARP","Microsoft Basic Render Driver","WebGPU SwiftShader","llvmpipe"])
    assert.throws(()=>hardware({adapter,isFallbackAdapter:false}));
  for (const isFallbackAdapter of [undefined,true])
    assert.throws(()=>hardware({adapter:"WebGPU",isFallbackAdapter}));
});

test("rank, long intervals and measured GPU span", () => {
  assert.throws(()=>percentiles([NaN]));
  assert.deepEqual(percentiles([50,20,30,10,40]),[30,50,50]);
  const frames = [0,10,20,40,50,71].map((ms,i)=>({
    tick:i+1, ms, cpu:budget.cpuPasses.map(()=>1), passes:[1,12,11],gpu:budget.gpu95
  }));
  const report = summarize(frames);
  assert(report.within);
  assert.equal(report.long,1);
  assert.equal(report.elapsed,71);
  assert.equal(report.perMinute,60000/71);
  assert(!("worker" in report.data));
  frames[0].worker=budget.gpu99;
  const overlap = summarize(frames);
  assert.deepEqual(overlap.data.worker,Array(3).fill(budget.gpu99));
  assert.deepEqual(overlap.data.cpu,report.data.cpu);
  assert.match(markdown({report:overlap,build:"web"}),/parallel/);
  frames.at(-1).gpu=budget.gpu99;
  assert(!summarize(frames).within);
  assert.match(markdown({report:summarize(frames)}),/Only submission passed/);
  frames[1].ms=0;
  assert.throws(()=>summarize(frames),/order/);
});

test("native record and guard against incomplete probes", () => {
  const line = "D3D12 adapter=Physical test tracing=false\n";
  const csv = budget.cpuPasses.map(()=>1).join(" ");
  const frames = [1,2,3].map(t=>"FRAME "+t+" "+t+" 15 1 10 4 1024 "+csv).join("\n");
  assert.throws(()=>windowsResult(line+frames),/final pose/);
  const run = windowsResult(line+"Performance complete hand=left frames=956\n"+frames);
  assert.equal(run.adapter,"Physical test");
  const report=summarize(run.frames);
  assert.deepEqual(report.data.scene,[10,10,10]);
  assert.match(markdown({report,build:"windows"}),/serialized/);
  run.frames[1].cpu.pop();
  assert.throws(()=>summarize(run.frames));
});

test("the native live route includes every fixed step and its actual scene dimensions",()=>{
  const {smoke,hearts}=read("run").paris;
  const crossings=read("hazards").placements.length;
  const header="D3D12 adapter=Physical test tracing=false\r\nParis window=1280x720\r\n";
  const rows=Array.from({length:smoke.ticks},(_,i)=>"FRAME "+(i+1)+" "+(i+1)+" 15 1 10 4 1024 "+
    budget.cpuPasses.map(()=>1).join(" ")).join("\n");
  const finish="\nParis complete ticks="+smoke.ticks+" passed="+crossings+" hearts="+hearts+" score="+smoke.score+" hand=left";
  assert.throws(()=>windowsResult(header+rows,"performance"),/finish/);
  assert.throws(()=>windowsResult(header+finish,"performance"),/Incomplete/);
  const run=windowsResult(header+rows+finish,"performance");
  assert.equal(run.width,read("presets").widths.performance);
  assert.equal(run.height,run.width*read("stages").view.height/read("stages").view.width);
  assert.equal(summarize(run.frames).count,smoke.ticks);
});
