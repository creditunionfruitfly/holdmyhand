import { run } from "./settings.mjs";

// The worker owns its WebAssembly instance. Exchange one pose at a time,
// with independent buffers that come back before that sample is drawn.
export async function prepare(runtime,stride,live = false) {
  const worker = new Worker(new URL("./groom-worker.mjs", import.meta.url), { type:"module" });
  let pose, vertices, bounds, shadow, motion, into, extent;
  function request(data, transfer) {
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => reject(Error("Groom timed out")), run.autoplay_seconds * 1000);
      const fail = message => {
        clearTimeout(timer);
        reject(Error(message));
      };
      worker.onerror = event => { event.preventDefault(); fail(event.message); };
      worker.onmessageerror = () => fail("Unreadable groom message");
      worker.onmessage = ({data}) => {
        clearTimeout(timer);
        if (data.error) reject(Error(data.error));
        else resolve(data);
      };
      worker.postMessage(data, transfer);
    });
  }
  try {
    const file = runtime.FS.readFile("/assets/character/her.hair.bin");
    const cores = live ? navigator.hardwareConcurrency : 0;
    const ready = await request({file,cores,stride}, [file.buffer]);
    if (!ready.ready) throw Error("Groom unavailable");
    if (ready.parts) {
      runtime.parts = ready.parts;
      runtime.capture = (at,n,address,bytes) => {
        motion ??= new Uint8Array(n);
        motion.set(runtime.HEAPU8.subarray(at,at+n));
        into = address;
        extent = bytes;
      };
    }
  } catch (error) {
    worker.terminate();
    throw error;
  }
  addEventListener("pagehide", event => { if (!event.persisted) worker.terminate(); });
  runtime.send = (from, bytes, to, size, lo, hi, stride, map, count) => {
    pose ??= new Uint8Array(bytes);
    vertices ??= new Uint8Array(size);
    bounds ??= new Uint8Array(2 * stride);
    shadow ??= new Uint8Array(count);
    // An isolated solver overwrites the guide points. Only copy the
    // shared camera, lamp and scalp header on that path.
    pose.set(runtime.HEAPU8.subarray(from, from + bytes - (extent ?? 0)));
    const timing = !!window.hmhTiming;
    const transfer = [pose.buffer, vertices.buffer, bounds.buffer, shadow.buffer];
    if (motion) transfer.push(motion.buffer);
    runtime.pending = request({ pose, vertices, bounds, shadow, timing, motion },transfer).then(data => {
      ({ pose, vertices, bounds, shadow, motion } = data);
      if (vertices.length !== size || shadow.length !== count || bounds.length !== 2 * stride ||
          pose.length !== bytes) throw Error("Unexpected groom result");
      // Skinning can grow memory. Reacquire the current view after the transfer.
      const heap = runtime.HEAPU8;
      if (motion) heap.set(pose.subarray(pose.length-extent),into);
      heap.set(vertices, to);
      heap.set(bounds.subarray(0, stride), lo);
      heap.set(bounds.subarray(stride), hi);
      heap.set(shadow, map);
      return data.ms;
    });
  };
}
