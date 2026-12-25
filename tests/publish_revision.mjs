// Drive the production revision writer and HTTP client against an isolated
// loopback simulator. Python owns the temporary device profile and restarts.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { registerHooks } from "node:module";
import { publishRevision } from "../web/control-panel/src/face_editor/projectRevision.js";

const [, , base, group, name, failure] = process.argv;
assert.match(base, /^http:\/\/127\.0\.0\.1:\d+$/);
const request = globalThis.fetch;
const statuses = [];
globalThis.fetch = async (path, options) => {
  assert.ok(path.startsWith("/api/"));
  const response = await request(base + path, { ...options, redirect: "error" });
  if (options?.method === "POST") statuses.push(response.status);
  return response;
};
registerHooks({
  load(url, context, next) {
    if (!url.endsWith("/src/api.js")) return next(url, context);
    return { shortCircuit: true, format: "module",
      source: "import.meta.env = { DEV: false };\n" + readFileSync(new URL(url), "utf8") };
  },
});
const api = await import("../web/control-panel/src/api.js");
const loading = group === "loading";
const read = loading ? api.loadLoadingScreen : api.loadClockFace;
const upload = loading ? api.uploadLoadingScreenAsset : api.uploadClockFaceAsset;
const save = loading ? api.saveLoadingScreen : api.saveClockFace;
const project = await read(name);
const changed = new Map(["boot.png", "background.png"].map((file, i) => [
  project.objects[i].id, new Blob([readFileSync(new URL("../data/loading/macintosh/" + file, import.meta.url))]),
]));
const publish = publishRevision({
  project, loading, changed,
  upload: (asset, blob) => upload(name, asset, blob, "fresh"),
  commit: json => save(name, json),
});
if (failure === "none") {
  const result = await publish;
  assert.deepEqual(await read(name), result);
  assert.deepEqual(statuses, [200, 200, 200]);
} else {
  await assert.rejects(publish);
  assert.deepEqual(statuses, { first: [400], second: [200, 400], json: [200, 200, 500] }[failure]);
  assert.deepEqual(await read(name), project);
}
