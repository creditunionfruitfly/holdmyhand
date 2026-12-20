import { arrangement } from "./arrangement.mjs";
import { run, review } from "./settings.mjs";

const { rate, active, stereo, mono, score, clock, room } = arrangement;
const step = rate / run.hz, length = review.frames * step;
const horizon = Math.round(rate * clock.lookahead / 1000);
const attack = Math.round(rate * clock.fadeIn);
const startGain = (context, destination) => {
  const gain = context.createGain();
  gain.connect(destination);
  return gain;
};

async function decode(context, file, channels, frames) {
  const response = await fetch(new URL("./assets/audio/" + file, import.meta.url));
  if (!response.ok) throw Error("Missing audio print " + file);
  const buffer = await context.decodeAudioData(await response.arrayBuffer());
  if (buffer.numberOfChannels !== channels || buffer.length !== frames || buffer.sampleRate !== rate)
    throw Error("Unexpected audio format in " + file);
  return buffer;
}

export async function openSound(runtime) {
  const context = new AudioContext({sampleRate:rate, latencyHint:"interactive"});
  try {
    const last = mono.clips.at(-1);
    const [bank, bed, music] = await Promise.all([
      decode(context, mono.file, 1, last.offset + last.frames),
      decode(context, stereo.file, 2, stereo.frames),
      Promise.all(score.tiers.map(tier =>
        Promise.all(tier.stems.map(s => decode(context, s.file, 2, tier.loopLength))))),
      context.resume()
    ]);
    // Rate automation can never carry a sound into the adjacent clip.
    const samples = mono.clips.map(({offset, frames}) => {
      const part = context.createBuffer(1, frames, rate);
      part.copyToChannel(bank.getChannelData(0).subarray(offset, offset + frames), 0);
      return part;
    });
    return new Concert(context, runtime, {samples, bed, music});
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
    if (!this.show) {
      if (!sample || !this.runtime.scoreData) this.tempo(tier);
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
  stop() { this.show?.stop(); this.show = undefined; }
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
    this.source(this.prints.bed,this.bed).start(when, first/rate, (length-first)/rate);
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
    while (this.note<this.voices.length && this.voices[this.note].at<until)
      this.sound(this.voices[this.note++],head);
    while (this.bar<this.bars.length && this.bars[this.bar]<until) {
      const [at,end,n,tier,old] = this.bars.subarray(this.bar,this.bar+5);
      const from = Math.max(at,head);
      if (from<end) {
        this.phrase(n,tier,from-at,from,end,tier===old ? 0 : 1);
        if (tier!==old && from<at+attack)
          this.phrase(n,old,from-at,from,Math.min(at+attack,end),-1);
      }
      this.bar+=5;
    }
    if (head>=length) clearInterval(this.timer);
  }

  phrase(n,tier,skip,from,end,fade) {
    const at = this.epoch + from/rate;
    const pos = (n*score.tiers[tier].bar+skip)/rate;
    let bus = this.music;
    if (fade && skip<attack) {
      bus = startGain(this.ctx,this.music);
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
        this.serial = serial;
        const part = this.prints.samples[id];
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
    pan.connect(this[mono.clips[id].bus]);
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
