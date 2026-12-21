import { feedback } from "./feedback.mjs";
import { chooser } from "./quality.mjs";
import { options } from "./preferences.mjs";
import { configure, profile, caption } from "./bindings.mjs";
import { game, strings, run } from "./settings.mjs";

const { player: brand, quay: t, bindings:l } = strings;
const button = (name,id,shortcut) =>
  `<button type="button" id="${id}"><span>${name}</span><kbd>${shortcut}</kbd></button>`;
const heart = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 22 3 13C-4 5 6-2 12 5 18-2 28 5 21 13Z"/></svg>';
const logo = `<svg viewBox="0 0 52 32" aria-hidden="true"><g fill="none" stroke="currentColor" stroke-width="4">
 <rect x="2" y="9" width="29" height="14" rx="7" transform="rotate(-38 16 16)"/>
 <rect x="21" y="9" width="29" height="14" rx="7" transform="rotate(-38 36 16)"/></g></svg>`;

function mount(route) {
  const css = document.createElement("link");
  css.rel = "stylesheet";
  css.href = new URL("./play.css",import.meta.url);
  document.head.append(css);
  const root = document.createElement("div");
  root.id = "quay";
  root.hidden = true;
  root.innerHTML = `
    <dialog id="bindings" aria-labelledby="bind-title"><form method="dialog">
      <div class="row"><h3 id="bind-title">${l.controls}</h3><button>${l.done}</button></div>
      <p aria-live="polite"></p>
      <table><thead><tr><th>${l.action}</th><th>${l.keys}</th><th>${l.pad}</th></tr></thead><tbody></tbody></table>
      <div class="row"><small>${l.stick}</small><button type="button" id="restore">${l.defaults}</button></div>
    </form></dialog>
    <div id="foyer">
      <div class="mast">${logo}${brand.edition}
        <label id="video" title="${strings.renderer.hint}">
          <span id="resolution"></span>
          <select id="renderer" aria-label="${strings.renderer.title}"></select>
        </label>
      </div>
      <div class="bill">
        <div class="ticket"></div>
        <h2 id="headline" aria-live="polite"></h2>
        <p id="copy"></p>
        <div id="totals"></div>
        <div class="choices">${button(route.begin,"go","↵")} ${button(t.again,"restart","R")}
          <button type="button" id="practice" hidden><strong></strong><span></span></button>
          <span class="legs"><a id="change-route"></a><a id="more-route"></a><a id="city-route" hidden></a><a id="coast-route" hidden></a><a id="creek-route" hidden></a><a id="pier-route" hidden></a><a id="shelf-route" hidden></a></span></div>
        <div class="setup">${button(t.grip,"side","M")}<button id="controls">${l.controls}</button>
          <button id="adjust">${strings.camera.title}</button></div>
        <div class="checks"><label class="tick"><input type="checkbox" id="reduce">${strings.camera.reduce}</label>
          <label class="tick"><input type="checkbox" id="audible"><span>${brand.sound}</span></label></div>
        <p id="record"></p>
      </div>
      <div class="shortcuts"><span><kbd>A</kbd><kbd>D</kbd> ${t.keys[0]}</span>
        <span><kbd>Space</kbd> ${t.keys[1]}</span><span><kbd>S</kbd> ${t.keys[2]}</span></div>
    </div>
    <div id="race">
      <div class="status"><div id="lives">${heart.repeat(game.hearts)}</div>
        <div class="meter"><i></i></div><small>${t.chaos} <b id="multiple"></b></small></div>
      <div class="route"><small><span id="locale"></span> <b id="progress"></b></small><div id="beads"></div></div>
      <div class="tally"><b id="points"></b><button id="break" aria-label="${t.pause}">Ⅱ</button></div>
      <div id="call" role="status"><small id="obstacle"></small><b id="move"></b>
        <div class="rail"><i></i><b></b></div><div class="meter"><i></i></div></div>
      <span id="award"></span>
    </div>`;
  document.body.append(root);
  return root;
}

export function compete({status, canvas, query, size, runtime, stop, seed}) {
  const routes=[t,strings.journey,strings.sahara,strings.tokyo,strings.miami,strings.australia,strings.neva,strings.polar];
  const index=status.polar ? 7 : status.neva ? 6 : status.australia ? 5 : status.miami ? 4 : status.tokyo ? 3 : status.sahara ? 2 : status.journey ? 1 : 0;
  const route=routes[index], approach=status.polar ? "shelf" : status.neva ? "pier" : status.australia ? "creek" : status.miami ? "breaker" : status.tokyo ? "canyon" : "dial";
  status.practice=status.sahara && query.get("practice")===approach;
  const root = mount(route);
  root.classList.toggle("journey",status.journey);
  root.classList.toggle("sahara",status.sahara);
  root.classList.toggle("tokyo",status.tokyo);
  const url=new URL(location.href);
  root.classList.toggle("miami",status.miami);
  root.classList.toggle("australia",status.australia);
  root.classList.toggle("neva",status.neva);
  root.classList.toggle("polar",status.polar);
  const ice=status.polar || game.polar || url.searchParams.get("tour")==="polar";
  const river=ice || status.neva || game.neva || url.searchParams.get("tour")==="neva";
  root.classList.toggle("tour",river);
  const inland=river || status.australia || game.australia || url.searchParams.get("tour")==="australia";
  const coast=inland || status.miami || game.miami || url.searchParams.get("tour")==="miami";
  if(ice) url.searchParams.set("tour","polar");
  else if(river) url.searchParams.set("tour","neva");
  else if(inland) url.searchParams.set("tour","australia");
  else if(coast) url.searchParams.set("tour","miami");
  else if(status.tokyo) url.searchParams.set("tour","tokyo");
  url.searchParams.delete("practice");
  url.searchParams.set("scene",status.journey ? "play" : "journey");
  Object.assign(root.querySelector("#change-route"),{href:url.href,
    textContent:status.journey ? strings.journey.short : strings.journey.long});
  url.searchParams.set("scene",status.sahara ? "journey" : "sahara");
  Object.assign(root.querySelector("#more-route"),{href:url.href,
    textContent:status.sahara ? strings.sahara.short : strings.sahara.long});
  if(coast || game.tokyo || url.searchParams.get("tour")==="tokyo") {
    url.searchParams.set("scene",status.tokyo ? "sahara" : "tokyo");
    Object.assign(root.querySelector("#city-route"),{href:url.href,hidden:false,
      textContent:status.tokyo ? strings.tokyo.short : strings.tokyo.long});
  }
  if(coast) {
    url.searchParams.set("scene",status.miami ? "tokyo" : "miami");
    Object.assign(root.querySelector("#coast-route"),{href:url.href,hidden:false,
      textContent:status.miami ? strings.miami.short : strings.miami.long});
  }
  if(inland) {
    url.searchParams.set("scene",status.australia ? "miami" : "australia");
    Object.assign(root.querySelector("#creek-route"),{href:url.href,hidden:false,
      textContent:status.australia ? strings.australia.short : strings.australia.long});
  }
  if(river) {
    url.searchParams.set("scene",status.neva ? "australia" : "neva");
    Object.assign(root.querySelector("#pier-route"),{href:url.href,hidden:false,
      textContent:status.neva ? strings.neva.short : strings.neva.long});
  }
  if(ice) {
    url.searchParams.set("scene",status.polar ? "neva" : "polar");
    Object.assign(root.querySelector("#shelf-route"),{href:url.href,hidden:false,
      textContent:status.polar ? strings.polar.short : strings.polar.long});
  }
  const el = id => root.querySelector("#"+id);
  const prefs = profile(status.channel ?? "local");
  const display = chooser(root,status,strings.renderer,prefs);
  const screens = {ready:0,running:1,paused:2,won:3,lost:4}; // ui::Screen
  let phase = "ready", dirty = true, reset = true;
  let right = query.has("hand") ? query.get("hand") !== "left" : prefs.values.right === true;
  let pad;
  function labels(b) {
    const tag = a => pad ? game.buttons[b.pad[a]] : caption(b.keys[a][0]);
    for (const [id,action] of [["go","start"],["side","swap"],["restart","restart"]])
      el(id).querySelector("kbd").textContent = tag(action);
    const shortcuts = root.querySelectorAll(".shortcuts kbd");
    ["left","right","jump","slide"].forEach((a,i)=>shortcuts[i].textContent = tag(a));
  }
  const {binding, modal, listen} = configure(root,game,prefs,l,labels);
  let previous, remaining = 0, edge = 0, tap = 0, board, hidden = false;
  let adjusted = false;
  const {panel,values:c} = options(root,prefs,query,()=>{
    adjusted = dirty = true;
    status.settled = false;
  });
  const feel = feedback(root,prefs,query,runtime,status);
  const playing = () => phase === "running";
  Object.assign(status,{scene:"play",seed,state:"loading"});
  function menu(next) {
    phase = next;
    if (playing()) feel.start(); else feel.stop();
    const ready = next === "ready", paused = next === "paused";
    const {practice}=status;
    const record=status.polar ? (practice ? "shelfBest" : "polarBest") :
        status.neva ? (practice ? "pierBest" : "nevaBest") :
        status.australia ? (practice ? "creekBest" : "australiaBest") :
        status.miami ? (practice ? "breakerBest" : "miamiBest") :
        status.tokyo ? (practice ? "canyonBest" : "tokyoBest") :
        practice ? "practiceBest" : status.sahara ? "saharaBest" : status.journey ? "journeyBest" : "best";
    el("practice").hidden=!status.sahara || (paused && !practice);
    el("practice").firstElementChild.textContent=practice ? route.full : route.practice;
    el("practice").lastElementChild.textContent=practice ? route.begin : route.crossing;
    const ticket=root.querySelector(".ticket");
    const places=practice ? [route.training,routes[index-1].route,route.route] :
      [t.place,...routes.slice(1,index+1).map(r=>r.route)];
    if(!index) places.push(t.route);
    ticket.innerHTML=places.join(" <i></i> ");
    binding.held.clear();
    edge = tap = 0;
    if (paused) runtime._parisRelease();
    previous = undefined;
    hidden = false;
    root.hidden = !board;
    el("foyer").hidden = playing();
    el("race").hidden = !playing();
    el("video").hidden = paused;
    el("headline").innerHTML = ready ? "Hold My<br><em>Hand</em>" :
      paused ? t.paused : phase === "won" ? route.win : t.lose;
    el("copy").textContent = ready ? (practice ? route.practiceIntro : route.intro) : paused ? t.tip : "";
    el("go").firstChild.textContent = ready ? (practice ? route.practice : route.begin) : paused ? t.resume : t.again;
    el("restart").hidden = !paused;
    root.querySelector(".legs").hidden=paused;
    el("side").hidden = paused;
    el("side").firstChild.textContent = t.grip + " · " + t.hands[+right];
    el("totals").innerHTML = !board || ready || playing() ? "" :
      [[t.score,board.score],[t.streak,board.best],[t.near,board.nearMisses]]
        .map(([name,n])=>`<div><b>${n}</b><small>${name}</small></div>`).join("");
    if ((next==="won" || next==="lost") && board.score > (prefs.values[record] || 0)) {
      prefs.values[record] = board.score;
      prefs.save();
    }
    el("record").textContent = Number.isSafeInteger(prefs.values[record]) ?
      t.best+" · "+prefs.values[record].toLocaleString("en") : "";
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
  el("practice").onclick = () => {
    if(!status.sahara || playing()) return;
    status.practice=!status.practice;
    const here=new URL(location.href);
    if(status.practice) here.searchParams.set("practice",approach);
    else here.searchParams.delete("practice");
    history.replaceState(null,"",here);
    reset=true;
    if (status.practice) start(true);
    else {
      menu("ready");
      el("go").focus();
    }
  };
  el("break").onclick = pause;
  function swap() {
    if (playing() || phase === "paused") return;
    prefs.values.right = right = !right;
    prefs.save();
    reset = true;
    menu("ready");
  }
  el("side").onclick = swap;
  function trigger(action) {
    if (action === "pause") return pause();
    if (action === "restart") return start(true);
    if (action === "swap") return swap();
    if (action === "photo" && (playing() || phase === "paused")) {
      if (playing()) menu("paused");
      root.hidden = hidden = !hidden;
    }
    if (playing()) {
      if (action === "left" || action === "right") tap = binding.read();
      if (action === "jump") edge = 1;
      if (action === "slide") edge = 2;
    } else if (action === "start") start();
  }
  addEventListener("keydown", e => {
    if (!board || modal.open || panel.open || e.metaKey || e.ctrlKey || e.altKey) return;
    if (e.target.matches?.("select")) return;
    if (e.target.matches?.("button,input,a") && (e.key === "Enter" || e.key === " ")) return;
    const action = binding.down(e.code);
    if (!action) return;
    e.preventDefault();
    if (!e.repeat) trigger(action);
  });
  addEventListener("keyup", e => binding.held.delete(e.code));
  const blur = () => { if (playing()) menu("paused"); };
  addEventListener("blur",blur);
  document.addEventListener("visibilitychange",()=>{ if (document.hidden) blur(); });
  addEventListener("resize",()=>{ dirty = true; });
  function paint(s) {
    const percent = x => (x*100)+"%";
    for (const [i,h] of [...el("lives").children].entries()) h.classList.toggle("empty",i>=s.hearts);
    el("points").textContent = s.score.toLocaleString("en");
    el("multiple").textContent = "×"+s.multiplier;
    el("locale").textContent = s.stageIndex===1 ? t.place : routes[s.stageIndex-1].route;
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
  function poll() {
    let list;
    try { list = navigator.getGamepads?.(); } catch { /* blocked by embedding policy */ }
    const pads = Array.from(list ?? []).filter(p=>p?.connected && p.mapping === "standard");
    const next = pads.find(p=>p.index===pad?.index) ?? pads[0];
    const change = next?.index !== pad?.index;
    if (pad && change) blur();
    pad = next;
    if (change) labels(binding);
    status.controller = !!pad;
    const old = binding.pressed;
    const actions = binding.poll(pad,playing());
    if (!board || document.hidden || !document.hasFocus()) return;
    if (panel.open) return;
    if (modal.open) {
      for (const i of binding.pressed) if (!old.has(i)) listen(i);
    } else {
      for (const a of actions) trigger(a);
    }
  }
  function check(result) {
    if (result < 0) throw Error(runtime.UTF8ToString(runtime._runError()));
  }
  async function frame(now) {
    if (status.state === "failed") { feel.stop(); return; }
    poll();
    if (playing() || dirty || remaining > 0) {
      size();
      if (!playing()) display();
      const restart = reset;
      if (adjusted) {
        check(runtime._parisCamera(c.fov,c.camera_motion,c.head_bob,c.shake,c.fov_kick,
          +c.chromatic_aberration,+c.motion_blur));
        status.comfort = {...c};
        adjusted = false;
      }
      if (reset) {
        check(runtime._parisStart(seed,+right,+!!runtime.capture,+status.practice));
        el("beads").replaceChildren();
        previous = undefined;
      }
      const delta = playing() ? (now - (previous ?? now)) / 1000 : 0;
      const axis = binding.read();
      previous = playing() ? now : undefined;
      if (dirty || playing()) remaining = runtime._samplesPerStill();
      dirty = reset = false;
      runtime.pending = null;
      window.hmhTiming?.begin(board?.course ?? 0, playing());
      check(runtime._parisStep(delta,axis,edge,canvas.width,canvas.height,0,+restart,+!!runtime.send,tap));
      edge = tap = 0;
      if (playing()) feel.update(pad,now,c.haptics);
      const worker = runtime.pending ? await runtime.pending : undefined;
      check(runtime._showTake(screens[phase]));
      window.hmhTiming?.end(runtime.cpuTimes,worker);
      if (status.state === "failed") { feel.stop(); return; }
      if (!dirty) {
        if (!board) canvas.style.visibility = "";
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
  function draw(time) { return frame(time).catch(error=>{ feel.stop(); stop(error.message,true); }); }
  menu("ready");
  requestAnimationFrame(draw);
}
