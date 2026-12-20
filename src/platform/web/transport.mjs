import { strings, review, run, stage } from "./settings.mjs";
import { arrangement } from "./arrangement.mjs";

const w = strings.player;
const icon = paths => `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${paths}"/></svg>`;
const glyphs = {
  start: icon("M6 4L19 12L6 20Z"),
  hold: icon("M8 5V19M16 5V19"),
  replay: icon("M4 11A8 8 0 1 1 7 18M4 5V11H10"),
  tune: icon("M3 7H7M11 7H21M3 17H13M17 17H21M11 7a2 2 0 1 1-4 0a2 2 0 1 1 4 0M17 17a2 2 0 1 1-4 0a2 2 0 1 1 4 0"),
  mute: icon("M3 9H7L12 5V19L7 15H3ZM16 10L21 15M16 15L21 10"),
  sound: icon("M3 9H7L12 5V19L7 15H3ZM16 9Q19 12 16 15M19 6Q25 12 19 18"),
  hide: icon("M4 9V4H9M15 4H20V9M20 15V20H15M9 20H4V15")
};
const cues = Object.values(review.cues);
const last = review.frames - 1;
const percent = t => (t / last * 100) + "%";
const counter = t => (t / run.hz).toFixed(2).padStart(5,"0") + "s";

export function controls(canvas, query, scene, { state, seek, toggle, audio }) {
  const paris = scene === "paris";
  const css = document.createElement("link");
  css.rel = "stylesheet";
  css.href = new URL("./transport.css",import.meta.url);
  document.head.append(css);
  const player = document.createElement("div");
  player.id = "performance";
  player.hidden = query.get("clean") === "1";
  player.innerHTML = `
    <header>
      <div class="title"><i>${w.brand}</i><b>${w.edition} <em> / </em> ${paris ? stage : w.studio}</b></div>
      <button id="listen"${paris ? "" : " hidden"}></button>
      <button id="settings" aria-label="${w.title}" aria-controls="mixer" aria-expanded="false" title="${w.title}">${glyphs.tune}</button>
    </header>
    <aside id="mixer" aria-label="${w.title}" hidden></aside>
    <div id="message" role="status" hidden></div>
    <footer>
      <button id="transport"></button>
      <time></time>
      <div id="strip"><input type="range" id="timeline" aria-label="${w.frames}" min="0" max="${last}"></div>
      <select id="moment" aria-label="${w.mark}"></select>
      <button id="clean" title="${w.hide} (H)" aria-label="${w.hide}">${glyphs.hide}</button>
    </footer>`;
  document.body.append(player);
  const $ = selector => player.querySelector(selector);
  const gear = $("#settings"), panel = $("#mixer"), note = $("#message"), play = $("#transport");
  const moment = $("#moment"), listen = $("#listen"), line = $("#timeline");
  const dismiss = () => {
    gear.setAttribute("aria-expanded","false");
    panel.hidden = true;
  };
  function hide() {
    dismiss();
    player.hidden = !player.hidden;
    if (!player.hidden) display.update(state());
    canvas.title = player.hidden && !query.has("clean") ? w.clean : "";
  }
  gear.onclick = () => {
    panel.hidden = !panel.hidden;
    gear.setAttribute("aria-expanded",String(!panel.hidden));
  };
  canvas.onclick = () => panel.hidden ? hide() : dismiss();
  $("#clean").onclick = hide;
  play.onclick = toggle;
  listen.onclick = audio;
  player.addEventListener("click", e => {
    if (e.target instanceof Element && e.detail) e.target.closest("button")?.blur();
  });
  function options(field, labels, change) {
    for (const label of labels) field.add(new Option(label));
    field.onchange = () => { change(field.selectedIndex); field.blur(); };
    return field;
  }
  function choose(title, labels, change) {
    const row = document.createElement("label");
    row.textContent = title;
    panel.append(row);
    return options(row.appendChild(document.createElement("select")), labels, change);
  }
  const camera = choose(w.camera,w.angles,n => seek(state().t,n));
  const hand = choose(w.hand,w.sides,n => seek(state().t,undefined,undefined,!!n));
  const light = paris ? null : choose(w.light,w.lights,n => seek(state().t,undefined,n));
  let music;
  const tempo = paris && choose(w.tempo,arrangement.score.tiers.map(t => t.bpm+" BPM"),n => music?.tempo(n));
  const faders = new Map();
  if (paris) {
    tempo.selectedIndex = arrangement.active;
    for (const name of ["music","effects","voice"]) {
      const row = document.createElement("label");
      row.innerHTML = w[name] + '<input type="range" min="0" max="1" step="0.01" value="1">';
      panel.append(row);
      const fader = row.querySelector("input");
      fader.oninput = () => music?.setLevel(name,fader.valueAsNumber);
      faders.set(name,fader);
    }
  }
  panel.appendChild(document.createElement("small")).textContent = w.keys;
  options(moment,w.moments,n => seek(cues[n]));
  for (const tick of cues.slice(1)) {
    const point = $("#strip").appendChild(document.createElement("span"));
    point.style.left = percent(tick);
  }
  line.oninput = () => seek(line.valueAsNumber);
  line.onchange = () => line.blur();
  function button(el, label, path, text) {
    if (el.title === label) return;
    el.title = label;
    el.setAttribute("aria-label",label);
    el.innerHTML = path + (text ? "<span>"+label+"</span>" : "");
  }
  let previous;
  const display = {
    hide, dismiss,
    mix(concert) {
      music = concert;
      if (!music) return;
      music.tempo(tempo.selectedIndex);
      for (const [name,fader] of faders) music.setLevel(name,fader.valueAsNumber);
    },
    error() { note.textContent = w.retry; note.hidden = false; },
    update({t, view, light: illumination, right, playing, busy, sound}) {
      if (busy || sound) note.hidden = true;
      if (player.hidden) { previous = undefined; return; }
      const update = [Math.round(t),view,illumination,right,playing,busy,sound];
      if (previous && update.every((value,i) => value === previous[i])) return;
      previous = update;
      listen.disabled = busy;
      listen.setAttribute("aria-pressed",String(sound));
      button(listen, busy ? w.load : sound ? w.on : w.sound, sound ? glyphs.sound : glyphs.mute, true);
      button(play, playing ? w.pause : t >= last ? w.replay : w.play,
        playing ? glyphs.hold : t >= last ? glyphs.replay : glyphs.start);
      camera.selectedIndex = view;
      hand.selectedIndex = +right;
      if (light) light.selectedIndex = illumination;
      moment.selectedIndex = cues.findLastIndex(f => f <= t);
      const frame = Math.round(t);
      $("time").textContent = counter(frame);
      line.valueAsNumber = frame;
      line.setAttribute("aria-valuetext",w.place + " " + frame);
      line.style.setProperty("--progress",percent(frame));
    }
  };
  return display;
}
