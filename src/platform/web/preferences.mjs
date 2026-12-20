import { game, strings } from "./settings.mjs";

const { camera:t } = strings;
const { standard, reduced, fov:[min,base,max] } = game.comfort;
const percent = 100;
const clean = value => typeof value === "number" && value >= 0 && value <= 1;
const defaults = { ...standard, fov:base };
const optical = ["chromatic_aberration","motion_blur"];
const motion = Object.keys(reduced);

export function options(root,prefs,query,refresh) {
  const saved = prefs.values.comfort;
  const c = {...defaults};
  for (const key of Object.keys(c)) {
    const v = saved?.[key];
    if (key==="fov" ? Number.isFinite(v) && v>=min && v<=max :
        optical.includes(key) ? typeof v==="boolean" : clean(v)) c[key] = v;
  }
  const calm = () => motion.every(k=>!c[k]);
  const quick = root.querySelector("#reduce");
  const panel = document.createElement("dialog");
  panel.id = "settings";
  panel.setAttribute("aria-labelledby","settings-title");
  const slider = (key,fov=false) =>
    `<label for="${key}"><span>${t[key]}</span><output for="${key}"></output>
       <input type="range" id="${key}" min="${fov?min:0}" max="${fov?max:percent}" step="1"></label>`;
  const toggle = (key,id=key) =>
    `<label class="tick"><input type="checkbox" id="${id}">${t[key]}</label>`;
  panel.innerHTML = `<form method="dialog">
      <div class="row"><h3 id="settings-title">${t.title}</h3><button>${strings.bindings.done}</button></div>
      <div id="camera">
        ${toggle("reduce","still")}
        ${slider("fov",true)}
        ${slider("camera_motion")}${slider("head_bob")}${slider("shake")}${slider("fov_kick")}
        ${optical.map(key=>toggle(key)).join("")}
        ${slider("haptics")}
        <button type="button" id="factory">${t.reset}</button>
      </div>
    </form>`;
  root.append(panel);
  let backup = {...c};
  if (query.get("comfort") === "reduced" || (!saved && matchMedia("(prefers-reduced-motion: reduce)").matches))
    Object.assign(c,reduced);
  const still = panel.querySelector("#still");
  function show() {
    for (const [key,value] of Object.entries(c)) {
      const input = panel.querySelector("#"+key);
      if (optical.includes(key)) input.checked = value;
      else {
        const fov = key==="fov";
        input.value = Math.round(fov ? value : value*percent);
        input.previousElementSibling.value = input.value + (fov?"°":"%");
        input.setAttribute("aria-valuetext",input.previousElementSibling.value);
      }
    }
    still.checked = quick.checked = calm();
    refresh();
  }
  function update() {
    prefs.values.comfort = {...c};
    prefs.save();
    show();
  }
  function motionChange(e) {
    if (e.target.checked) {
      backup = {...c};
      Object.assign(c,reduced);
    } else {
      const previous = motion.some(k=>backup[k]) ? backup : standard;
      for (const key of motion) c[key] = previous[key];
    }
    update();
  }
  quick.onchange = still.onchange = motionChange;
  for (const key of Object.keys(c)) {
    panel.querySelector("#"+key).oninput = ({target})=>{
      c[key] = optical.includes(key) ? target.checked :
        key==="fov" ? target.valueAsNumber : target.valueAsNumber/percent;
      update();
    };
  }
  panel.querySelector("#factory").onclick = ()=>{ Object.assign(c,defaults); update(); };
  root.querySelector("#adjust").onclick = ()=>panel.showModal();
  show();
  return {panel,values:c};
}
