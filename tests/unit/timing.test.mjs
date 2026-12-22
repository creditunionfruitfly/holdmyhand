import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { attach } from "../../src/platform/web/timing.mjs";
const budget = JSON.parse(readFileSync("data/performance-budget.json"));

// Only the timing build imports this module. Simulate asynchronous
// timestamp readbacks in reverse order, with overlapping pass spans.
test("command timing follows its submission and releases each mapped buffer", async () => {
  globalThis.GPUBufferUsage = { QUERY_RESOLVE:1, COPY_SRC:2, COPY_DST:4, MAP_READ:8 };
  globalThis.GPUMapMode = { READ:1 };
  const waiting = [], writes = [];
  let unmapped = 0, submissions = 0, allocated = 0;
  const device = {
    createQuerySet({count}) { allocated++; return new BigUint64Array(count); },
    createBuffer({size}) {
      const bytes = new ArrayBuffer(size);
      return {
        data:new BigUint64Array(bytes),
        mapAsync:() => new Promise(r => waiting.push(r)),
        getMappedRange:() => bytes,
        unmap:() => unmapped++
      };
    },
    createCommandEncoder:() => ({
      beginRenderPass({timestampWrites}) { writes.push(timestampWrites); },
      beginComputePass() {},
      resolveQuerySet(ticks,first,n,to) { to.data.set(ticks.subarray(first,first+n)); },
      copyBufferToBuffer(a,i,b) { b.data.set(a.data); },
      finish:() => ({})
    }),
    queue: { submit() { submissions++; } }
  };
  const probe = attach(device,budget);
  const frame = (t,active) => {
    probe.begin(t,active);
    const encoder = device.createCommandEncoder();
    for (const label of budget.webPasses) encoder.beginRenderPass({label});
    for (const entry of writes.splice(0)) {
      if (!active) { assert.equal(entry,undefined); continue; }
      const {querySet,beginningOfPassWriteIndex:a,endOfPassWriteIndex:b} = entry;
      querySet[a]=BigInt(a)*1000000n;
      querySet[b]=BigInt(b+t)*1000000n;
    }
    device.queue.submit([encoder.finish()]);
    probe.end(budget.cpuPasses.map(()=>t));
  };
  frame(0,false);
  frame(2,true);
  frame(3,true);
  assert.equal(allocated,2);
  for (const done of waiting.splice(0).reverse()) done();
  const records = await probe.report();
  assert.deepEqual(records.map(r=>r.gpu),[7,8]);
  assert.deepEqual(records[0].passes,[3,3,3]);
  assert.equal(records[1].cpu[0],3);
  assert.equal(unmapped,2);
  frame(4,true);
  waiting.pop()();
  await probe.report();
  assert.equal(allocated,2);
  assert.equal(unmapped,3);
  assert.equal(submissions,4);
  probe.begin(5,true);
  assert.throws(()=>device.createCommandEncoder().beginRenderPass({label:"unknown"}),/Unexpected pass/);
  delete globalThis.GPUBufferUsage;
  delete globalThis.GPUMapMode;
});
