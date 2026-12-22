// A save belongs to one Pages channel, including when the site moves under a tag.
export function profile(channel, host = globalThis) {
  const key = "holdmyhand-"+channel;
  let stored;
  try { stored = JSON.parse(host.localStorage.getItem(key)); } catch { /* use memory */ }
  const values = stored?.version === 1 ? stored : {version:1};
  return { values, save() {
    try {
      if (!stored || stored.version === values.version)
        host.localStorage.setItem(key,JSON.stringify(values));
    } catch { /* private browsing, full quota or denied storage */ }
  } };
}

const keyboard = /^(Key[A-Z]|Digit[0-9]|Arrow(Left|Right|Up|Down)|Space|Escape|Enter|Backspace|Shift(Left|Right)|Comma|Period|Slash|Semicolon|Quote|Bracket(Left|Right)|Minus|Equal|Backquote|Backslash|Numpad([0-9]|Enter))$/;
export function caption(code) {
  return code.replace(/^(Key|Digit|Arrow)/,"").replace("Escape","Esc").replace("Enter","↵");
}
export function horizontal(stick, zone) {
  return Number.isFinite(stick) ? Math.sign(stick) * Math.min(1,Math.max(0,(Math.abs(stick)-zone)/(1-zone))) : 0;
}

export class Bindings {
  constructor(source, saved) {
    this.actions = Object.keys(source.keys);
    this.defaults = source;
    this.zone = source.stick.dead / source.stick.range;
    this.clear();
    this.load(saved);
  }
  clear() {
    this.held = new Set();
    this.axis = 0;
    this.pressed = new Set();
  }
  load(saved) {
    const {keys,pad,buttons} = this.defaults;
    const valid = this.actions.every(a => {
      const list = saved?.keys?.[a], n = saved?.pad?.[a];
      return Array.isArray(list) && list.length === keys[a].length &&
        list.every(k => typeof k === "string" && keyboard.test(k)) &&
        Number.isInteger(n) && n >= 0 && n < buttons.length;
    });
    const select = valid ? saved : {keys,pad};
    this.keys = Object.fromEntries(this.actions.map(a => [a,[...select.keys[a]]]));
    this.pad = Object.fromEntries(this.actions.map(a => [a,select.pad[a]]));
    const ids = Object.values(this.keys).flat();
    const ns = Object.values(this.pad);
    if (valid && (new Set(ids).size < ids.length ||
        new Set(ns).size < ns.length - Number(this.pad.start === this.pad.jump))) this.load();
  }
  change(action, index, code) {
    if (!this.actions.includes(action)) return false;
    if (index === "pad") {
      if (!Number.isInteger(code) || code < 0 || code >= this.defaults.buttons.length) return false;
      const old = this.pad[action];
      if (old !== code) {
        const overlap = this.actions.filter(a => this.pad[a] === code);
        if ((action === "jump" || action === "start") &&
            overlap.every(a => a === "jump" || a === "start")) this.pad[action] = code;
        else if (overlap.length) {
          // If Start shares Jump's button, swap the whole group together.
          for (const a of this.actions)
            if (this.pad[a] === code) this.pad[a] = old;
            else if (this.pad[a] === old) this.pad[a] = code;
        } else this.pad[action] = code;
      }
    } else {
      if (!keyboard.test(code) || !Number.isInteger(index) || !this.keys[action][index]) return false;
      const old = this.keys[action][index];
      for (const list of Object.values(this.keys)) {
        const slot = list.indexOf(code);
        if (slot !== -1) list[slot] = old;
      }
      this.keys[action][index] = code;
    }
    return true;
  }
  down(code) {
    const action = this.actions.find(a=>this.keys[a].includes(code));
    if (action) this.held.add(code);
    return action;
  }
  poll(pad,playing) {
    const next = new Set(), actions = [];
    for (const [i,b] of (pad?.buttons ?? []).entries()) if (b.pressed) next.add(i);
    this.axis = horizontal(pad?.axes[0],this.zone);
    for (const action of this.actions) {
      const id = this.pad[action];
      if (!next.has(id) || this.pressed.has(id)) continue;
      if (action === "start" && playing) continue;
      if (action === "jump" && !playing && id === this.pad.start) continue;
      actions.push(action);
    }
    this.pressed = next;
    return actions;
  }
  read() {
    const held = a => this.pressed.has(this.pad[a]) || this.keys[a].some(k=>this.held.has(k));
    if (held("left") || held("right")) return Number(held("right")) - Number(held("left"));
    return this.axis;
  }
}

export function configure(root, defaults, profile, labels, refresh) {
  const binding = new Bindings(defaults,profile.values.input);
  const modal = root.querySelector("#bindings");
  const table = modal.querySelector("tbody");
  const hint = modal.querySelector("p");
  let listening;
  const save = () => {
    profile.values.input = {keys:binding.keys,pad:binding.pad};
    profile.save();
    refresh(binding);
  };
  function fill() {
    listening = undefined;
    hint.textContent = labels.choose;
    table.replaceChildren();
    for (const action of binding.actions) {
      const row = table.insertRow();
      row.insertCell().textContent = labels[action];
      const slot = (cell,index,name) => {
        const b = document.createElement("button");
        b.type = "button";
        b.textContent = name;
        b.setAttribute("aria-label",labels[action]+" · "+name);
        b.onclick = () => {
          if (listening) listening.btn.ariaPressed = "false";
          b.ariaPressed = "true";
          listening = {action,index,btn:b};
          hint.textContent = index === "pad" ? labels.button : labels.keyboard;
        };
        cell.append(b);
      };
      const keys = row.insertCell();
      binding.keys[action].forEach((key,i)=>slot(keys,i,caption(key)));
      slot(row.insertCell(),"pad",defaults.buttons[binding.pad[action]]);
    }
  }
  function set(code) {
    const {action,index} = listening;
    if (binding.change(action,index,code)) {
      save();
      fill();
      table.rows[binding.actions.indexOf(action)].cells[index==="pad"?2:1]
        .children[index==="pad"?0:index].focus();
    } else hint.textContent = labels.invalid;
  }
  modal.addEventListener("keydown",e=>{
    if (!listening || e.code === "Tab") return;
    e.preventDefault();
    e.stopPropagation();
    if (e.repeat) return;
    if (listening.index === "pad") {
      if (e.code === "Escape") fill();
    } else if (!e.ctrlKey && !e.metaKey && !e.altKey) set(e.code);
  });
  root.querySelector("#controls").onclick = () => {
    binding.held.clear();
    fill();
    modal.showModal();
  };
  modal.querySelector("#restore").onclick = () => { binding.load(); fill(); save(); };
  refresh(binding);
  return {binding, modal, listen(id) {
    if (modal.open && listening?.index === "pad") set(id);
  }};
}
