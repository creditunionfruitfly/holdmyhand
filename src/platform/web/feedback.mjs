import { openSound } from "./sound.mjs";
import { arrangement } from "./arrangement.mjs";
import { strings } from "./settings.mjs";

const {clock} = arrangement;
const {player: t} = strings;
const buses = ["music","voice","effects"];

export function feedback(root,prefs,query,runtime,status) {
  runtime.streamScore=status.touch || !!status.channel;
  const sound = root.querySelector("#audible");
  const controls = root.querySelector("#settings form");
  const mix = document.createElement("div");
  mix.id = "levels";
  controls.append(mix);
  const levels = {};
  for (const key of buses) {
    const stored = prefs.values[key];
    const label = document.createElement("label");
    label.innerHTML = `<span>${t[key]}</span><output for="${key}"></output>
      <input id="${key}" type="range" min="0" max="100" step="1">`;
    mix.append(label);
    const input = label.querySelector("input");
    const draw = () => {
      levels[key] = input.valueAsNumber/100;
      input.previousElementSibling.value = input.value+"%";
      input.setAttribute("aria-valuetext",input.previousElementSibling.value);
    };
    input.value = (typeof stored==="number" && stored>=0 && stored<=1 ? stored : 1)*100;
    draw();
    input.oninput = () => {
      draw();
      prefs.values[key] = levels[key];
      prefs.save();
      concert?.setLevel(key,levels[key]);
    };
  }
  sound.checked = query.has("audio") ? query.get("audio")!=="0" : prefs.values.sound!==false;
  sound.onchange = () => {
    prefs.values.sound = sound.checked;
    prefs.save();
    if (!sound.checked) stop();
  };

  let concert, opening, device, active = false, next = 0;
  status.audio = "off";
  function failed() {
    active = false;
    concert?.close().catch(()=>{});
    opening = concert = undefined;
    status.audio = "unavailable";
    sound.nextElementSibling.textContent = t.retry;
  }
  function start() {
    stop();
    if (!sound.checked) return;
    active = true;
    sound.nextElementSibling.textContent = t.sound;
    status.audio = "loading";
    // The start gesture unlocks the context. Never hold up a frame
    // waiting for audio or re-open a stopped run when decoding finishes.
    opening ??= openSound(runtime,status.journey,status.sahara,status.tokyo,status.miami,status.australia,status.neva,status.polar,status.finale);
    const ready=concert ? concert.resume() : opening;
    ready.then(value=>{
      concert = value;
      if (!active) return;
      for (const key of buses) value.setLevel(key,levels[key]);
      status.audio = "enabled";
    }).catch(()=>{
      opening = undefined;
      if (active) failed();
    });
  }
  function silence() {
    try { device?.reset?.()?.catch(()=>{}); } catch { /* disconnected */ }
    device = undefined;
    next = 0;
  }
  function stop() {
    active = false;
    concert?.stop();
    silence();
    status.audio = "off";
  }
  function motors(pad,time,{low,high}) {
    const actuator = pad?.vibrationActuator;
    if (!actuator?.playEffect || !(low || high)) {
      if (device) silence();
      return;
    }
    if (time<next) return;
    device = actuator;
    next = time+clock.interval;
    try {
      actuator.playEffect("dual-rumble",{duration:clock.lookahead,startDelay:0,
        strongMagnitude:low,weakMagnitude:high}).catch(()=>{});
    } catch { /* browsers can expose an unsupported actuator */ }
  }
  function update(pad,time,strength) {
    runtime._parisMix(strength);
    const mix = runtime.mix;
    motors(pad,time,mix);
    if (status.audio!=="enabled") return;
    try {
      concert.live(mix);
    } catch { failed(); }
  }
  addEventListener("pagehide",stop);
  return {start,stop,update};
}
