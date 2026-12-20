import { run } from "./settings.mjs";

// The worker owns its WebAssembly instance. Exchange one pose at a time,
// with independent buffers that come back before that sample is drawn.
export async function prepare(runtime) {
  const worker = new Worker(new URL("./groom-worker.mjs", import.meta.url), { type:"module" });
  let pose, vertices, bounds, shadow;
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
    if (!(await request({ file }, [file.buffer])).ready) throw Error("Groom unavailable");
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
    pose.set(runtime.HEAPU8.subarray(from, from + bytes));
    const timing = !!window.hmhTiming;
    runtime.pending = request({ pose, vertices, bounds, shadow, timing },
      [pose.buffer, vertices.buffer, bounds.buffer, shadow.buffer]).then(data => {
      ({ pose, vertices, bounds, shadow } = data);
      if (vertices.length !== size || shadow.length !== count || bounds.length !== 2 * stride ||
          pose.length !== bytes) throw Error("Unexpected groom result");
      // Skinning can grow memory. Reacquire the current view after the transfer.
      const heap = runtime.HEAPU8;
      heap.set(vertices, to);
      heap.set(bounds.subarray(0, stride), lo);
      heap.set(bounds.subarray(stride), hi);
      heap.set(shadow, map);
      return data.ms;
    });
  };
}
