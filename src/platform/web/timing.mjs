// Only staged by a local timing build. The game owns this device.
// Measure the commands submitted for this shot without changing RaySynapse.
export function attach(device, budget) {
  const count = 2 * budget.webPasses.length;
  const size = BigUint64Array.BYTES_PER_ELEMENT * count;
  const pool = [], frames = [], jobs = new Set(), errors = [];
  const make = () => ({
    set: device.createQuerySet({ type: "timestamp", count }),
    gpu: device.createBuffer({ size, usage: GPUBufferUsage.QUERY_RESOLVE | GPUBufferUsage.COPY_SRC }),
    cpu: device.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ })
  });
  const pending = new WeakMap();
  const encoder = device.createCommandEncoder.bind(device);
  const submit = device.queue.submit.bind(device.queue);
  let frame;

  device.createCommandEncoder = options => {
    const out = encoder(options);
    if (!frame) return out;
    let pair, index = 0;
    for (const kind of ["beginRenderPass","beginComputePass"]) {
      const open = out[kind].bind(out);
      out[kind] = (descriptor = {}) => {
        if (descriptor.timestampWrites || index >= count)
          throw Error("Unexpected timestamp slots in the Paris pipeline");
        const label = descriptor.label;
        if (label !== budget.webPasses[index/2]) throw Error("Unexpected pass " + label);
        pair ??= pool.pop() ?? make();
        return open({ ...descriptor, timestampWrites: { querySet: pair.set,
          beginningOfPassWriteIndex: index++, endOfPassWriteIndex: index++ } });
      };
    }
    const finish = out.finish.bind(out);
    out.finish = options => {
      if (!pair) return finish(options);
      if (index !== count) throw Error("Incomplete frame");
      out.resolveQuerySet(pair.set,0,count,pair.gpu,0);
      out.copyBufferToBuffer(pair.gpu,0,pair.cpu,0,size);
      const buffer = finish(options);
      pending.set(buffer,pair);
      return buffer;
    };
    return out;
  };

  async function read(pair,row) {
    await pair.cpu.mapAsync(GPUMapMode.READ);
    try {
      const ticks = new BigUint64Array(pair.cpu.getMappedRange());
      const ms = (from,to) => Number(ticks[to] - ticks[from])/1e6;
      row.passes = budget.webPasses.map((_,i) => ms(i*2,i*2+1));
      // The Metal driver can overlap work. Never sum inclusive pass spans.
      row.gpu = ms(0,count-1);
      if (!(row.gpu > 0) || row.passes.some(n => n < 0))
        throw Error("Invalid timestamp order");
    } finally {
      pair.cpu.unmap();
      pool.push(pair);
    }
  }
  device.queue.submit = buffers => {
    submit(buffers);
    for (const buffer of buffers) {
      const pair = pending.get(buffer);
      if (!pair) continue;
      pending.delete(buffer);
      if (!frame || frame.submitted !== undefined) throw Error("Unexpected frame submission");
      frame.submitted = performance.now();
      const job = read(pair,frame).catch(e => errors.push(e.message)).finally(() => jobs.delete(job));
      jobs.add(job);
    }
  };
  return {
    begin(tick,playing) {
      if (playing && tick > 0) frame = { tick, ms: performance.now() };
    },
    end(cpu, worker) {
      if (!frame) return;
      if (!frame.submitted || cpu.length !== budget.cpuPasses.length) throw Error("Incomplete frame record");
      if (worker !== undefined) frame.worker = worker;
      frame.cpu = Array.from(cpu);
      frames.push(frame);
      frame = null;
    },
    async report() {
      await Promise.all([...jobs]);
      if (errors.length) throw Error(errors[0]);
      return frames;
    }
  };
}
