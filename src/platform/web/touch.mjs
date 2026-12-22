// Orientation lock requires fullscreen in some browsers. A modal also
// covers an open settings sheet and makes the page underneath inert.
export function landscape(status,strings) {
  const css=document.createElement("link");
  css.rel="stylesheet";
  css.href=new URL("./touch.css",import.meta.url);
  document.head.append(css);
  document.documentElement.classList.add("touch");
  const turn=document.createElement("dialog");
  turn.id="rotation";
  turn.setAttribute("aria-labelledby","turn");
  turn.setAttribute("aria-describedby","direction");
  turn.innerHTML=`<svg viewBox="0 0 112 112" aria-hidden="true" fill="none" stroke="currentColor"
    stroke-width="3.5" stroke-linejoin="round" stroke-linecap="round">
    <rect x="18" y="36" width="76" height="40" rx="8" stroke="#fff6e6"/>
    <path d="M86 52v8M12 27Q24 6 52 9L42 1M52 9 41 17M100 85Q88 106 60 103L70 111M60 103 71 95"/>
    <g transform="translate(34 42) scale(.87)">
      <rect x="2" y="9" width="29" height="14" rx="7" transform="rotate(-38 16 16)"/>
      <rect x="21" y="9" width="29" height="14" rx="7" transform="rotate(-38 36 16)"/>
    </g></svg>
    <small>${strings.player.brand}</small><h2 id="turn">${strings.touch.turn}</h2>
    <p id="direction"></p>`;
  document.body.append(turn);
  turn.oncancel=e=>e.preventDefault();
  const portrait=matchMedia("(orientation: portrait)");
  function update() {
    if (status.portrait===portrait.matches) return;
    status.portrait=portrait.matches;
    if (!status.portrait) return turn.close();
    document.dispatchEvent(new Event("hmhportrait"));
    turn.querySelector("p").textContent=status.state==="paused" ? strings.touch.paused : strings.touch.landscape;
    turn.showModal();
  }
  portrait.addEventListener("change",update);
  update();
  return async ()=>{
    while (turn.open) await new Promise(resolve=>turn.addEventListener("close",resolve,{once:true}));
  };
}

const path={
  left:"M19 6 9 16l10 10",right:"M13 6l10 10-10 10",
  jump:"M6 19 16 9l10 10",slide:"M6 13l10 10 10-10"
};
const steer=a=>a==="left" || a==="right";

export function thumbs(root,canvas,strings,trigger) {
  const el=id=>root.querySelector("#"+id);
  const {bindings,tour,touch}=strings;
  const pad=document.createElement("div");
  pad.id="thumbs";
  const buttons={};
  for (const [action,d] of Object.entries(path)) {
    const b=buttons[action]=document.createElement("button");
    b.type="button";
    b.dataset.touch=action;
    b.setAttribute("aria-label",bindings[action]);
    b.innerHTML=`<svg viewBox="0 0 32 32" aria-hidden="true" fill="none" stroke="currentColor"
      stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><path d="${d}"/></svg>`;
    if (!steer(action)) b.append(document.createElement("span"));
    pad.append(b);
  }
  el("race").append(pad);

  // Hold each pointer separately. A steering finger may cross the join
  // between arrows while another finger taps an action on the other side.
  const held=new Map();
  function mark() {
    const active=new Set(held.values());
    for (const a of Object.keys(buttons)) buttons[a].classList.toggle("held",active.has(a));
  }
  function release(e) {
    if (held.delete(e.pointerId)) mark();
  }
  pad.onpointerdown=e=>{
    const a=e.target.closest("button")?.dataset.touch;
    if (!a || e.button!==0) return;
    e.preventDefault();
    pad.setPointerCapture(e.pointerId);
    held.set(e.pointerId,a);
    mark();
    trigger(a);
  };
  pad.onpointermove=e=>{
    if (!steer(held.get(e.pointerId))) return;
    const left=buttons.left.getBoundingClientRect(),right=buttons.right.getBoundingClientRect();
    const a=e.clientX<(left.right+right.left)/2 ? "left" : "right";
    if (a===held.get(e.pointerId)) return;
    held.set(e.pointerId,a);
    mark();
    trigger(a);
  };
  pad.onpointercancel=pad.onpointerup=pad.onlostpointercapture=release;
  pad.oncontextmenu=e=>e.preventDefault();
  pad.onclick=e=>{
    const a=e.target.closest("button")?.dataset.touch;
    if (a && !e.detail) {
      held.set("activate",a);
      trigger(a);
      held.delete("activate");
    }
  };
  const clean=document.createElement("button");
  clean.id="clean";
  clean.textContent=bindings.photo;
  clean.onclick=()=>trigger("photo");
  el("side").after(clean);
  canvas.addEventListener("click",()=>{if (root.hidden) trigger("photo");});

  const form=el("bindings").querySelector("form");
  const details=document.createElement("details");
  details.innerHTML="<summary>"+touch.equipment+"</summary>";
  details.append(...[...form.children].slice(1));
  for (const text of [touch.steer,touch.action,touch.clean]) {
    const p=document.createElement("p");
    p.textContent=text;
    form.append(p);
  }
  form.append(details);
  let flight;
  return {
    reset(paused) {
      clean.hidden=!paused;
      for (const id of held.keys()) if (pad.hasPointerCapture(id)) pad.releasePointerCapture(id);
      held.clear();
      mark();
    },
    axis() {
      let left=false,right=false;
      for (const a of held.values()) {
        if (a==="left") left=true;
        if (a==="right") right=true;
      }
      return left || right ? Number(right)-Number(left) : undefined;
    },
    air(next) {
      if (next===flight) return;
      flight=next;
      for (const a of ["jump","slide"]) {
        const name=flight ? (a==="jump" ? tour.flare : tour.dive) : bindings[a];
        buttons[a].setAttribute("aria-label",name);
        buttons[a].lastChild.textContent=name;
      }
    }
  };
}
