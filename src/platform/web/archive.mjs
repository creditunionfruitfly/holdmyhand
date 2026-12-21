// Desktop review and local builds read the original bytes. Pages assembly
// appends an index of decoded sizes for files that benefit from deflate.
// The distinct suffix keeps caches and static hosting content encodings
// independent of this transport.
const sizes = Object.create(null);

export async function unpack(response, path, size) {
  if (!response.ok || !response.body) throw Error("Missing player asset " + path);
  if (size === undefined) return response.arrayBuffer();
  if (!Number.isSafeInteger(size) || size <= 0) throw Error("Invalid asset size " + path);
  const bytes = new Uint8Array(size);
  const reader = response.body.pipeThrough(new DecompressionStream("deflate")).getReader();
  let cursor = 0;
  for (;;) {
    const { value, done } = await reader.read();
    if (done) break;
    if (value.length > bytes.length - cursor) {
      await reader.cancel();
      throw Error("Oversized asset " + path);
    }
    bytes.set(value, cursor);
    cursor += value.length;
  }
  if (cursor !== bytes.length) throw Error("Short asset " + path);
  return bytes.buffer;
}

export async function asset(path) {
  const size = sizes[path];
  const target = new URL(path + (size === undefined ? "" : ".dfl"), import.meta.url);
  return unpack(await fetch(target), path, size);
}
