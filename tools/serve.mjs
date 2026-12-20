import { createServer } from "node:http";
import { readFile, realpath } from "node:fs/promises";
import { extname, resolve, sep } from "node:path";

const types = {
  ".html": "text/html; charset=utf-8", ".js": "text/javascript", ".wav": "audio/wav", ".mjs": "text/javascript",
  ".wasm": "application/wasm", ".json": "application/json", ".css": "text/css",
  ".md": "text/plain; charset=utf-8", ".txt": "text/plain; charset=utf-8", ".png": "image/png"
};

// Mount exactly one prefix at a time. The decoy test must not resolve main's files.
export async function serve({ prefix = "/holdmyhand/", folder = "out/web/site",
                              port = 0, host = "127.0.0.1" } = {}) {
  const root = await realpath(folder);
  const server = createServer(async (request, response) => {
    try {
      const path = decodeURIComponent(new URL(request.url, "http://localhost").pathname);
      if (path.startsWith(prefix) && ["GET", "HEAD"].includes(request.method)) {
        const name = path.slice(prefix.length) || "index.html";
        const file = await realpath(resolve(root, name));
        if (file.startsWith(root + sep)) {
          const body = await readFile(file);
          response.writeHead(200, {
            "content-type": types[extname(file)] ?? "application/octet-stream",
            "content-length": body.length, "cache-control": "no-store"
          }).end(body);
          return;
        }
      }
    } catch { /* Missing files and malformed URLs both return 404. */ }
    response.writeHead(404).end();
  });
  await new Promise((ready, reject) => server.once("error", reject).listen(port, host, ready));
  return { url: `http://${host}:${server.address().port}${prefix}`, server };
}

if (import.meta.main) {
  const { url } = await serve({ port: 8080, host: "localhost" });
  console.log(url);
}
