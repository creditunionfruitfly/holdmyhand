// Cap scene area at the chosen 16:9-equivalent pixel budget. The DOM
// stays at native resolution. The same aspect is used to calculate FOV.
export function dimensions(w,h,ratio,limit,view,width) {
  const scale = Math.min(ratio, Math.sqrt(width*width*view.height/(view.width*w*h)),limit/Math.max(w,h));
  return [w,h].map(n=>Math.max(1,Math.round(n*scale)));
}

export function select(query,saved,profiles) {
  const valid = x=>x==="auto" || Object.hasOwn(profiles,x);
  const requested = query.get("quality");
  return valid(requested) ? requested : valid(saved) ? saved : "auto";
}

// Measure a moving pair with the actual skin, worker, GI and resolve.
// Use a full temporal period, warming for its first half. Synchronously
// waiting is confined to the opaque loader and never enters the game loop.
export async function calibrate(runtime,device,seed,w,h,hz,check) {
  const frames = runtime._samplesPerStill();
  const cpu = [],gpu = [];
  check(runtime._parisStart(seed,0,+!!runtime.capture,0));
  for (let i=0;i<frames;++i) {
    const start=performance.now();
    runtime.pending=null;
    check(runtime._parisStep(i===0?0:1/hz,0,0,w,h,0,+(i===0),+!!runtime.send,0));
    if (runtime.pending) await runtime.pending;
    check(runtime._showTake(0));
    const submitted=performance.now();
    await device.queue.onSubmittedWorkDone();
    if (i>=frames/2) {
      cpu.push(submitted-start);
      gpu.push(performance.now()-submitted);
    }
  }
  const median = a=>a.sort((x,y)=>x-y)[Math.floor(a.length/2)];
  return {cpu:median(cpu),queue:median(gpu),pixels:w*h};
}

export function fit(probe,hz,view,widths,minimum=widths.performance) {
  // Reserve the measured CPU cost. Project the remaining queue time
  // against pixel area. Never resize or flush the queue mid-stride.
  const {cpu,queue,pixels} = probe;
  const floor = minimum;
  if (!(cpu>=0 && queue>0 && pixels>0 && cpu<1000/hz)) return floor;
  const capacity = pixels*(1000/hz-cpu)/queue;
  return Math.max(floor,...Object.values(widths)
    .filter(width=>width*width*view.height/view.width<=capacity));
}

export function chooser(root,status,t,prefs) {
  const control = root.querySelector("#renderer");
  const label = root.querySelector("#resolution");
  for (const option of Object.keys(t.names)) {
    if (option!=="_source") control.add(new Option(t.names[option],option));
  }
  control.value = status.quality;
  control.onchange = () => {
    const url = new URL(location.href);
    if (control.value === status.quality) return;
    prefs.values.quality = control.value;
    prefs.save();
    url.searchParams.set("quality",control.value);
    location.replace(url);
  };
  return () => {
    label.textContent = status.width+" × "+status.height;
  };
}
