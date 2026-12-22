import { test } from "node:test";
import assert from "node:assert/strict";
import { routeInfo, hardware, percentiles, summarize, crossing, district, finale, passage, descent, markdown, windowsResult, read } from "../../tools/engine/metrics.mjs";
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

test("Journey measures the intervals straddling both sides of the sweep",()=>{
  const {smoke,join,finish}=read("world"),{chunk_m}=read("stages");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  const {hz,paris}=read("run");
  const {placements,temple}=read("hazards");
  const count=placements.length+temple.crossings.length;
  const header="D3D12 adapter=Test device tracing=false\r\nJourney window=1280x720\r\n";
  const finishLine="\nJourney complete ticks="+smoke.ticks+" passed="+count+" hearts="+paris.hearts+
    " score="+smoke.score+" hand=left";
  const at=n=>hz*(n*chunk_m/takeSpeed+rampSteps/(2*cadence));
  const last=at(finish);
  let ms=0;
  const samples=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=(i+1)*last/smoke.ticks;
    const gap=join.some(n=>at(n)>i*last/smoke.ticks && at(n)<=tick);
    ms+=1000/hz*(gap?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const run=header+samples.join("\n")+finishLine;
  assert.throws(()=>windowsResult(run,"performance"),/finish/);
  const {frames}=windowsResult(run,"performance","journey");
  assert.throws(()=>summarize(frames),/Invalid frame/);
  const report=summarize(frames,"journey");
  const sweep=crossing(frames,report);
  assert.equal(sweep.long,2);
  assert(sweep.worst>sweep.limit && sweep.count<report.count);
  assert.throws(()=>crossing(frames.slice(0,sweep.count),report),/Incomplete/);
  assert.match(markdown({scene:"journey",report,sweep}),/Transition in ms/);
});

test("a late frame at the dial does not disappear into the earlier crossing",()=>{
  const {smoke,join,finish}=read("sahara");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  const {hz,paris}=read("run"),{placements,temple,sahara}=read("hazards");
  const gates=placements.length+temple.crossings.length+sahara.crossings.length;
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(finish)/smoke.ticks;
  let ms=0;
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=(i+1)*step;
    const slow=join.some(m=>at(m)>i*step && at(m)<=tick);
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const head="D3D12 adapter=Test device tracing=false\r\nSahara window=1280x720\r\n";
  const text=head+rows.join("\n")+"\nSahara complete ticks="+smoke.ticks+" passed="+gates+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=right";
  assert.throws(()=>windowsResult(text,"balanced","journey"),/finish/);
  const {frames}=windowsResult(text,"balanced","sahara");
  assert.throws(()=>summarize(frames,"journey"),/Invalid frame/);
  const report=summarize(frames,"sahara");
  const sweep=crossing(frames,report),dial=crossing(frames,report,"sahara");
  assert.equal(sweep.long,0);
  assert.equal(dial.long,2);
  assert.deepEqual([dial.start,dial.end],join);
  const doc=markdown({scene:"sahara",report,sweep,dial});
  assert.equal(doc.match(/Transition in ms/g).length,2);
});

test("the canyon and final district are timed at course positions on a four-stage run",()=>{
  const {smoke,join,finish}=read("tokyo");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  const {hz,paris}=read("run"),{placements,temple,sahara,tokyo}=read("hazards");
  const gates=placements.length+temple.crossings.length+sahara.crossings.length+tokyo.crossings.length;
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(finish)/smoke.ticks;
  let ms=0;
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=(i+1)*step;
    const slow=join.some(m=>at(m)>i*step && at(m)<=tick);
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const header="D3D12 adapter=Test device tracing=false\r\nTokyo window=1280x720\r\n";
  const log=header+rows.join("\n")+"\nTokyo complete ticks="+smoke.ticks+" passed="+gates+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=left";
  assert.throws(()=>windowsResult(log,"balanced","sahara"),/finish/);
  const {frames}=windowsResult(log,"balanced","tokyo");
  assert.throws(()=>summarize(frames,"sahara"),/Invalid frame/);
  const report=summarize(frames,"tokyo"),canyon=crossing(frames,report,"tokyo");
  const region=district(frames);
  assert.equal(crossing(frames,report,"sahara").long,0);
  assert.equal(canyon.long,2);
  assert.deepEqual([canyon.start,canyon.end],join);
  assert.equal(region.long,0);
  assert.equal(region.count,frames.filter(f=>f.tick>=at(join[1])).length);
  assert.throws(()=>district(frames.slice(0,-region.count)),/Incomplete city/);
  assert.match(markdown({scene:"tokyo",report,canyon,district:region}),/Tokyo in ms/);
});

test("a Miami finish isolates Tokyo, the breaker dissolve and the promenade",()=>{
  const {smoke,stage,crossings,route}=routeInfo("miami");
  const {finish,join}=read("miami");
  const {hz,paris}=read("run"),{takeSpeed,rampSteps,cadence}=read("performance").course;
  assert.equal(stage,"miami");
  assert.equal(crossings,routeInfo("tokyo").crossings+read("hazards").miami.crossings.length);
  let ms=0;
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(finish)/smoke.ticks;
  const header="D3D12 adapter=Test device tracing=false\nMiami Beach window=1280x720\n";
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=step*(i+1);
    const slow=join.some(m=>i*step<at(m) && tick>=at(m)) || i===smoke.ticks-1;
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const log=header+rows.join("\n")+"\n"+route+" complete ticks="+smoke.ticks+" passed="+crossings+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=left";
  const {frames}=windowsResult(log,"balanced","miami");
  assert.throws(()=>summarize(frames,"tokyo"),/Invalid frame/);
  const report=summarize(frames,"miami");
  const breaker=crossing(frames,report,"miami");
  const city=district(frames,"tokyo",true),beach=district(frames,"miami");
  assert.equal(city.end,join[0]);
  assert.equal(beach.start,join[1]);
  assert.deepEqual([city.long,breaker.long,beach.long],[0,2,1]);
  const doc=markdown({scene:stage,report,breaker,district:city,beach});
  assert.match(doc,/Tokyo in ms/);
  assert.match(doc,/Miami Beach in ms/);
  assert.throws(()=>district(frames.slice(0,-beach.count),"miami"),/Incomplete city/);
});

test("Australia times both ends of the dust front separately from the two roads",()=>{
  const scene="australia";
  const {number,smoke,crossings,route,stage}=routeInfo(scene);
  const {join,finish}=read(scene), {hz,paris}=read("run");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  assert.equal(number,routeInfo("miami").number+1);
  assert.equal(crossings,routeInfo("miami").crossings+read("hazards").australia.crossings.length);
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(finish)/smoke.ticks;
  let ms=0;
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=step*(i+1);
    const slow=join.some(m=>i*step<at(m) && tick>=at(m)) || i===smoke.ticks-1;
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const header="D3D12 adapter=Test device tracing=false\nAustralia window=1280x720\n";
  const log=header+rows.join("\n")+"\n"+route+" complete ticks="+smoke.ticks+" passed="+crossings+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=right";
  const {frames}=windowsResult(log,"balanced",stage);
  assert.throws(()=>summarize(frames,"miami"),/Invalid frame/);
  const report=summarize(frames,stage),squall=crossing(frames,report,stage);
  const beach=district(frames,"miami",true),creek=district(frames,stage);
  assert.equal(beach.end,join[0]);
  assert.equal(creek.start,join[1]);
  assert.deepEqual([beach.long,squall.long,creek.long],[0,2,1]);
  const doc=markdown({scene,report,beach,squall,creek});
  assert.match(doc,/## Australia/);
  assert.match(doc,/Australia in ms/);
  assert.match(doc,/Ember Creek/);
  assert.throws(()=>district(frames.slice(0,-creek.count),stage),/Incomplete city/);
});

test("White Night times the dissolve, the full quay and the closing wave independently",()=>{
  const scene="neva";
  const {number,smoke,crossings,route,stage}=routeInfo(scene);
  const {join,finish,action}=read(scene), {hz,paris}=read("run");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  assert.equal(number,routeInfo("australia").number+1);
  assert.equal(crossings,routeInfo("australia").crossings+read("hazards").neva.crossings.length);
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(finish)/smoke.ticks;
  let ms=0;
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=step*(i+1);
    const slow=[...join,action.impact,action.crest].some(m=>i*step<at(m) && tick>=at(m));
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const header="D3D12 adapter=Test device tracing=false\nSt. Petersburg window=1280x720\n";
  const log=header+rows.join("\n")+"\n"+route+" complete ticks="+smoke.ticks+" passed="+crossings+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=left";
  const {frames}=windowsResult(log,"balanced",stage);
  assert.throws(()=>windowsResult(log.replace("St.","StX"),"balanced",stage));
  const report=summarize(frames,stage),quay=crossing(frames,report,stage);
  const creek=district(frames,"australia",true),pier=district(frames,stage),impact=finale(frames);
  assert.deepEqual([creek.end,pier.start,impact.start,impact.end],[...join,action.streak,finish]);
  assert.deepEqual([creek.long,quay.long,pier.long,impact.long],[0,2,2,2]);
  const doc=markdown({scene,report,creek,quay,pier,impact});
  assert(doc.includes("## St. Petersburg") && doc.includes("White Night") && doc.includes("Neva finale"));
  assert.throws(()=>finale(frames.slice(0,-impact.count)),/Incomplete city/);
});

test("Blue Passage separates the frost line, cave and calving from the Neva finale",()=>{
  const scene="polar";
  const {number,smoke,crossings,route,stage}=routeInfo(scene);
  const {join,finish,sections}=read(scene), {hz,paris}=read("run");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  assert.equal(number,routeInfo("neva").number+1);
  assert.equal(crossings,routeInfo("neva").crossings+read("hazards").polar.crossings.length);
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(finish)/smoke.ticks;
  let ms=0;
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=step*(i+1);
    const slow=[...join,sections[2],sections[3],sections[6]].some(m=>i*step<at(m) && tick>=at(m));
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const header="D3D12 adapter=Test device tracing=false\nAntarctica window=1280x720\n";
  const log=header+rows.join("\n")+"\n"+route+" complete ticks="+smoke.ticks+" passed="+crossings+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=left";
  const {frames}=windowsResult(log,"balanced",stage);
  assert.throws(()=>windowsResult(log.replace("Antarctica","Neva"),"balanced",stage));
  const report=summarize(frames,stage),freeze=crossing(frames,report,stage);
  const pier=district(frames,"neva",true),shelf=district(frames,stage),impact=finale(frames,true);
  const {cave,calving}=passage(frames);
  assert.deepEqual([pier.end,shelf.start,cave.start,cave.end,calving.start,calving.end],
    [...join,sections[1],sections[4],sections[5],finish]);
  assert.equal(impact.end,join[0]);
  assert.deepEqual([impact.long,pier.long,freeze.long,shelf.long,cave.long,calving.long],[0,0,2,3,2,1]);
  const doc=markdown({scene,report,pier,impact,freeze,shelf,cave,calving});
  assert(doc.includes("## Antarctica") && doc.includes("Blue Passage") && doc.includes("Calving"));
  assert.throws(()=>passage(frames.slice(0,-calving.count)),/Incomplete city/);
});

test("the station, two dives and Paris stay separate in a Home timing log",()=>{
  const scene="finale";
  const {number,smoke,crossings,route,stage}=routeInfo(scene);
  const {join,collar,shield,home,counts,acting}=read("flight");
  const {hz,paris}=read("run");
  const {takeSpeed,rampSteps,cadence}=read("performance").course;
  assert.equal(number,routeInfo("polar").number+2);
  assert.equal(crossings,routeInfo("polar").crossings+counts.reduce((n,k)=>n+k,0));
  assert.equal(stage,"return");
  const at=m=>hz*(m/takeSpeed+rampSteps/(2*cadence));
  const step=at(home[1])/smoke.ticks;
  let ms=0;
  const rows=Array.from({length:smoke.ticks},(_,i)=>{
    const tick=step*(i+1);
    const slow=[...join,...collar,...shield,acting.plant].some(m=>i*step<at(m) && tick>=at(m));
    ms+=1000/hz*(slow?budget.longMultiple+1:1);
    return "FRAME "+tick+" "+ms+" 15 1 10 4 1024 "+budget.cpuPasses.map(()=>1).join(" ");
  });
  const header="D3D12 adapter=Test device tracing=false\nHome window=1280x720\n";
  const log=header+rows.join("\n")+"\n"+route+" complete ticks="+smoke.ticks+" passed="+crossings+
    " hearts="+paris.hearts+" score="+smoke.score+" hand=left";
  const {frames}=windowsResult(log,"balanced",scene);
  const report=summarize(frames,scene);
  const flight=descent(frames,report);
  const {leap,dive,sleeve,station,heat,encore,landing}=flight;
  assert.deepEqual([leap.long,dive.long,sleeve.long,station.long,heat.long,encore.long,landing.long],
    [2,0,2,0,2,0,1]);
  const {calving}=passage(frames,true);
  assert.equal(calving.end,leap.start);
  assert.equal(district(frames,"polar",true).long,0);
  assert.equal(landing.end,home[1]);
  assert.throws(()=>descent(frames.slice(0,-landing.count),report),/Incomplete city/);
  const text=markdown({scene,report,...flight});
  assert(text.includes("Home in Paris") && text.includes("A Choir of Windows") && text.includes("Touchdown"));
});
