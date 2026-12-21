// A virtual standard pad and an exact clock outside the compiled player.
// Deliberately keep the normal DOM, poll, worker, presentation and score paths.
export function install({hz,paris,pad,buttons}) {
  const raf=requestAnimationFrame.bind(window);
  window.requestAnimationFrame=fn=>{
    if(fn.name!=="draw" || window.holdMyHand?.scene!=="play") return raf(fn);
    window.paint=fn;
    return 0;
  };
  const stick={index:0,axes:[0,0],connected:true,mapping:"standard",
    buttons:buttons.map(()=>({pressed:false}))};
  Object.defineProperty(navigator,"getGamepads",{value:()=>stick.connected?[stick]:[]});
  let time=0;
  window.frame=async (key="",axis=0)=>{
    stick.connected=key!=="disconnect";
    stick.axes[0]=axis;
    stick.buttons.forEach((b,i)=>{ b.pressed=i===pad[key]; });
    const old=holdMyHand.tick, lap=holdMyHand.lap;
    const running=holdMyHand.state==="running";
    await window.paint(time++*1000/hz);
    const s=window.holdMyHand;
    if(s.message) throw Error(s.message);
    if(running && s.state==="running" && key!=="restart" && s.lap===lap && s.tick!==old+1)
      throw Error("Expected one new simulation tick");
    return {...s};
  };
  // Inputs are read off the course clock. No direct action or state setter.
  const {steer,jump,slide}=paris.smoke;
  let last=0;
  window.playStep=async (precision=false)=>{
    const {course,mirrored}=window.holdMyHand;
    if(!course) last=0;
    let x=0;
    for(const [a,b,direction] of precision?[...steer,paris.brush]:steer)
      if(course>=a && course<b) x=direction;
    const pressed=at=>last<at && course>=at;
    const key=pressed(jump)?"jump":pressed(slide)?"slide":"";
    last=course;
    return window.frame(key,mirrored?-x:x);
  };
}

export async function configure(page,read) {
  const {hz,paris}=read("run");
  const {pad,buttons}=read("input");
  await page.addInitScript(install,{hz,paris,pad,buttons});
}

export async function load(page,url) {
  await page.goto(url);
  await page.waitForFunction(()=>window.paint || window.holdMyHand?.message);
  return page.evaluate(async ()=>{
    if(window.holdMyHand.message) throw Error(holdMyHand.message);
    do { await window.frame(); } while(!holdMyHand.settled);
    return holdMyHand;
  });
}
