import assert from "node:assert/strict";

// Read the format-1 MIDI subset printed by our session. The flattened WAVs
// cannot tell a later arranger whether the wire was tuned between frets.
function readParts(song,{bars,beatsPerBar}) {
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
  return {tracks,division,length};
}

export function checkRain(song,score) {
  const {tracks,division,length}=readParts(song,score);
  const voices=["Ribbon","Drops","Glass","Cycle","Pulse","Undertow","Machine","Tin","Toms"];
  assert.equal(tracks.size,voices.length+1);
  for(const name of voices) assert(tracks.get(name)?.notes.length,"missing "+name);
  const {sounded,controllers,wheel}=tracks.get("Ribbon");
  assert.deepEqual(controllers.slice(0,4),[[101,0],[100,0],[6,2],[38,0]]);
  assert(sounded.has(-2048) && sounded.has(2048),"the opening bend and the answering bend");
  assert.equal(wheel.at(-1),0);
  // The machine plays nine groups of four quarters across twelve threes.
  const drum=tracks.get("Machine").notes;
  for(let i=0;i<length;i+=division*4) {
    assert(drum.some(([at,n])=>n===36 && at===i),"lost the accented kick");
    for(const k of [1,3])
      assert(drum.some(([at,n])=>n===38 && Math.round(at/division)===i/division+k),"lost the backbeat");
  }
}

export function checkCoast(song,score) {
  const {tracks,division,length}=readParts(song,score);
  const names=["Radio","Reef","Mirage","Skiff","Jet","Sub","Clave","Tumba","Shaker","Snap"];
  assert.equal(tracks.size,names.length+1);
  for(const name of names) assert(tracks.get(name)?.notes.length,"missing "+name);
  const {sounded,controllers,wheel}=tracks.get("Radio");
  assert.deepEqual(controllers.slice(0,4),[[101,0],[100,0],[6,2],[38,0]]);
  assert(sounded.has(-2048) && sounded.has(2048) && wheel.at(-1)===0,"unresolved brass bend");
  // Four full 3-2 cycles plus the three-side turnaround.
  const pattern=[];
  for(let t=0;t<length;t+=8*division)
    for(const slot of [0,3,6,10,12]) {
      const onset=t+slot*division/2;
      if(onset<length) pattern.push([onset,75]);
    }
  assert.deepEqual(tracks.get("Clave").notes.map(n=>n.slice(0,2)),pattern,"broken clave");
}

export function checkTake(song,score) {
  const {breaks,bendRange,beatsPerBar}=score;
  const {tracks,division}=readParts(song,score);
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

// Six two-bar cells. The wheel crosses the bar line and the long
// downward pickups on the lap steel must be present while a note sounds.
export function checkCreek(song,score) {
  const {tracks,division,length}=readParts(song,score);
  const voices=["Slide","Fence","Tank","Box","Growl","Heel","Tread","Brush","Rack","Rail"];
  assert.equal(tracks.size,voices.length+1);
  for(const name of voices) assert(tracks.get(name)?.notes.length,"missing "+name);
  const {sounded,controllers,wheel}=tracks.get("Slide");
  assert.deepEqual(controllers.slice(0,4),[[101,0],[100,0],[6,2],[38,0]]);
  assert(sounded.has(-8192) && sounded.has(6144) && wheel.at(-1)===0,"missing steel slide");
  const pattern=[];
  for(let bar=0;bar<length;bar+=2*score.beatsPerBar*division)
    for(const accent of [0,3,6,8,10]) pattern.push([bar+accent*division/2,76]);
  assert.deepEqual(tracks.get("Rail").notes,pattern,"stock gate rhythm");
}

// The copper beat alternates two broad accents and three narrow ones.
// Test the wheel while the viola sounds, including the initial scoop.
export function checkNeva(song,score) {
  const {tracks,division}=readParts(song,score);
  const voices=["Viola","Horns","Chimes","Fiddle","Cello","Gusli","Contrabass","Kettles","Rope","Hinge","Roll"];
  assert.equal(tracks.size,voices.length+1);
  for(const name of voices) assert(tracks.get(name)?.notes.length,"missing "+name);
  const {sounded,controllers,wheel}=tracks.get("Viola");
  assert.deepEqual(controllers.slice(0,4),[[101,0],[100,0],[6,2],[38,0]]);
  assert(sounded.has(-1311) && Math.max(...sounded)>0 && wheel.at(-1)===0,"missing viola scoop or release");
  const pattern=[];
  const width=division*score.beatsPerBar;
  for(let bar=0;bar<score.bars;++bar) {
    const accents=bar%2 ? 3 : 2;
    for(let i=0;i<accents;++i) pattern.push([bar*width+i*width/accents,77]);
  }
  assert.deepEqual(tracks.get("Hinge").notes,pattern,"bridge accents");
}

// The thin lead blooms from a flat initial contact. The stick inverts
// its 5+4+3 grouping on the following bar, at all three tempos.
export function checkPolar(song,score) {
  const {tracks,division}=readParts(song,score);
  const voices=["Glass","Felt","Vibes","Choir","Violin","Cello","Marimba","Deep","Drum","Rim","Flake"];
  assert.equal(tracks.size,voices.length+1);
  for(const name of voices) assert(tracks.get(name)?.notes.length,"missing "+name);
  const {sounded,controllers,wheel}=tracks.get("Glass");
  assert.deepEqual(controllers.slice(0,4),[[101,0],[100,0],[6,2],[38,0]]);
  assert(sounded.has(-512) && Math.max(...sounded)>0 && wheel.at(-1)===0,"missing glass inflection");
  const pattern=[];
  for(let b=0;b<score.bars;++b) {
    const sixteenths=b%2 ? [0,3,7] : [0,5,9];
    for(const pos of sixteenths) pattern.push([division*(b*score.beatsPerBar+pos/4),75]);
  }
  assert.deepEqual(tracks.get("Rim").notes,pattern,"inverted stick rhythm");
}

// The three acts share a bar clock. Check the performed accents and
// actual reprise against the opening session, including its grace notes.
export function checkDescent(song,score,opening) {
  const {tracks,division}=readParts(song,score);
  const choir=["Soprano","Alto","Tenor","Basso"];
  const voices={
    sky:["Horns","Viola","Glass","Harp","Violin","Cello","Contrabass","Trombones","Kettle","Pulse","Rope","Wash"],
    station:[...choir,"Glass","Celesta","Bowl","Strings","Sub","Pulse","Beacon","Toms"],
    return:["Horns","Reeds","Violin","Harp",...choir,"Cello","Contrabass","Kettle","Wash","Rope","Pulse"]
  }[score.stage];
  assert.equal(tracks.size,voices.length+1);
  for(const name of voices) assert(tracks.get(name)?.notes.length,"missing "+name);
  if(score.stage==="return") {
    const paris=readParts(opening,score);
    const openingNotes=paris.tracks.get("Bellows").notes;
    const bar=(notes,d)=>notes.filter(([t])=>t<d*score.beatsPerBar).map(([,n])=>n);
    assert.deepEqual(bar(tracks.get("Reeds").notes,division),bar(openingNotes,paris.division),"the Seine melody");
  } else {
    const {sounded,wheel}=tracks.get("Glass");
    assert(sounded.has(-512) && Math.max(...sounded)>0 && wheel.at(-1)===0,"ice inflection");
  }
  const pattern=[];
  for(let b=0;b<score.bars;++b) {
    const attacks=score.stage==="sky" ? [0,3,6,8,10] :
      score.stage==="station" ? [0,3,6,9] : b%4===3 ? [0,2,4,6,8,10] : [0,3,6,9];
    for(const pos of attacks) pattern.push(division*(b*score.beatsPerBar+pos/4));
  }
  const line=tracks.get(score.stage==="station" ? "Beacon" : "Rope");
  assert.deepEqual(line.notes.map(([t])=>t),pattern,"flight accents");
}
