// Exercise both paths on the same physical adapter, including an input
// between the start of a frame and delivery of its shadows and geometry.
import assert from "node:assert/strict";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";
import { read } from "../../tools/engine/metrics.mjs";

const { url, server } = await serve({ prefix:"/holdmyhand/base-check/" });
const { markers } = read("performance");
const { hz } = read("run");
const errors = [];
let browser;
async function run(mode) {
  const { width, height } = read("stages").view;
  const page = await browser.newPage({ viewport:{width,height} });
  if (mode === "blocked") await page.addInitScript(() => {
    window.Worker = class { constructor() { throw Error("Disabled by browser"); } };
  });
  page.on("console", m => { if (m.type() === "error") errors.push(m.text()); });
  page.on("pageerror", error => errors.push(error.message));
  await page.addInitScript(() => {
    const raf = requestAnimationFrame.bind(window);
    window.requestAnimationFrame = fn => {
      if (fn.name !== "render" || window.holdMyHand?.scene !== "lookdev") return raf(fn);
      window.draw = fn;
      return 0;
    };
  });
  await page.goto(url + "?scene=lookdev&stage=paris&frame=" + markers.shock + "&clean=1&groom=" + mode);
  await page.waitForFunction(() => window.draw || ["failed","unsupported"].includes(window.holdMyHand?.state));
  const report = await page.evaluate(async hz => {
    const state = window.holdMyHand;
    if (!window.draw) throw Error(state.message);
    const key = key => dispatchEvent(new KeyboardEvent("keydown", {key}));
    const shots = [];
    const snap = async () => {
      const canvas = document.querySelector("canvas");
      const ctx = new OffscreenCanvas(canvas.width,canvas.height).getContext("2d");
      ctx.drawImage(canvas,0,0);
      const raw = ctx.getImageData(0,0,canvas.width,canvas.height).data;
      if (!raw.some(x => x !== raw[0])) throw Error("Empty sample");
      const hash = await crypto.subtle.digest("SHA-256",raw);
      shots.push([state.tick,state.hand,state.view,...new Uint8Array(hash)]);
    };
    await draw(0);
    key(" ");
    const dt = 1000 / hz;
    await draw(0);
    await draw(dt);
    await snap();
    const changing = draw(2 * dt);
    key("m");
    key("6");
    await changing;
    await draw(0);
    await snap();
    key("F7");
    key("5");
    do await draw(0); while (!state.settled && state.state !== "failed");
    await snap();
    return { shots, state };
  }, hz);
  await page.close();
  assert.deepEqual(errors, []);
  assert.equal(report.state.groom, mode === "worker" ? mode : "serial");
  assert.equal(report.state.capabilities.isFallbackAdapter, false);
  assert.equal(report.state.state, "paused");
  const [left, right, face] = report.shots;
  assert.deepEqual(left.slice(0,3), [markers.shock+1,"left","eyes"]);
  assert.deepEqual(right.slice(0,3), [markers.shock+2,"right","grip"]);
  assert.deepEqual(face.slice(1,3), ["right","face"]);
  return report.shots;
}
try {
  const args = ["--mute-audio","--enable-gpu"];
  if (process.platform === "darwin") args.push("--use-angle=metal");
  browser = await chromium.launch({ args });
  const reference = await run("serial");
  assert.deepEqual(await run("worker"), reference);
  assert.deepEqual(await run("blocked"), reference);
  console.log("Motion, mid-frame hand swap and settled portrait match on hardware.");
} finally {
  await browser?.close();
  server.close();
}
