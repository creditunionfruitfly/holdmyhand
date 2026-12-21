import assert from "node:assert/strict";
import { chromium } from "playwright";
import { serve } from "../../tools/serve.mjs";

// Run after the web build. All samples are measured inside a muted browser.
const { url, server } = await serve({ prefix: "/holdmyhand/base-check/" });
let browser;
try {
  const software = process.argv.includes("--software");
  browser = await chromium.launch({ args: ["--mute-audio", ...(software ? [
    "--enable-unsafe-webgpu", "--use-webgpu-adapter=swiftshader", "--enable-features=Vulkan",
    "--use-angle=swiftshader", "--enable-gpu", "--enable-unsafe-swiftshader", "--use-vulkan=swiftshader"
  ] : process.platform === "darwin" ? ["--use-angle=metal"] : [])] });
  const page = await browser.newPage({ viewport: { width: 512, height: 288 } });
  const errors = [], prints = [];
  page.on("pageerror", e => errors.push(e.message));
  page.on("console", m => { if (m.type() === "error") errors.push(m.text()); });
  page.on("request", r => { if (/\.wav(?:\.dfl)?$/.test(r.url())) prints.push(r.url()); });
  await page.goto(url + "?scene=lookdev&stage=paris&frame=0&clean=1" + (software ? "&smoke=1" : ""));
  await page.waitForFunction(() => holdMyHand.settled || ["failed","unsupported"].includes(holdMyHand.state),
    undefined, { timeout: 180_000 });
  assert.equal(await page.evaluate(() => holdMyHand.state), "paused");
  assert.deepEqual(prints, []);
  await page.mouse.click(10, 10);
  const report = await page.evaluate(async () => {
    const { openSound } = await import("./sound.mjs");
    const { arrangement } = await import("./arrangement.mjs");
    const { review, run } = await import("./settings.mjs");
    const music = await openSound(window.Module);
    const ctx = music.context, { active, score, rate } = arrangement;
    const stride = rate / run.hz;
    const end = review.frames * stride;
    const listen = async (tick, right) => {
      music.play(tick,right);
      const stream = music.show;
      const start = music.position();
      const next = stream.bars[1];
      const switchAt = music.tempo(score.tiers.length-1);
      const meter = ctx.createAnalyser();
      const samples = new Float32Array(meter.fftSize);
      stream.gate.connect(meter);
      let peak = 0;
      while (music.position() < tick + run.hz) {
        await new Promise(r => setTimeout(r, arrangement.clock.interval));
        meter.getFloatTimeDomainData(samples);
        for (const v of samples) peak = Math.max(peak,Math.abs(v));
      }
      music.stop();
      return { start, switchAt, next, peak, scheduled:stream.note, voices:stream.voices.length };
    };
    const left = await listen(0,false);
    const right = await listen(review.cues.slide,true);
    music.setLevel("voice",0);
    music.play(review.frames-1,false);
    const last = music.tempo(0);
    await music.close();
    return { left, right, slide:review.cues.slide, last, end, bar:score.tiers[active].bar,
      files:2+score.tiers.reduce((n,t) => n+t.stems.length,0), state:ctx.state };
  });
  assert.equal(report.left.start,0);
  assert.equal(report.left.switchAt,report.bar);
  assert.equal(report.right.start,report.slide);
  assert(report.right.switchAt > report.right.next && report.right.switchAt < report.end);
  assert.equal(report.last,report.end);
  assert.equal(report.state,"closed");
  assert.equal(report.left.voices,report.right.voices);
  for (const take of [report.left,report.right]) {
    assert(take.scheduled > 0 && take.scheduled < take.voices);
    assert(take.peak > 0 && take.peak < 1);
  }
  assert.equal(prints.length,report.files);
  assert(prints.every(path => path.startsWith(url+"assets/audio/")));
  if (!software) {
    // The clean view can be toggled even while the camera is pinned.
    if (await page.isHidden("#settings")) await page.keyboard.press("h");
    await page.click("#settings");
    await page.locator("#mixer select").nth(1).selectOption({index:1});
    await page.locator("#mixer input").first().fill("0.5");
    await page.click("#settings");
    await page.click("#listen");
    await page.waitForFunction(() => holdMyHand.audio === "enabled" && holdMyHand.tick > 0);
    await page.keyboard.press("Space");
    await page.waitForFunction(() => holdMyHand.state === "paused");
    assert.equal(await page.evaluate(() => holdMyHand.hand), "right");
    await page.keyboard.press("F6");
    await page.waitForFunction(t => holdMyHand.tick === t,report.slide);
    await page.click("#clean");
    assert(await page.isHidden("#transport"));
    await page.keyboard.press("h");
    await page.click("#listen");
    await page.waitForFunction(() => holdMyHand.audio === "off");
    await page.emulateMedia({ reducedMotion:"reduce" });
    await page.goto(url + "?scene=lookdev");
    await page.waitForFunction(() => window.holdMyHand?.state === "paused");
    assert(await page.isHidden("#listen"));
  }
  assert.deepEqual(errors,[]);
  console.log(report);
} finally {
  await browser?.close();
  server.close();
}
