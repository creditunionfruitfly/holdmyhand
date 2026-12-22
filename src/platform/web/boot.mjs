import { edition, stageFiles } from "./archive.mjs";
import { budget, run, view, strings, stage, pauseKey, review, game } from "./settings.mjs";

const $ = selector => document.querySelector(selector);
const canvas = $("#view");
const query = new URLSearchParams(location.search);
if (edition.version) query.delete("scene");
const smoke = navigator.webdriver && query.get("smoke") === "1";
const status = window.holdMyHand = { state: "loading", tick: 0, metres: 0 };
const seed = Number(query.get("seed") ?? run.seed);

function stop(message, error) {
  status.state = error ? "failed" : "unsupported";
  status.message = message;
  $("#loading").hidden=true;
  document.querySelector("#quay")?.remove();
  if (error) console.error(message);
  $("nav").hidden = $("#actions").hidden = true;
  $("main").hidden = false;
  $("h1").textContent = strings.title;
  $("p").textContent = message;
  if (status.journey && error && !$("#return-to-paris")) {
    const url=new URL(location.href);
    url.searchParams.delete("practice");
    url.searchParams.set("scene","play");
    const link=document.createElement("a");
    Object.assign(link,{id:"return-to-paris",href:url.href,textContent:strings.journey.back});
    $("p").after(link);
  }
}

function load(device) {
  return new Promise((resolve, reject) => {
    window.Module = {
      canvas, preinitializedWebGPUDevice: device,
      locateFile: path => new URL(path, import.meta.url).href,
      onRuntimeInitialized: () => resolve(window.Module),
      onAbort: reason => reject(new Error(String(reason)))
    };
    const script = document.createElement("script");
    script.src = new URL("holdmyhand.js", import.meta.url).href;
    script.onerror = () => reject(new Error(strings.runtime));
    document.head.append(script);
  });
}

async function boot() {
  if (!Number.isInteger(seed) || seed < 0 || seed > 0xffffffff) return stop(strings.seed);
  const touch = status.touch = navigator.maxTouchPoints>0 && matchMedia("(any-pointer: coarse)").matches;
  const landscape = touch && (await import("./touch.mjs")).landscape(status,strings);
  if (touch) await landscape();
  if (!navigator.gpu) return stop(strings.webgpu);
  let adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" });
  if (!adapter && touch) adapter = await navigator.gpu.requestAdapter();
  if (!adapter) return stop(strings.adapter);
  const { vendor, architecture, isFallbackAdapter } = adapter.info;
  const bc = adapter.features.has("texture-compression-bc");
  if (!bc && !touch) return stop(strings.bc);
  if (isFallbackAdapter && !smoke) return stop(strings.software);
  const timed = budget && query.get("timing") === "1";
  const features = bc ? ["texture-compression-bc"] : [];
  if (timed) {
    if (isFallbackAdapter !== false || !adapter.features.has("timestamp-query"))
      return stop("Timing requires a hardware adapter with timestamp-query.");
    features.push("timestamp-query");
  }
  const device = await adapter.requestDevice({ requiredFeatures: features });
  if (timed) window.hmhTiming = (await import("./timing.mjs")).attach(device, budget);
  device.lost.then(info => { if (info.reason !== "destroyed") stop(strings.lost + info.message, true); });
  device.addEventListener("uncapturederror", event => stop(event.error.message, true));
  const runtime = await load(device);
  status.maps=bc ? "bc7" : "rgba";
  runtime.expandMaps=!bc;
  // The timed gray-box CI route and explicit review scenes stay selectable.
  const finale = query.has("scene") ? query.get("scene")==="finale" : game.finale && !smoke;
  const polar = finale || (query.has("scene") ? query.get("scene")==="polar" : game.polar);
  const neva = polar || (query.has("scene") ? query.get("scene")==="neva" : game.neva);
  const australia = neva || (query.has("scene") ? query.get("scene")==="australia" : game.australia);
  const miami = australia || (query.has("scene") ? query.get("scene")==="miami" : game.miami);
  const tokyo = miami || (query.has("scene") ? query.get("scene")==="tokyo" : game.tokyo);
  const sahara = tokyo || (query.has("scene") ? query.get("scene")==="sahara" : game.sahara);
  const journey = sahara || (query.has("scene") ? query.get("scene")==="journey" : game.journey);
  const play = journey || (query.has("scene") ? query.get("scene")==="play" : game.enabled);
  if (play) Object.assign(status,{journey,sahara,tokyo,miami,australia,neva,polar,finale});
  // A loopback preview can decode local prints while opening the stage.
  // The regular site still waits for a gesture before fetching any audio.
  const bank=play && location.hostname==="127.0.0.1" && query.get("preload")==="audio"
    ? Promise.all([import("./bindings.mjs"),import("./sound.mjs")]).then(([prefs,sound])=>{
        const enabled=query.has("audio") ? query.get("audio")!=="0" : prefs.profile("local").values.sound!==false;
        if(enabled) return sound.prepareSound(journey,sahara,tokyo,miami,australia,neva,polar,finale);
      }).catch(()=>undefined) : undefined;
  const lookdev = play || (query.has("scene") ? query.get("scene") === "lookdev" : review.enabled);
  const paris = play || query.get("stage") === "paris";
  const files = ["her.rig", "runner.rig", "her.hair.bin", "visibility.pack", "hands.pack", ...(play ? [] : ["sway.pack"])]
    .map(name => "assets/character/" + name);
  // Exercise the native offscreen view and atlas on a WebGPU test adapter.
  const native = play && navigator.webdriver && query.get("hud")==="native";
  if (native) {
    runtime.FS.mkdirTree("/assets/ui");
    files.push("assets/ui/lettering.pack");
  }
  if (lookdev) {
    $("p").textContent = finale ? strings.tour.loading : polar ? strings.polar.loading : neva ? strings.neva.loading : australia ? strings.australia.loading : miami ? strings.miami.loading : tokyo ? strings.tokyo.loading : sahara ? strings.sahara.loading : journey ? strings.journey.loading : paris ? "Loading the riverside and performance…" : "Loading the performance…";
    runtime.FS.mkdirTree("/assets/character");
    if (paris) {
      runtime.FS.mkdirTree("/assets/stages");
      files.push("assets/stages/paris.pack", "assets/stages/paris-light.pack");
      if (journey) files.push("assets/stages/temple.pack", "assets/stages/temple-light.pack");
      if (tokyo) files.push("assets/stages/tokyo.pack", "assets/stages/tokyo-light.pack",
                            "assets/stages/scramble-red.rig", "assets/stages/scramble-gold.rig",
                            "assets/stages/scramble-light.pack");
      if (miami) files.push("assets/stages/miami.pack", "assets/stages/miami-light.pack", "assets/stages/miami-sky.pack");
      if (australia) files.push("assets/stages/australia.pack","assets/stages/australia-light.pack",
                               "assets/stages/australia-sky.pack","assets/stages/mob-east.rig","assets/stages/mob-west.rig");
      if (neva) files.push("assets/stages/neva.pack","assets/stages/neva-light.pack","assets/stages/neva-sky.pack");
      if (finale) files.push("assets/stages/flight-sky.pack","assets/stages/flight.pack","assets/stages/flight-light.pack");
      if (polar) files.push("assets/stages/polar.pack","assets/stages/polar-light.pack","assets/stages/polar-sky.pack");
      if (sahara) files.push("assets/stages/sahara.pack", "assets/stages/sahara-light.pack");
    }
    const bar=$("#loading");
    bar.hidden=false;
    bar.max=100;
    await stageFiles(runtime,files,(done,total)=>{
      const percent=Math.floor(100*done/total);
      if (bar.value!==percent) bar.value=percent;
    },touch);
  }
  const published = location.hostname === "creditunionfruitfly.github.io" && !edition.version;
  if (edition.version) Object.assign(status,edition);
  if (published) {
    const version = await (await fetch("./version.json", { cache:"no-store" })).json();
    status.commit = version.commit;
    status.channel = version.channel;
  }
  let quality, chosen;
  if (play) {
    quality = await import("./quality.mjs");
    const { profile } = await import("./bindings.mjs");
    chosen = quality.select(query,profile(status.channel ?? "local").values.quality,game.widths);
  }
  const adaptive = chosen === "auto";
  const tier = !play ? "cinematic" : adaptive ? "performance" : chosen;
  let ceiling = !play || adaptive ? view.width : game.widths[tier];
  const stride = game.strides[tier];
  const samples = game.samples[tier];
  if (play) Object.assign(status,{quality:chosen,samples,stride});
  function size() {
    const w = innerWidth || view.width, h = innerHeight || view.height;
    const max = device.limits.maxTextureDimension2D;
    const scale = Math.min(devicePixelRatio, Math.sqrt(view.width * view.height / (w * h)),max/Math.max(w,h));
    const [width,height] = play ? quality.dimensions(w,h,devicePixelRatio,max,view,ceiling)
      : [w,h].map(n=>Math.max(1,Math.round(n*scale)));
    if (play) Object.assign(status,{width,height});
    if (canvas.width !== width || canvas.height !== height) Object.assign(canvas, { width, height });
  }
  if (touch) await landscape();
  size();
  if (!lookdev) runtime.releasePacks=()=>{};
  if (runtime._startRun(canvas.width, canvas.height, seed, native ? 3 : play ? 2 : +lookdev, +paris, stride, samples, finale ? 10 : polar ? 7 : neva ? 6 : australia ? 5 : miami ? 4 : tokyo ? 3 : sahara ? 2 : +journey) < 0)
    throw new Error(runtime.UTF8ToString(runtime._runError()));
  status.capabilities = { adapter: runtime.UTF8ToString(runtime._gpuAdapter()),
    tracing: Boolean(runtime._gpuTracing()), vendor, architecture, isFallbackAdapter,
    features: [...device.features] };
  console.info("WebGPU " + JSON.stringify(status.capabilities));
  $("#stage").textContent = stage;
  let previous;
  function pause(paused) {
    if (status.state === "failed") return;
    status.state = paused ? "paused" : "running";
    previous = undefined;
    $("main").hidden = !paused;
    $("nav").hidden = paused;
    $("#actions").hidden = !paused;
    $("h1").textContent = strings.paused;
    $("p").textContent = strings.title;
    if (paused) $("#resume").focus();
  }
  $("#pause").onclick = () => pause(true);
  $("#resume").onclick = () => pause(false);
  const report = new URL("https://github.com/creditunionfruitfly/holdmyhand/issues/new?template=playtest.yml");
  if (published) {
    report.searchParams.set("title", `[Playtest ${status.commit.slice(0, 12)}] `);
  }
  $("#report").href = report.href;
  if (lookdev) {
    if (query.get("groom") !== "serial" && navigator.hardwareConcurrency > 1 && window.Worker) {
      try {
        const { prepare } = await import("./prepare.mjs");
        await prepare(runtime,stride,play && query.get("groom") !== "worker");
        if (runtime.parts) status.solverWorkers = runtime.parts;
      } catch (error) {
        console.warn("Using local groom processing", error);
      }
    }
    status.groom = runtime.send ? "worker" : "serial";
    runtime.consumePack("assets/character/her.hair.bin");
    $("#loading").hidden=true;
    status.stage = paris ? "paris" : "studio";
    if (play) {
      if(bank) {
        runtime.audioBank=await bank;
        status.soundReady=!!runtime.audioBank;
      }
      if (adaptive) {
        $("p").textContent = strings.renderer.loading;
        canvas.style.visibility = "hidden";
        const check = n=>{if (n<0) throw Error(runtime.UTF8ToString(runtime._runError()));};
        status.probe = await quality.calibrate(runtime,device,seed,canvas.width,canvas.height,run.hz,check);
        ceiling = quality.fit(status.probe,run.hz,view,game.widths,game.autoWidth);
        size();
        if (status.state==="failed") return;
      }
      const { compete } = await import("./play.mjs");
      return compete({ status, canvas, query, size, runtime, stop, seed });
    }
    const { inspect } = await import("./review.mjs");
    return inspect({ status, canvas, query, size, runtime, stop });
  }
  addEventListener("keydown", event => {
    if (!status.portrait && event.key === pauseKey && !event.repeat) pause(status.state !== "paused");
  });
  document.addEventListener("hmhportrait",()=>pause(true));
  const end = run.hz * run.autoplay_seconds;
  function frame(now) {
    if (status.state === "failed") return;
    if (status.state === "running") {
      size();
      const elapsed = (now - (previous ?? now)) / 1000;
      previous = now;
      const dt = smoke ? Math.min(elapsed, (end - status.tick) / run.hz) : elapsed;
      status.tick = runtime._drawRun(dt, canvas.width, canvas.height);
      if (status.tick < 0) return stop(runtime.UTF8ToString(runtime._runError()), true);
      status.metres = runtime._metres();
      $("output").textContent = Math.floor(status.metres) + " m";
      if (smoke && status.tick === end) {
        device.queue.onSubmittedWorkDone().then(() => {
          if (status.state === "running") status.state = "complete";
        });
        return;
      }
    }
    requestAnimationFrame(frame);
  }
  pause(!!status.portrait);
  requestAnimationFrame(frame);
}

boot().catch(error => stop(error.message, true));
