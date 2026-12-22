import { feedback } from "./feedback.mjs";
import { chooser } from "./quality.mjs";
import { options } from "./preferences.mjs";
import { configure, profile, caption } from "./bindings.mjs";
import { game, strings, run } from "./settings.mjs";

const { player: brand, quay: t, bindings:l, tour } = strings;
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
    <dialog id="bindings" aria-labelledby="bind-title"><form method="dialog">
      <div class="row"><h3 id="bind-title">${l.controls}</h3><button>${l.done}</button></div>
      <p aria-live="polite"></p>
      <table><thead><tr><th>${l.action}</th><th>${l.keys}</th><th>${l.pad}</th></tr></thead><tbody></tbody></table>
      <div class="row"><small>${l.stick}</small><button type="button" id="restore">${l.defaults}</button></div>
    </form></dialog>
    <dialog id="stops" aria-labelledby="stop-title" aria-describedby="access">
      <form method="dialog"><div class="row"><h3 id="stop-title">${tour.chapter}</h3>
        <button>${tour.back}</button></div><p id="access"></p>
        <div id="destinations"></div></form>
    </dialog>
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
        <label class="tick" id="waiver" hidden><input id="skip" type="checkbox">${tour.skip}</label>
        <div class="choices">${button(tour.journey,"go","↵")} ${button(t.again,"restart","R")}
          <button type="button" id="choose">${tour.chapter} <span aria-hidden="true">›</span></button>
          <button type="button" id="home">${tour.toMenu}</button>
          <button type="button" id="practice" hidden><b></b><span></span></button>
        </div>
        <div class="setup">${button(t.grip,"side","M")}<button id="controls">${l.controls}</button>
          <button id="adjust">${strings.camera.title}</button></div>
        <div class="checks"><label class="tick"><input type="checkbox" id="reduce">${strings.camera.reduce}</label>
          <label class="tick"><input type="checkbox" id="audible"><span>${brand.sound}</span></label></div>
        <p id="record"></p>
      </div>
      <div class="shortcuts"><span><kbd>A</kbd><kbd>D</kbd> ${t.keys[0]}</span>
        <span><kbd>Space</kbd><span id="up-name">${t.keys[1]}</span></span>
        <span><kbd>S</kbd><span id="down-name">${t.keys[2]}</span></span></div>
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

// Use the same ordered arrivals and save policy as the native player.
// The local review can audition every stop. Production never reads an
// unlock from the URL and stale links always return to the Paris opening.
function itinerary(root,prefs,status,runtime,query,begin) {
  const el=id=>root.querySelector("#"+id);
  const ids=["paris","temple","sahara","tokyo","miami","australia","neva","polar"];
  const ground=ids.length;
  const last=status.finale ? ground+3 : ids.findLastIndex((id,i)=>i===0 || status[i===1?"journey":id])+1;
  const places=[t.place,strings.journey.route,...ids.slice(2).map(id=>strings[id].route)].slice(0,last);
  if (status.finale) {
    ids.push("sky","station","return");
    places.push(tour.flight,tour.orbit,tour.return);
  }
  const stops=status.finale ? last-1 : last;
  const open=["127.0.0.1","localhost","[::1]"].includes(location.hostname) &&
    query.has("scene") && query.get("progress")!=="earned";
  const key=open ? "reviewJourney" : "journey";
  runtime.journal=prefs.values[key];
  runtime._loadJourney(last,+open);
  let current=runtime.journal;
  const picker=el("stops"), list=el("destinations");
  const approach=i=>i===1 ? tour.opening : tour.from+" "+places[i-2];
  const accessible=i=>i>0 && i<=stops && (open || i<=current.reached);
  function select(i,practice=false) {
    if((!practice && !accessible(i)) || !runtime._selectEntry(i,+practice)) return false;
    Object.assign(status,{origin:i,practice,startAt:ids[i-1],personalBest:current.records[i-1]});
    const url=new URL(location.href);
    for(const name of ["practice","start","tour"]) url.searchParams.delete(name);
    if(practice || i>1) url.searchParams.set(practice?"practice":"start",ids[i-1]);
    if (location.href!==url.href) history.replaceState(null,"",url);
    return true;
  }
  function save() {
    if(current===runtime.journal) return;
    prefs.values[key]=current=runtime.journal;
    Object.assign(status,{reached:current.reached,failedStage:current.failed,personalBest:current.records[status.origin-1]});
    prefs.save();
  }
  function focus(step,vertical=false) {
    const zone=picker.open ? list : el("foyer");
    const buttons=[...zone.querySelectorAll("button:not(:disabled),input")].filter(b=>b.getClientRects().length);
    const origin=buttons.indexOf(document.activeElement);
    if (!buttons.length) return;
    const columns=vertical && picker.open ? getComputedStyle(list).gridTemplateColumns.split(" ").length : 1;
    if (columns>1 && origin>=0) {
      const col=origin%columns;
      const lane=buttons.filter((_,i)=>i%columns===col);
      if(lane.length>1) {
        lane[(lane.indexOf(buttons[origin])+lane.length+step)%lane.length].focus();
        return;
      }
    }
    buttons[(Math.max(0,origin)+buttons.length+step)%buttons.length].focus();
  }
  function pick() {
    list.replaceChildren();
    el("access").textContent=open?tour.review:current.reached<stops ? tour.earn : tour.travel;
    places.slice(0,stops).forEach((name,index)=>{
      const i=index+1;
      const b=document.createElement("button");
      b.type="button";
      b.disabled=!accessible(i);
      b.dataset.start=ids[index];
      const best=current.records[index];
      b.innerHTML='<b>'+String(i).padStart(2,"0")+'</b><span>'+name+
        '<small>'+(b.disabled ? tour.locked : approach(i))+'</small></span>';
      if(!b.disabled && best) b.title=t.best+" · "+best.toLocaleString("en");
      if(i===status.origin) b.setAttribute("aria-current","true");
      b.onclick=()=>{
        if(select(i)) {
          picker.close();
          begin(true);
        }
      };
      list.append(b);
    });
    picker.showModal();
    (list.querySelector('[aria-current="true"]:enabled') ?? list.querySelector('button:enabled'))?.focus();
  }
  const retry=query.has("practice");
  if(!select(ids.indexOf(query.get(retry?"practice":"start"))+1,retry)) select(1);
  el("choose").onclick=pick;
  el("practice").onclick=()=>{ if(select(current.failed,true)) begin(true); };
  function show(phase) {
    const {origin,practice}=status;
    const paused=phase==="paused", ready=phase==="ready", won=phase==="won";
    const retry=el("practice");
    retry.hidden=paused || practice || !current.failed || current.failed>last;
    if(!retry.hidden) {
      retry.firstElementChild.textContent=tour.practice+" · "+places[current.failed-1];
      retry.lastElementChild.textContent=tour.only;
    }
    const victory=won && status.finale && !practice;
    el("choose").hidden=paused || last===1 || victory;
    el("home").hidden=ready && !practice && origin===1 || won && practice;
    const mode=practice ? tour.practice : origin===1 ? tour.journey : tour.chapter;
    const title=places[origin-1];
    const air=status.finale && (ready ? origin>ground : status.inFlight && !status.homecoming);
    el("up-name").textContent=air ? tour.flare : t.keys[1];
    el("down-name").textContent=air ? tour.dive : t.keys[2];
    root.querySelector(".ticket").textContent=victory ? tour.home+"  /  "+tour.lap+" "+status.lap :
      phase==="lost" ? places[status.stageIndex-1] :
      practice || origin>1 ?
      mode+"  /  "+title : status.finale ? tour.journey+"   /   "+tour.outward : t.place+"   —   "+places.at(-1);
    el("copy").textContent=victory ? tour.carry : ready ? practice ? tour.only : origin>1 ? approach(origin)+". "+tour.separate+"." :
      last===1 ? t.intro : open ? (status.finale ? tour.invitation : tour.review+". "+tour.travel) :
      tour.introduction : paused ? air ? tour.airHint : t.tip : "";
    el("go").firstChild.textContent=victory ? tour.again : paused?t.resume:won && practice?tour.toMenu:
      phase==="lost" && !practice ? l.restart+" · "+(origin===1 ? tour.journey : title) :
      !ready ? tour.replay : practice || origin>1 ? mode+" · "+title : tour.journey;
    const best=current.records[origin-1];
    el("record").textContent=!victory && !practice && best ? t.best+" · "+best.toLocaleString("en") : "";
    Object.assign(status,{reached:current.reached,failedStage:current.failed,personalBest:best,reviewStarts:open});
    return air;
  }
  return {show,select,picker,focus,places,save};
}

export async function compete({status, canvas, query, size, runtime, stop, seed}) {
  const root=mount();
  const el = id => root.querySelector("#"+id);
  const prefs = profile(status.channel ?? "local");
  const trip=itinerary(root,prefs,status,runtime,query,start);
  const display = chooser(root,status,strings.renderer,prefs);
  const screens = {ready:0,running:1,paused:2,won:3,lost:4}; // ui::Screen
  let phase = "ready", dirty = true, reset = true;
  let right = query.has("hand") ? query.get("hand") !== "left" : prefs.values.right === true;
  let pad;
  const shortcuts=root.querySelectorAll(".shortcuts kbd");
  function labels(b) {
    const tag = a => pad ? game.buttons[b.pad[a]] : caption(b.keys[a][0]);
    for (const [id,action] of [["go","start"],["side","swap"],["restart","restart"]])
      el(id).querySelector("kbd").textContent = tag(action);
    ["left","right","jump","slide"].forEach((a,i)=>shortcuts[i].textContent = tag(a));
  }
  const actions={...l};
  const {binding, modal, listen} = configure(root,game,prefs,actions,labels);
  let previous, remaining = 0, edge = 0, tap = 0, board, hidden = false;
  const thumbs=status.touch ? (await import("./touch.mjs")).thumbs(root,canvas,strings,trigger) : null;
  const steer = () => thumbs?.axis() ?? binding.read();
  let adjusted = false;
  const {panel,values:c} = options(root,prefs,query,()=>{
    adjusted = dirty = true;
    status.settled = false;
  });
  const feel = feedback(root,prefs,query,runtime,status);
  const playing = () => phase === "running";
  let lapPending=false;
  const winner=()=>status.finale && !status.practice && phase==="won";
  if (status.finale) {
    const celebrate=document.createElement("label");
    celebrate.className="tick";
    celebrate.innerHTML='<input id="celebrate" type="checkbox">'+tour.celebrate;
    panel.querySelector("form").append(celebrate);
    const update=skip=>{
      el("skip").checked=skip;
      el("celebrate").checked=!skip;
      status.skipVictory=skip;
    };
    const change=skip=>{
      runtime._skipVictory(+skip);
      update(skip);
      trip.save();
    };
    el("celebrate").onchange=e=>change(!e.target.checked);
    el("skip").onchange=e=>change(e.target.checked);
    update(runtime.journal.skip);
  }
  Object.assign(status,{scene:"play",seed,state:"loading"});
  function menu(next) {
    phase = next;
    if (playing()) feel.start(); else feel.stop();
    const ready = next === "ready", paused = next === "paused";
    const {practice}=status;
    const air=trip.show(next);
    actions.jump=air ? tour.flare : l.jump;
    actions.slide=air ? tour.dive : l.slide;
    thumbs?.reset(paused);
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
      paused ? t.paused : phase === "won" ? (practice ? tour.cleared : tour.won) : t.lose;
    el("restart").hidden = !paused;
    el("side").hidden = paused || winner();
    root.classList.toggle("victory",winner());
    el("waiver").hidden=!winner();
    if (winner()) el("go").focus({preventScroll:true});
    el("side").firstChild.textContent = t.grip + " · " + t.hands[+right];
    el("totals").innerHTML = !board || ready || playing() ? "" :
      (winner() ? [[t.score,board.score],[t.best,status.personalBest]] :
        [[t.score,board.score],[t.streak,board.best],[t.near,board.nearMisses]])
        .map(([name,n])=>`<div><b>${n.toLocaleString("en")}</b><small>${name}</small></div>`).join("");
    if (board) status.state = reset ? "loading" : phase;
    status.settled = false;
    dirty = true;
  }
  function home() {
    reset=true;
    trip.select(1);
    menu("ready");
    el("go").focus();
  }
  function start(fresh = false) {
    if (winner() && !fresh) lapPending=true;
    else if (phase==="won" && status.practice) return home();
    else if (phase !== "paused" || fresh) reset = true;
    menu("running");
    document.activeElement?.blur();
  }
  const pause = () => playing() ? menu("paused") : phase === "paused" && start();
  el("go").onclick = () => start();
  el("restart").onclick = () => start(true);
  el("home").onclick=home;
  el("break").onclick = pause;
  function swap() {
    if (playing() || phase === "paused" || winner()) return;
    if (phase==="won" && status.practice) trip.select(1);
    prefs.values.right = right = !right;
    prefs.save();
    reset = true;
    menu("ready");
  }
  el("side").onclick = swap;
  function trigger(action) {
    if (status.portrait) return;
    if (action === "pause") return pause();
    if (action === "restart") return start(true);
    if (action === "swap") return swap();
    if (action === "photo" && (playing() || phase === "paused")) {
      if (playing()) menu("paused");
      root.hidden = hidden = !hidden;
    }
    if (playing()) {
      if (action === "left" || action === "right") tap = steer();
      if (action === "jump") edge = 1;
      if (action === "slide") edge = 2;
    } else if (action === "start") start();
  }
  addEventListener("keydown", e => {
    if (status.portrait || !board || modal.open || panel.open || e.metaKey || e.ctrlKey || e.altKey) return;
    if (e.target.matches?.("select")) return;
    if (!playing() && ["ArrowDown","ArrowUp","ArrowLeft","ArrowRight"].includes(e.key)) {
      e.preventDefault();
      trip.focus(e.key==="ArrowDown" || e.key==="ArrowRight" ? 1 : -1,e.key==="ArrowDown" || e.key==="ArrowUp");
      return;
    }
    if (trip.picker.open) return;
    if (e.target.matches?.("button,input,a") && (e.key === "Enter" || e.key === " ")) return;
    const action = binding.down(e.code);
    if (!action) return;
    e.preventDefault();
    if (!e.repeat) trigger(action);
  });
  addEventListener("keyup", e => binding.held.delete(e.code));
  const blur = () => { if (playing()) menu("paused"); };
  document.addEventListener("hmhportrait",blur);
  addEventListener("blur",blur);
  document.addEventListener("visibilitychange",()=>{ if (document.hidden) blur(); });
  addEventListener("resize",()=>{ dirty = true; });
  function paint(s) {
    thumbs?.air(s.inFlight && !s.homecoming);
    const percent = x => (x*100)+"%";
    for (const [i,h] of [...el("lives").children].entries()) h.classList.toggle("empty",i>=s.hearts);
    el("points").textContent = s.score.toLocaleString("en");
    el("multiple").textContent = "×"+s.multiplier;
    const place=s.homecoming ? t.place : trip.places[s.stageIndex-1];
    el("locale").textContent=s.lap>1 ? tour.lap+" "+s.lap+" · "+place : place;
    el("progress").textContent = s.passed+" / "+s.count;
    root.style.setProperty("--chaos",percent(s.chaos));
    const beads = el("beads");
    if (!beads.childElementCount) {
      beads.innerHTML = "<i></i>".repeat(s.count);
    }
    if (s.passed) beads.children[s.passed-1].className = s.award === 3 ? "miss" : "done";
    const call = el("call");
    call.hidden = !s.visible;
    if (s.visible) {
      const trick = s.cue === 2 || s.cue === 4;
      call.dataset.state = s.positioned ? "safe" : s.ready ? "now" : "";
      const hint=!status.touch && s.inFlight && trick && !s.positioned;
      const key=hint ? shortcuts[s.cue===2?2:3].textContent : "";
      el("obstacle").textContent = t.props[s.prop]+(hint?" · "+key:"");
      const command=s.inFlight && trick ? (s.cue===2 ? tour.flare : tour.dive) : t.commands[s.cue];
      el("move").textContent = s.cue === 5 ? t.pass : s.positioned ?
        t.steady : trick && !s.ready ? t.early+" · "+command : command;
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
    } else if (!playing() && pad) {
      const press=i=>binding.pressed.has(i) && !old.has(i);
      if (press(12)||press(14)) trip.focus(-1,press(12));
      else if (press(13)||press(15)) trip.focus(1,press(13));
      else if (trip.picker.open && press(1)) trip.picker.close();
      else if (actions.includes("start") && root.contains(document.activeElement) &&
               document.activeElement.matches("button,input")) document.activeElement.click();
      else if (!trip.picker.open) for(const a of actions) trigger(a);
    } else {
      for (const a of actions) trigger(a);
    }
  }
  function check(result) {
    if (result < 0) throw Error(runtime.UTF8ToString(runtime._runError()));
  }
  async function frame(now) {
    if (status.state === "failed") { feel.stop(); return; }
    if (status.portrait) return requestAnimationFrame(draw);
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
      if (lapPending) {
        check(runtime._continueJourney());
        lapPending=false;
        el("beads").replaceChildren();
      }
      if (reset) {
        check(runtime._parisStart(seed,+right,+!!runtime.capture,+status.practice));
        el("beads").replaceChildren();
        previous = undefined;
      }
      const delta = playing() ? (now - (previous ?? now)) / 1000 : 0;
      const axis = steer();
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
        trip.save();
        document.querySelector("main").hidden = true;
        root.hidden = hidden;
        Object.assign(status,board,{hand:right?"right":"left",state:phase,
          grip:[runtime._gripX(),runtime._gripY()],settled:!playing() && remaining===1});
        if (playing() && board.outcome===2 && status.finale && !status.practice && runtime.journal.skip) {
          // Advance between presentations. Leave the camera and controls live.
          lapPending=true;
          feel.start();
        } else if (playing() && board.outcome) menu(board.outcome===2?"won":"lost");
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
