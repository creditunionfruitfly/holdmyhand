// Generate native HUD data from the same controls and English copy as the web menu.
export function display({cell,em,columns,palette,layout},strings) {
  const {quay:q,player:p,bindings:b,camera:c} = strings;
  const scalar = ({_source,...data})=>data;
  const out = ["#pragma once","#include <glm/glm.hpp>","namespace hmh::ui::style {"];
  for(const [name,value] of Object.entries({...scalar(layout),em,cell,columns}))
    out.push("inline constexpr unsigned "+name+"="+value+";");
  for(const [name,hex] of Object.entries(scalar(palette))) {
    if (!/^[a-f0-9]{8}$/.test(hex)) throw Error("HUD colour "+name);
    const rgba=hex.match(/../g).map(code=>parseInt(code,16)+".f/255.f");
    out.push(`inline constexpr glm::vec4 ${name}{${rgba.join(",")}};`);
  }
  out.push("}","namespace hmh::ui::copy {");
  const labels = {
    polar:strings.polar.route,eight:strings.polar.begin,passage:strings.polar.win,shelf:strings.polar.practice,
    neva:strings.neva.route,seven:strings.neva.begin,night:strings.neva.win,pier:strings.neva.practice,
    inland:strings.australia.route,six:strings.australia.begin,ridge:strings.australia.win,creek:strings.australia.practice,
    shore:strings.miami.route,coast:strings.miami.begin,landed:strings.miami.win,breaker:strings.miami.practice,
    rain:strings.tokyo.route,tour:strings.tokyo.begin,cleared:strings.tokyo.win,canyon:strings.tokyo.practice,
    desert:strings.sahara.route,across:strings.sahara.begin,oasis:strings.sahara.win,practice:strings.sahara.practice,
    destination:strings.journey.route,through:strings.journey.begin,arrived:strings.journey.win,
    ...scalar(q),near:undefined,closeCalls:q.near,...scalar(q.desktop),desktop:undefined,
    keyboard:b.keys,controller:b.pad,action:b.action,brand:p.brand,edition:p.edition,controls:b.controls,settings:c.title,
    home:[q.begin,q.again,q.grip,c.reduce,p.sound,c.title,b.controls,q.desktop.exit],
    settingsList:[c.fov,c.camera_motion,c.head_bob,c.shake,c.fov_kick,c.chromatic_aberration,
      c.motion_blur,c.haptics,p.music,p.effects,p.voice]
  };
  for(const [name,s] of Object.entries(labels)) {
    if (s===undefined) continue;
    if (![s].flat().every(v=>typeof v==="string" && /^[ -~]*$/.test(v))) throw Error("Missing ASCII text "+name);
    const init=Array.isArray(s) ? "[]{"+s.map(v=>JSON.stringify(v)).join(",")+"}" : "="+JSON.stringify(s);
    out.push("inline constexpr const char* "+name+init+";");
  }
  return out.concat("}","").join("\n");
}
