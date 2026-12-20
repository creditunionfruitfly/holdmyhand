import { game, strings, run } from "./settings.mjs";

const { player: brand, quay: t } = strings;
const button = (name,id,shortcut) =>
  `<button type="button" id="${id}"><span>${name}</span><kbd>${shortcut}</kbd></button>`;
const heart = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 22 3 13C-4 5 6-2 12 5 18-2 28 5 21 13Z"/></svg>';
const logo = `<svg viewBox="0 0 52 32" aria-hidden="true"><g fill="none" stroke="currentColor" stroke-width="4">
 <rect x="2" y="9" width="29" height="14" rx="7" transform="rotate(-38 16 16)"/>
 <rect x="21" y="9" width="29" height="14" rx="7" transform="rotate(-38 36 16)"/></g></svg>`;

function mount() {
  const css = document.createElement("link");
  css.rel = "stylesheet";
  css.href = new URL("./play.css",import.meta.url);
  document.head.append(css);
  const root = document.createElement("div");
  root.id = "quay";
  root.hidden = true;
  root.innerHTML = `
    <div id="foyer">
      <div class="mast">${logo}${brand.edition}</div>
      <div class="bill">
        <div class="ticket">${t.place} <i></i> ${t.route}</div>
        <h2 id="headline" aria-live="polite"></h2>
        <p id="copy"></p>
        <div id="totals"></div>
        <div class="choices">${button(t.begin,"go","↵")} ${button(t.again,"restart","R")}</div>
        <div class="setup">${button(t.grip,"side","M")}</div>
      </div>
      <div class="shortcuts"><span><kbd>A</kbd><kbd>D</kbd> ${t.keys[0]}</span>
        <span><kbd>Space</kbd> ${t.keys[1]}</span><span><kbd>S</kbd> ${t.keys[2]}</span></div>
    </div>
    <div id="race">
      <div class="status"><div id="lives">${heart.repeat(game.hearts)}</div>
        <div class="meter"><i></i></div><small>${t.chaos} <b id="multiple"></b></small></div>
      <div class="route"><small>${t.place} <b id="progress"></b></small><div id="beads"></div></div>
      <div class="tally"><b id="points"></b><button id="break" aria-label="${t.pause}">Ⅱ</button></div>
      <div id="call" role="status"><small id="obstacle"></small><b id="move"></b>
        <div class="rail"><i></i><b></b></div><div class="meter"><i></i></div></div>
      <span id="award"></span>
    </div>`;
  document.body.append(root);
  return root;
}

export function compete({status, canvas, query, size, runtime, stop, seed}) {
  const root = mount();
  const el = id => root.querySelector("#"+id);
  const pressed = new Set();
  let phase = "ready", right = query.get("hand") !== "left", dirty = true, reset = true;
  let previous, remaining = 0, edge = 0, board, hidden = false;
  const playing = () => phase === "running";
  Object.assign(status,{scene:"play",seed,state:"loading"});
  function menu(next) {
    phase = next;
    const ready = next === "ready", paused = next === "paused";
    pressed.clear();
    edge = 0;
    previous = undefined;
    hidden = false;
    root.hidden = !board;
    el("foyer").hidden = playing();
    el("race").hidden = !playing();
    el("headline").innerHTML = ready ? "Hold My<br><em>Hand</em>" :
      paused ? t.paused : phase === "won" ? t.win : t.lose;
    el("copy").textContent = ready ? t.intro : paused ? t.tip : "";
    el("go").firstChild.textContent = ready ? t.begin : paused ? t.resume : t.again;
    el("restart").hidden = !paused;
    el("side").hidden = paused;
    el("side").firstChild.textContent = t.grip + " · " + t.hands[+right];
    el("totals").innerHTML = !board || ready || playing() ? "" :
      [[t.score,board.score],[t.streak,board.best],[t.near,board.nearMisses]]
        .map(([name,n])=>`<div><b>${n}</b><small>${name}</small></div>`).join("");
    if (board) status.state = reset ? "loading" : phase;
    status.settled = false;
    dirty = true;
  }
  function start(fresh = false) {
    if (phase !== "paused" || fresh) reset = true;
    menu("running");
    document.activeElement?.blur();
  }
  const pause = () => playing() ? menu("paused") : phase === "paused" && start();
  el("go").onclick = () => start();
  el("restart").onclick = () => start(true);
  el("break").onclick = pause;
  function swap() {
    if (playing() || phase === "paused") return;
    right = !right;
    reset = true;
    menu("ready");
  }
  el("side").onclick = swap;
  const key = new Map(Object.entries(game.keys).flatMap(([action,keys]) => keys.map(code=>[code,action])));
  addEventListener("keydown", e => {
    if (e.metaKey || e.ctrlKey || e.altKey || !key.has(e.code)) return;
    if (e.target.matches?.("button") && (e.key === "Enter" || e.key === " ")) return;
    e.preventDefault();
    if (e.repeat || !board) return;
    const action = key.get(e.code);
    pressed.add(e.code);
    if (action === "pause") pause();
    if (action === "restart") start(true);
    if (action === "swap") swap();
    if (action === "photo" && (playing() || phase === "paused")) {
      if (playing()) menu("paused");
      root.hidden = hidden = !hidden;
    }
    if (playing()) {
      if (action === "jump") edge = 1;
      if (action === "slide") edge = 2;
    } else if (action === "start" || action === "jump") start();
  });
  addEventListener("keyup", e => pressed.delete(e.code));
  const blur = () => { if (playing()) menu("paused"); };
  addEventListener("blur",blur);
  document.addEventListener("visibilitychange",()=>{ if (document.hidden) blur(); });
  addEventListener("resize",()=>{ dirty = true; });
  function paint(s) {
    const percent = x => (x*100)+"%";
    for (const [i,h] of [...el("lives").children].entries()) h.classList.toggle("empty",i>=s.hearts);
    el("points").textContent = s.score.toLocaleString("en");
    el("multiple").textContent = "×"+s.multiplier;
    el("progress").textContent = s.passed+" / "+s.count;
    root.style.setProperty("--chaos",percent(s.chaos));
    const beads = el("beads");
    if (!beads.childElementCount) beads.innerHTML = "<i></i>".repeat(s.count);
    if (s.passed) beads.children[s.passed-1].className = s.award === 3 ? "miss" : "done";
    const call = el("call");
    call.hidden = !s.visible;
    if (s.visible) {
      const trick = s.cue === 2 || s.cue === 4;
      call.dataset.state = s.positioned ? "safe" : s.ready ? "now" : "";
      el("obstacle").textContent = t.props[s.prop];
      el("move").textContent = s.cue === 5 ? t.pass : s.positioned ?
        t.steady : trick && !s.ready ? t.early+" · "+t.commands[s.cue] : t.commands[s.cue];
      call.querySelector(".rail").hidden = trick || s.cue === 5;
      for (const name of ["low","high","line"]) call.style.setProperty("--"+name,percent((s[name]+1)/2));
      call.style.setProperty("--time",percent(s.approach));
    }
    el("award").textContent = s.age < run.hz*run.max_frame_seconds ? t.awards[s.award] : "";
  }
  const held = act => game.keys[act].some(k=>pressed.has(k));
  function check(result) {
    if (result < 0) throw Error(runtime.UTF8ToString(runtime._runError()));
  }
  async function frame(now) {
    if (status.state === "failed") return;
    if (playing() || dirty || remaining > 0) {
      size();
      const restart = reset;
      if (reset) {
        check(runtime._parisStart(seed,+right));
        el("beads").replaceChildren();
        previous = undefined;
      }
      const delta = playing() ? (now - (previous ?? now)) / 1000 : 0;
      const axis = Number(held("right"))-Number(held("left"));
      previous = playing() ? now : undefined;
      if (dirty || playing()) remaining = runtime._samplesPerStill();
      dirty = reset = false;
      runtime.pending = null;
      window.hmhTiming?.begin(board?.course ?? 0, playing());
      check(runtime._parisStep(delta,axis,edge,canvas.width,canvas.height,0,+restart,+!!runtime.send));
      edge = 0;
      const worker = runtime.pending ? await runtime.pending : undefined;
      check(runtime._showTake());
      window.hmhTiming?.end(runtime.cpuTimes,worker);
      if (status.state === "failed") return;
      if (!dirty) {
        board = runtime.board;
        document.querySelector("main").hidden = true;
        root.hidden = hidden;
        Object.assign(status,board,{hand:right?"right":"left",state:phase,
          grip:[runtime._gripX(),runtime._gripY()],settled:!playing() && remaining===1});
        if (playing() && board.outcome) menu(board.outcome===2?"won":"lost");
        else if (playing()) paint(board);
        --remaining;
      }
    }
    requestAnimationFrame(draw);
  }
  function draw(time) { frame(time).catch(error=>stop(error.message,true)); }
  menu("ready");
  requestAnimationFrame(draw);
}
