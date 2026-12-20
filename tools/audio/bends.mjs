import assert from "node:assert/strict";

// Read the format-1 MIDI subset printed by our session. The flattened WAVs
// cannot tell a later arranger whether the wire was tuned between frets.
export function checkTake(song,{bars,beatsPerBar,breaks,bendRange}) {
  const division=song.readUInt16BE(12);
  assert(division>0 && !(division&0x8000));
  const length=division*bars*beatsPerBar;
  let pos=8+song.readUInt32BE(4);
  const tracks=new Map();
  for(let i=0;i<song.readUInt16BE(10);++i) {
    assert.equal(song.toString("ascii",pos,pos+4),"MTrk");
    const end=pos+8+song.readUInt32BE(pos+4);
    pos+=8;
    assert(end<=song.length);
    const next=()=>{assert(pos<end); return song[pos++];};
    const variable=()=>{
      let v=0;
      for(let j=0;j<4;++j) {
        const b=next();
        v=v*128+(b&127);
        if(b<128) return v;
      }
      assert.fail("invalid delta");
    };
    let tick=0,status,name;
    const notes=[],wheel=[],controllers=[],sounded=new Set();
    let active=0;
    while(pos<end) {
      const delta=variable();
      if(delta && active) sounded.add(wheel.at(-1)??0);
      tick+=delta;
      if(song[pos]>=128) status=next();
      assert(status);
      if(status===255) {
        const type=next(), n=variable();
        if(type===3) name=song.toString("ascii",pos,pos+n);
        pos+=n;
        status=undefined;
        continue;
      }
      const kind=status>>4, a=next(), b=kind===12||kind===13 ? 0 : next();
      assert(kind<15 && a<128 && b<128);
      if(kind===9 && b) {notes.push([tick,a]); ++active;}
      if(kind===8 || kind===9 && !b) --active;
      if(kind===14) wheel.push((b<<7)+a-8192);
      if(kind===11) controllers.push([a,b]);
    }
    assert.equal(pos,end);
    assert.equal(tick,length,"MIDI part slips at the loop");
    assert(name && !tracks.has(name));
    assert.equal(active,0,"hanging note at the loop");
    tracks.set(name,{notes,wheel,controllers,sounded});
  }
  assert.equal(pos,song.length);
  const lead=tracks.get("Wire");
  assert.deepEqual(lead.controllers.slice(0,4),[[101,0],[100,0],[6,bendRange],[38,0]]);
  const quarter=8192/(2*bendRange);
  for(const target of [quarter,-quarter]) assert(lead.sounded.has(target),"lost quarter tone");
  assert.equal(lead.wheel.at(-1),0,"reset the wheel before the loop");
  const kit=tracks.get("Kit").notes;
  for(const {bar,eighths} of breaks) {
    const from=division*beatsPerBar*(bar-1);
    assert.equal(eighths[0]+eighths[1],4*beatsPerBar);
    const accent=(time,n)=>kit.some(([t,p])=>t===time && p===n);
    assert(accent(from,49) && accent(from+division*eighths[0]/2,51),"missing crash or ride accent");
  }
}
