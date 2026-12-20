import { run, review } from "./settings.mjs";

const views = ["eyes", "front", "side", "rear", "face", "grip", "palm", "angle"];
const lights = ["soft", "low", "edge"];

export function inspect({ status, canvas, query, size, runtime, stop }) {
  const last = review.frames - 1;
  const number = Number(query.get("frame"));
  let t = Number.isFinite(number) ? Math.max(0, Math.min(last, number)) : 0;
  let view = Math.max(0, views.indexOf(query.get("view")));
  let light = Math.max(0, lights.indexOf(query.get("light")));
  let right = query.get("hand") === "right";
  let playing = !query.has("frame"), previous, cut = true, dirty = true;
  let remaining = 0;
  status.scene = "lookdev";
  status.frames = review.frames;
  document.querySelector("main").hidden = true;
  canvas.setAttribute("aria-label", "Her in motion");
  function seek(frame, next = view, illumination = light, hand = right) {
    playing = false;
    t = Math.max(0, Math.min(last, frame));
    view = next;
    light = illumination;
    right = hand;
    cut = dirty = true;
  }
  addEventListener("resize", () => { dirty = true; });
  addEventListener("keydown", event => {
    if (event.key === " ") {
      if (t >= last) seek(0);
      playing = !playing;
      previous = undefined;
    }
    if (event.key === "ArrowLeft") seek(Math.round(t) - 1);
    if (event.key === "ArrowRight") seek(Math.round(t) + 1);
    if (event.key === "Home") seek(0);
    if (event.key === "m") seek(t, view, light, !right);
    if (event.key === "l") seek(t, view, (light + 1) % lights.length);
    if (/^[1-8]$/.test(event.key)) seek(t, Number(event.key) - 1);
    const cue = Object.values(review.cues)[Number(event.key.slice(1)) - 1];
    if (/^F[1-8]$/.test(event.key) && cue !== undefined) { event.preventDefault(); seek(cue); }
  });
  function render(now) {
    if (status.state === "failed") return;
    if (playing) {
      t = Math.min(last, t + Math.min((now - (previous ?? now)) / 1000, run.max_frame_seconds) * run.hz);
      previous = now;
      dirty = true;
      if (t === last) playing = false;
    }
    if (dirty || remaining > 0) {
      if (dirty) remaining = runtime._samplesPerStill();
      size();
      if (runtime._showTake(t, canvas.width, canvas.height, view, light, +right, +cut) < 0)
        return stop(runtime.UTF8ToString(runtime._runError()), true);
      Object.assign(status, { tick: t, view: views[view], light: lights[light], hand: right ? "right" : "left",
        grip: [runtime._gripX(), runtime._gripY()], state: playing ? "running" : t >= last ? "complete" : "paused" });
      status.settled = --remaining === 0;
      dirty = cut = false;
    }
    requestAnimationFrame(render);
  }
  requestAnimationFrame(render);
}
