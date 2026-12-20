// Run locally on a hardware adapter after building the web player.
// Fixed camera path. Compare each moving frame with its settled subpixel
// reference, then measure the change of that error from frame to frame.
import assert from "node:assert/strict";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";

const read = file => JSON.parse(readFileSync("data/" + file + ".json", "utf8"));
const { view: { width, height } } = read("stages");
const { hz } = read("run");
const spec = read("temporal");
const right = process.argv.includes("--right");
const hand = right ? "right" : "left";
const { preroll, first, last, regions } = right ? spec.right : spec;
const { markers } = read("performance");
const cue = right ? markers.exhilaration : markers.shock;
assert(preroll < first && first <= cue && cue <= last);
delete regions._source;
for (const [x, y, w, h] of Object.values(regions))
  assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= width && y + h <= height);
const dest = right ? "out/temporal/right" : "out/temporal";
mkdirSync(dest, { recursive: true });
const browser = await chromium.launch({ args: ["--mute-audio", ...(process.platform === "darwin" ? ["--use-angle=metal"] : [])] });
const { server, url } = await serve();
try {
  const page = await browser.newPage({ viewport: { width, height } });
  const errors = [];
  page.on("console", m => { if (m.type() === "error") errors.push(m.text()); });
  page.on("pageerror", e => errors.push(e.message));
  // The review owns the simulation clock. Hold its frame callback until
  // the test advances the clock, without changing the shipped player.
  await page.addInitScript(() => {
    const raf = requestAnimationFrame.bind(window);
    let draw;
    window.requestAnimationFrame = fn => {
      if (fn.name !== "render" || window.holdMyHand?.scene !== "lookdev") return raf(fn);
      draw = fn;
      window.ready = true;
      return 0;
    };
    window.sample = time => new Promise((resolve, reject) => raf(async () => {
      try { await draw(time); resolve(); } catch (error) { reject(error); }
    }));
  });
  await page.goto(url + "?scene=lookdev&stage=paris&clean=1&hand=" + hand + "&frame=" + preroll);
  await page.waitForFunction(() => window.ready || ["failed","unsupported"].includes(window.holdMyHand?.state));
  const state = await page.evaluate(() => window.holdMyHand);
  assert(state.capabilities && !state.capabilities.isFallbackAdapter, state.message);
  const result = await page.evaluate(async ({ preroll, first, last, cue, hand, regions, hz }) => {
    const canvas = document.querySelector("canvas");
    const ctx = new OffscreenCanvas(canvas.width, canvas.height).getContext("2d", {willReadFrequently:true});
    const key = key => dispatchEvent(new KeyboardEvent("keydown", {key}));
    function capture() {
      ctx.drawImage(canvas,0,0);
      const {data} = ctx.getImageData(0,0,canvas.width,canvas.height);
      const luma = new Uint16Array(data.length/4);
      for (let i=0; i<luma.length; ++i) luma[i] = data[i*4]+2*data[i*4+1]+data[i*4+2];
      return luma;
    }
    const metrics = Object.fromEntries(Object.keys(regions).map(k => [k, { meanAbsolute:0, temporal:0 }]));
    const moving = [];
    const valid = t => {
      if (Math.abs(window.holdMyHand.tick-t) > Number.EPSILON * last * (last-preroll) ||
          window.holdMyHand.hand !== hand || window.holdMyHand.state === "failed") throw Error("Review take mismatch");
    };
    await window.sample(0);
    key(" ");
    let motion, still;
    for (let t=preroll; t<=last; ++t) {
      await window.sample((t-preroll)*1000/hz);
      valid(t);
      if (t>=first) moving[t] = capture();
      if (t===cue) motion = canvas.toDataURL();
    }
    key("Home");
    for (let t=0;t<first;++t) key("ArrowRight");
    let previous;
    for (let t=first; t<=last; ++t) {
      if (t!==first) key("ArrowRight");
      do await window.sample(0); while (!window.holdMyHand.settled && window.holdMyHand.state !== "failed");
      valid(t);
      if (t===cue) still = canvas.toDataURL();
      const frame = capture();
      if (!frame.some(x=>x!==frame[0])) throw Error("Blank reference");
      const residual = new Int16Array(frame.length);
      for (let i=0; i<frame.length; ++i) residual[i] = moving[t][i]-frame[i];
      for (const [name,[x,y,w,h]] of Object.entries(regions)) {
        let abs=0, variance=0;
        for(let row=y; row<y+h; ++row) for(let k=x; k<x+w; ++k) {
          const p = row*canvas.width+k;
          abs += Math.abs(residual[p]);
          if (previous) variance += (residual[p]-previous[p])**2;
        }
        metrics[name].meanAbsolute += abs/(4*w*h*(last-first+1));
        if (previous) metrics[name].temporal += Math.sqrt(variance/(w*h))/(4*(last-first));
      }
      previous = residual;
    }
    return {metrics, motion, still};
  }, {preroll,first,last,cue,hand,regions,hz});
  assert.deepEqual(errors,[]);
  for (const name of ["motion","still"])
    writeFileSync(dest+"/"+name+".png", Buffer.from(result[name].split(",")[1],"base64"));
  console.table(result.metrics);
  writeFileSync(dest+"/metrics.json", JSON.stringify({first,last,hand,cue,adapter:state.capabilities,metrics:result.metrics},null,2)+"\n");
} finally {
  await browser.close();
  server.close();
}
