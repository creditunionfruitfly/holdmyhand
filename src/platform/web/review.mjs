import { controls } from "./transport.mjs";
import { openSound } from "./sound.mjs";
import { strings, run, review } from "./settings.mjs";

const views = ["eyes", "front", "side", "rear", "face", "grip", "palm", "angle"];
const lights = ["soft", "low", "edge"];

export function inspect({ status, canvas, query, size, runtime, stop }) {
  const last = review.frames - 1;
  const number = Number(query.get("frame"));
  let t = Number.isFinite(number) ? Math.max(0, Math.min(last, number)) : 0;
  let view = Math.max(0, views.indexOf(query.get("view")));
  let light = Math.max(0, lights.indexOf(query.get("light")));
  let right = query.get("hand") === "right";
  let playing = !query.has("frame") && !matchMedia("(prefers-reduced-motion: reduce)").matches, previous, cut = true, dirty = true;
  let remaining = 0, concert, busy = false;
  const state = () => ({t, view, light, right, playing, busy, sound:!!concert});
  status.scene = "lookdev";
  status.frames = review.frames;
  document.querySelector("main").hidden = true;
  canvas.setAttribute("aria-label", strings.player.film);
  function toggle() {
    if (busy) return;
    if (t >= last) seek(0);
    if (playing) concert?.stop();
    else concert?.play(t,right);
    playing = !playing;
    previous = undefined;
    dirty = true;
  }
  async function audio() {
    if (busy || status.stage !== "paris") return;
    if (concert) {
      panel.mix(null);
      concert.close();
      concert = previous = undefined;
    } else {
      const start = t;
      seek(t);
      busy = true;
      panel.update(state());
      try {
        concert = await openSound(runtime);
        panel.mix(concert);
      } catch {
        panel.error();
      }
      busy = false;
      if (concert && t === start && !document.hidden) toggle();
    }
    dirty = true;
  }
  const panel = controls(canvas,query,status.stage,{state,seek,toggle,audio});
  document.addEventListener("visibilitychange", () => {
    if (document.hidden && playing) toggle();
  });
  addEventListener("pagehide", () => concert?.stop());
  function seek(frame, next = view, illumination = light, hand = right) {
    concert?.stop();
    playing = false;
    t = Math.max(0, Math.min(last, frame));
    view = next;
    light = illumination;
    right = hand;
    cut = dirty = true;
  }
  addEventListener("resize", () => { dirty = true; });
  addEventListener("keydown", event => {
    if (event.ctrlKey || event.metaKey || event.altKey) return;
    if (event.key === "Escape") return panel.dismiss();
    if (event.key === "h") return panel.hide();
    if (event.target.matches?.("select,input")) return;
    if (event.key === " " && !event.target.matches?.("button")) {
      event.preventDefault();
      if (!event.repeat) toggle();
    }
    if (event.key === "a" && !event.repeat) audio();
    if (event.key === "ArrowLeft") seek(Math.round(t) - 1);
    if (event.key === "ArrowRight") seek(Math.round(t) + 1);
    if (event.key === "Home") seek(0);
    if (event.key === "m") seek(t, view, light, !right);
    if (event.key === "l") seek(t, view, (light + 1) % lights.length);
    if (/^[1-8]$/.test(event.key)) seek(t, Number(event.key) - 1);
    const cue = Object.values(review.cues)[Number(event.key.slice(1)) - 1];
    if (/^F[1-8]$/.test(event.key) && cue !== undefined) { event.preventDefault(); seek(cue); }
  });
  async function render(now) {
    if (status.state === "failed") {
      concert?.close();
      document.querySelector("#performance").hidden = true;
      return;
    }
    if (playing) {
      const elapsed = Math.min((now - (previous ?? now)) / 1000, run.max_frame_seconds);
      t = Math.min(last, concert?.position() ?? t + elapsed * run.hz);
      previous = now;
      dirty = true;
      if (t === last) { playing = false; concert?.stop(); }
    }
    if (dirty || remaining > 0) {
      if (dirty) remaining = runtime._samplesPerStill();
      size();
      window.hmhTiming?.begin(t, playing);
      const discontinuity = cut;
      dirty = cut = false;
      runtime.pending = null;
      try {
        if (runtime._queueTake(t, canvas.width, canvas.height, view, light, +right,
                               +discontinuity, +!!runtime.send) < 0)
          throw Error(runtime.UTF8ToString(runtime._runError()));
        const worker = runtime.pending ? await runtime.pending : undefined;
        if (runtime._showTake(0) < 0) throw Error(runtime.UTF8ToString(runtime._runError()));
        window.hmhTiming?.end(runtime.cpuTimes, worker);
      } catch (error) {
        return stop(error.message, true);
      }
      // An input or resize can arrive during delivery. Finish the submitted
      // sample, then honor the newer request without publishing stale controls.
      if (status.state === "failed") return;
      if (dirty) {
        status.settled = false;
        requestAnimationFrame(render);
        return;
      }
      Object.assign(status, { tick: t, view: views[view], light: lights[light], hand: right ? "right" : "left",
        grip: [runtime._gripX(), runtime._gripY()], state: playing ? "running" : t >= last ? "complete" : "paused" });
      status.settled = --remaining === 0;
      status.audio = busy ? "loading" : concert ? "enabled" : "off";
      panel.update(state());
    }
    requestAnimationFrame(render);
  }
  requestAnimationFrame(render);
}
