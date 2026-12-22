import { asset } from "./archive.mjs";
import { arrangement } from "./arrangement.mjs";
import { run, review } from "./settings.mjs";

const { rate, active, stereo, mono, score, clock, room, temple, water, road, wind, city, rain, coast, beach, inland, bush, river, night, shelf, floes, sky, station, home, chute } = arrangement;
const count=score.tiers.length;
const sets=[[score,{stereo,mono}],[temple,water],[road,wind],[city,rain],[coast,beach],[inland,bush],[river,night],[shelf,floes],
  [sky,chute],[station],[home]];
const voices=sets.flatMap(([,bank])=>bank?.mono.clips ?? []);
const step = rate / run.hz, length = review.frames * step;
const horizon = Math.round(rate * clock.lookahead / 1000);
const attack = Math.round(rate * clock.fadeIn);
const startGain = (context, destination) => {
  const gain = context.createGain();
  gain.connect(destination);
  return gain;
};

async function decode(context, file, channels, frames) {
  const buffer = await context.decodeAudioData(await asset("assets/audio/" + file));
  if (buffer.numberOfChannels !== channels || buffer.length !== frames || buffer.sampleRate !== rate)
    throw Error("Unexpected audio format in " + file);
  return buffer;
}

async function split(context,part) {
  const last=part.clips.at(-1);
  // The production MP3 stores two copies of this mono channel for gapless decoding.
  const bank=await decode(context,part.file,part.dualMono?2:1,last.offset+last.frames);
  // Playback-rate automation cannot carry a voice into another clip.
  return part.clips.map(({offset,frames})=>{
    const voice=context.createBuffer(1,frames,rate);
    voice.copyToChannel(bank.getChannelData(0).subarray(offset,offset+frames),0);
    return voice;
  });
}

// Each request owns a PCM file through decode. Serialise that cost with
// the rest of the bank, including the split into one-shot buffers.
async function tracks(context,journey,desert,tokyo,miami,australia,neva,polar,finale) {
  // Shared cue indices refer to prefixes of this list. Decode one
  // continuous stereo bed and keep the short banks in score order.
  // The flight score has three acts sharing one bed and cue bank.
  const plan=finale ? sets : sets.slice(0,[true,journey,desert,tokyo,miami,australia,neva,polar].lastIndexOf(true)+1);
  const banks=plan.map(([,bank])=>bank).filter(Boolean);
  const bedTrack=banks.at(-1).stereo;
  const tiers=plan.flatMap(([song])=>song.tiers);
  const samples=[];
  for(const bank of banks) samples.push(...await split(context,bank.mono));
  const bed=await decode(context,bedTrack.file,2,bedTrack.frames);
  const music=[];
  for(const tier of tiers) {
    const group=[];
    for(const stem of tier.stems) group.push(await decode(context,stem.file,2,tier.loopLength));
    music.push(group);
  }
  return {samples,bed,music,journey,desert,tokyo,miami,australia,neva,polar,finale};
}

// Start the full browser Journey with the current music, then its alternate
// tempi and the next act. Sources already scheduled on the audio clock own
// their buffers. Keep the previous act too for the equal-power crossing.
function touring(context) {
  const banks=sets.map(([,bank])=>bank).filter(Boolean);
  const bed=banks.at(-1).stereo;
  const tiers=sets.flatMap(([song])=>song.tiers);
  const music=[],samples=[];
  let current,previous,priority=[],busy=false,loading=false,bank=0;
  const prints={music,samples,journey:true,frames:bed.frames,focus,idle};
  const group=tier=>tier-tier%count;
  const act=first=>Array.from({length:count},(_,i)=>first+i);

  async function effects() {
    if (loading || prints.bed) return;
    loading=true;
    try {
      while (priority.length && bank<banks.length) {
        samples.push(...await split(context,banks[bank].mono));
        ++bank;
      }
      if (priority.length) prints.bed=await decode(context,bed.file,2,bed.frames);
    } finally { loading=false; }
  }
  function failed(error) { prints.error=error; }
  async function fill() {
    if (busy) return;
    busy=true;
    try {
      for(;;) {
        const i=priority.find(i=>!music[i]);
        if (i===undefined) break;
        const buffers=[];
        for(const stem of tiers[i].stems) {
          buffers.push(await decode(context,stem.file,2,tiers[i].loopLength));
          if(!priority.includes(i)) break;
        }
        if(buffers.length===tiers[i].stems.length && priority.includes(i)) music[i]=buffers;
      }
    } finally { busy=false; }
  }
  function idle() { priority=[]; }
  function focus(tier) {
    if(prints.error) throw prints.error;
    if(priority[0]===tier) return;
    const first=group(tier),next=(first+count)%tiers.length;
    if(first!==current) { previous=current; current=first; }
    priority=[tier,...act(first).filter(i=>i!==tier),next+tier%count,...act(next).filter(i=>i%count!==tier%count)];
    for (let i=0;i<music.length;++i)
      if(music[i] && group(i)!==previous && !priority.includes(i)) music[i]=undefined;
    effects().catch(failed);
    fill().catch(failed);
  }
  return prints;
}

// The packaged app has the files on disk. This context cannot play
// through the speakers. Open the actual output only on the run gesture.
export function prepareSound(journey,desert=false,tokyo=false,miami=false,australia=false,neva=false,polar=false,finale=false) {
  return tracks(new OfflineAudioContext(2,1,rate),journey,desert,tokyo,miami,australia,neva,polar,finale);
}

export async function openSound(runtime,journey=false,desert=false,tokyo=false,miami=false,australia=false,neva=false,polar=false,finale=false) {
  const context = new AudioContext({sampleRate:rate, latencyHint:"interactive"});
  try {
    const ready=runtime.audioBank;
    const [prints]=await Promise.all([
      ready?.journey===journey && ready.desert===desert && ready.tokyo===tokyo && ready.miami===miami &&
      ready.australia===australia && ready.neva===neva && ready.polar===polar && ready.finale===finale ?
        ready : finale && runtime.streamScore ? touring(context) :
        tracks(context,journey,desert,tokyo,miami,australia,neva,polar,finale),
      context.resume()
    ]);
    return new Concert(context,runtime,prints);
  } catch (error) {
    await context.close();
    throw error;
  }
}

class Concert {
  constructor(context, runtime, prints) {
    this.context = context;
    this.runtime = runtime;
    this.prints = prints;
    this.plans = new Map();
    this.faders = { music:1, voice:1, effects:1 };
    this.tier = active;
  }

  setLevel(bus, value) {
    if (!Object.hasOwn(this.faders,bus) || !(value>=0 && value<=1)) throw RangeError("Invalid fader");
    this.faders[bus] = value;
    this.show?.mix[bus].gain.setTargetAtTime(value, this.context.currentTime, clock.fadeIn);
  }

  tempo(tier) {
    const after = this.show?.writable() ?? 0;
    const sample = this.runtime._tempo(tier,after);
    if (sample<0) throw Error(this.runtime.UTF8ToString(this.runtime._runError()));
    this.tier = tier;
    if (this.show) this.show.bars = this.runtime.scoreData;
    return sample;
  }

  live({sample,tier,levels,points}) {
    this.prints.focus?.(tier);
    if (!this.show) {
      // A retry or a new lap can begin inside a different arrangement.
      // Prime the correct first bar before the output claims any samples.
      if (!sample || !this.runtime.scoreData || this.tier!==tier) this.tempo(tier);
      this.show = new Playback(this,sample);
    }
    if (this.tier!==tier) this.tempo(tier);
    this.show.follow(levels,points,sample);
  }

  play(tick,right) {
    this.stop();
    if (!this.plans.has(right)) {
      if (this.runtime._soundPlan(+right)<0) throw Error("Cannot prepare the sound paths");
      this.plans.set(right,this.runtime.soundData);
    }
    if (!tick || !this.runtime.scoreData) this.tempo(this.tier);
    this.show = new Playback(this,Math.round(tick*step),this.plans.get(right));
  }

  position() { return this.show?.tick(); }
  stop() { this.show?.stop(); this.show = undefined; this.prints.idle?.(); }
  resume() { return this.context.resume().then(()=>this); }
  close() { this.stop(); return this.context.close(); }
}

class Playback {
  constructor(owner, first, plan) {
    this.ctx = owner.context;
    this.prints = owner.prints;
    this.sources = new Set();
    this.gate = startGain(this.ctx, this.ctx.destination);
    this.out = startGain(this.ctx, this.gate);
    this.mix = {};
    for (const [bus, gain] of Object.entries(owner.faders)) {
      const fader = this.mix[bus] = startGain(this.ctx, this.out);
      fader.gain.value = gain;
    }
    this.bed = startGain(this.ctx, this.mix.effects);
    this.music = startGain(this.ctx, this.mix.music);
    this.effects = this.reflect(this.mix.effects);
    this.voice = this.reflect(this.mix.voice);
    this.voices = plan?.voices ?? [];
    this.moving = new Map();
    this.serial = 0;
    this.bars = owner.runtime.scoreData;
    this.note = this.bar = 0;
    this.first = first;
    this.epoch = this.ctx.currentTime + (plan?horizon:attack)/rate - first/rate;
    const when = this.epoch + first/rate;
    this.gate.gain.setValueAtTime(0,when);
    this.gate.gain.linearRampToValueAtTime(1,when+clock.fadeIn);
    const curves = [this.music.gain, this.bed.gain, this.out.gain];
    for (let i = Math.floor(first/step); plan && i <= review.frames; ++i) {
      const time = Math.max(when, this.epoch+i/run.hz);
      for (let c=0; c<3; ++c) {
        const value = plan.levels[3*i+c];
        if (i<=first/step) curves[c].setValueAtTime(value,time);
        else curves[c].linearRampToValueAtTime(value,time);
      }
    }
    this.length=this.prints.frames ?? (this.prints.journey ? this.prints.bed.length : length);
    this.pump();
    this.timer = setInterval(() => this.pump(), clock.interval);
  }

  reflect(bus) {
    const input = startGain(this.ctx, bus);
    const filter = this.ctx.createBiquadFilter();
    filter.channelCount = 1;
    filter.channelCountMode = "explicit";
    filter.frequency.value = room.soften;
    input.connect(filter);
    for (const side of ["near","far"]) {
      const delay = this.ctx.createDelay();
      delay.delayTime.value = room[side+"Time"];
      const pan = this.ctx.createStereoPanner();
      pan.pan.value = room[side+"Side"];
      const trim = startGain(this.ctx,bus);
      trim.gain.value = room[side+"Weight"];
      filter.connect(delay).connect(pan).connect(trim);
    }
    return input;
  }

  tick() { return Math.max(this.first, (this.ctx.currentTime-this.epoch)*rate)/step; }
  writable() {
    return Math.max(this.queued, Math.ceil((this.ctx.currentTime-this.epoch)*rate)+horizon);
  }

  source(buffer,target) {
    const node = this.ctx.createBufferSource();
    node.buffer = buffer;
    node.connect(target);
    this.sources.add(node);
    node.onended = () => { node.disconnect(); this.sources.delete(node); };
    return node;
  }

  // The callback only fills a future window. All starts are on the
  // audio clock. A late fill resumes at the correct sample inside a cue.
  pump() {
    const head = Math.max(this.first,Math.ceil((this.ctx.currentTime-this.epoch)*rate));
    const until = this.queued = head + horizon;
    // Attach the continuous bed at its real sample even if the transfer
    // finishes mid-run. A paused or superseded playback has no pump.
    if (this.prints.bed && !this.ambience && head<this.length) {
      this.ambience=true;
      this.source(this.prints.bed,this.bed).start(this.epoch+head/rate,head/rate,(this.length-head)/rate);
    }
    while (this.note<this.voices.length && this.voices[this.note].at<until)
      this.sound(this.voices[this.note++],head);
    while (this.bar<this.bars.length && this.bars[this.bar]<until) {
      const [at,end,n,tier,old] = this.bars.subarray(this.bar,this.bar+5);
      const from = Math.max(at,head);
      if (from<end) {
        const crossing=Math.floor(old/count)!==Math.floor(tier/count);
        const skip=from-at;
        // A partial group would drop a stem or break the crossfade.
        // Retry while this bar is audible, then skip any expired bars.
        const tracks=this.prints.music;
        if(!tracks[tier] || (crossing && !tracks[old-old%count+tier%count]) ||
           (skip<attack && !tracks[old])) break;
        let outgoing=this.music,previous=old;
        if (crossing) {
          this.phrase(n,tier,skip,from,end,0,this.ramp(tier,skip,from,true));
          outgoing=this.ramp(tier,skip,from,false);
          previous=old-old%count+tier%count;
        }
        const entering=crossing ? previous : tier;
        this.phrase(n,entering,skip,from,end,entering===old ? 0 : 1,outgoing);
        if (entering!==old && skip<attack)
          this.phrase(n,old,skip,from,Math.min(at+attack,end),-1,outgoing);
      }
      this.bar+=5;
    }
    if (head>=this.length) clearInterval(this.timer);
  }

  ramp(tier,skip,from,enter) {
    // Resume on the same sample of the equal-power bar. Web Audio
    // interpolates the knots independently of presentation frames.
    const bus=startGain(this.ctx,this.music);
    const width=score.tiers[tier%count].bar;
    const seconds=(width-skip)/rate;
    const n=Math.max(1,Math.ceil(seconds*run.hz));
    const curve=Float32Array.from({length:n+1},(_,i)=>{
      const u=(skip+(width-skip)*i/n)/width;
      return Math.sqrt(enter ? u : 1-u);
    });
    bus.gain.setValueCurveAtTime(curve,this.epoch+from/rate,seconds);
    return bus;
  }

  phrase(n,tier,skip,from,end,fade,destination=this.music) {
    const at = this.epoch + from/rate;
    const pos = (n*score.tiers[tier%count].bar+skip)/rate;
    let bus = destination;
    if (fade && skip<attack) {
      bus = startGain(this.ctx,destination);
      const f = skip/attack;
      bus.gain.setValueAtTime(fade>0?f:1-f,at);
      bus.gain.linearRampToValueAtTime(fade>0?1:0,at+(attack-skip)/rate);
    }
    for (const buffer of this.prints.music[tier])
      this.source(buffer,bus).start(at,pos,(end-from)/rate);
  }

  follow(levels,points,sample) {
    if (this.lastSample===sample) return;
    this.lastSample = sample;
    const now = this.ctx.currentTime;
    const time = Math.max(now,this.epoch+this.first/rate);
    [this.music,this.bed,this.out].forEach((bus,i)=>{
      if (sample===this.first) bus.gain.setValueAtTime(levels[i],time);
      else bus.gain.setTargetAtTime(levels[i],time,clock.fadeIn);
    });
    for(const {serial,id,at,knot} of points) {
      const params = this.moving.get(serial);
      if (params) {
        params.forEach((param,i)=>param.setTargetAtTime(knot[i],time,.5/run.hz));
      } else if (serial>this.serial) {
        // Key each transient to the step that caused it. Avoid replaying
        // ended nodes on a duplicate pose and seek through a late start.
        const part = this.prints.samples[id];
        if (!part) continue;
        this.serial = serial;
        if (knot[5]>=part.length) continue;
        const {node,params} = this.emitter(id);
        const when = time+Math.max(0,at-sample)/rate;
        params.forEach((param,i)=>param.setValueAtTime(knot[i],when));
        this.moving.set(serial,params);
        node.addEventListener("ended",()=>this.moving.delete(serial),{once:true});
        node.start(when,knot[5]/rate);
      }
    }
  }

  emitter(id) {
    const pan = new PannerNode(this.ctx,{panningModel:"HRTF",rolloffFactor:0});
    pan.connect(this[voices[id].bus]);
    const weight = startGain(this.ctx,pan);
    const node = this.source(this.prints.samples[id],weight);
    return {node,params:[pan.positionX,pan.positionY,pan.positionZ,weight.gain,node.playbackRate]};
  }

  sound({id, at, curve},head) {
    const skip = Math.max(0,head-at), i = Math.floor(skip/step)*6;
    if (i+6>=curve.length) return;
    const part = this.prints.samples[id];
    const n = skip%step;
    const value = c => curve[i+c]+(curve[i+6+c]-curve[i+c])*n/step;
    const cursor = curve[i+5]+n*(curve[i+4]+value(4))/2;
    if (cursor>=part.length) return;
    const {node,params} = this.emitter(id);
    const when = this.epoch+(at+skip)/rate;
    params.forEach((p,k)=>p.setValueAtTime(value(k),when));
    for (let j=i+6; j<curve.length; j+=6) {
      const time = this.epoch + at/rate + j/(6*run.hz);
      for(let k=0;k<4;k++) params[k].linearRampToValueAtTime(curve[j+k],time);
      node.playbackRate.setTargetAtTime(curve[j+4],Math.max(when,time-1/run.hz),.5/run.hz);
    }
    node.start(when,cursor/rate);
  }

  stop() {
    clearInterval(this.timer);
    const now = this.ctx.currentTime;
    const gain = this.gate.gain;
    const current = now<this.epoch+this.first/rate ? 0 : gain.value;
    gain.cancelScheduledValues(now);
    gain.setValueAtTime(current,now);
    gain.linearRampToValueAtTime(0,now+clock.fadeIn);
    for (const source of this.sources) source.stop(now+clock.fadeIn);
  }
}
