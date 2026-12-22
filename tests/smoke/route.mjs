// Operate only the standard pad axes and buttons. Both timing and deterministic
// checks follow the HUD from the last Paris crossing into the second stage.
export function drive({boundary,paris,pad,buttons,clocked}) {
  const stick={index:0,connected:true,mapping:"standard",axes:[0,0],
    buttons:buttons.map(()=>({pressed:false}))};
  let course=0,pressed=-1;
  const poll=s=>{
    let x=0,key="";
    if(s?.state==="running") {
      if(!s.course) { course=0; pressed=-1; }
      if(((s.origin??1)===1 || s.lap>1) && s.passed<boundary) {
        for(const [a,b,d] of paris.smoke.steer)
          if(s.course>=a && s.course<b) x=s.mirrored?-d:d;
        for(const action of ["jump","slide"])
          if(course<paris.smoke[action] && s.course>=paris.smoke[action]) key=action;
      } else if(s.visible) {
        const left=0,right=1,jump=2,slide=4; // run::Cue
        x=s.cue===left ? -1 : s.cue===right ? 1 : 0;
        if((s.cue===jump || s.cue===slide) && pressed!==s.passed) {
          const move=s.cue===jump?"jump":"slide";
          const clip=paris[move];
          if(s.countdown<=clip[2]-clip[0]) { key=move; pressed=s.passed; }
        }
      }
      course=s.course;
    }
    return {x,key};
  };
  // The touch smoke reads the same intentions, then delivers real browser
  // contacts. In that mode leave both the gamepad API and bindings alone.
  if (clocked==="touch") { window.nextTouch=poll; return; }
  if(clocked) {
    window.journeyStep=()=>{
      const {x,key}=poll(window.holdMyHand);
      return window.frame(key,x);
    };
  } else Object.defineProperty(navigator,"getGamepads",{value:()=>{
    const {x,key}=poll(window.holdMyHand);
    stick.axes[0]=x;
    stick.buttons.forEach((b,i)=>{b.pressed=i===pad[key];});
    return [stick];
  }});
}

export async function player(page,read,clocked=false) {
  const {pad,buttons}=read("input");
  await page.addInitScript(drive,{boundary:read("hazards").placements.length,
    paris:read("run").paris,pad,buttons,clocked});
}
