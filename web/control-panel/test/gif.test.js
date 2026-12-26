import test from "node:test";
import assert from "node:assert/strict";
import { parseGif, atlasLayout, frameAt, scheduleFrames } from "../src/face_editor/gif.js";

const header = [71,73,70,56,57,97, 2,0,1,0, 128,0,0, 0,0,0,255,255,255];
const frame = (x, delay, packed, color) => [
  33,249,4,packed,delay,0,0,0, 44,x,0,0,0,1,0,1,0,0, 2,2,68 + 8 * color,1,0,
];
const bytes = Uint8Array.from([...header, ...frame(0, 12, 8, 0), ...frame(1, 23, 13, 1), 59]);

test("GIF parser retains palette, transparency, offsets, disposal and variable timing", () => {
  const { width, height, frames } = parseGif(bytes);
  assert.deepEqual([width, height], [2, 1]);
  assert.deepEqual(frames.map(f => [f.x, f.disposal, f.delay]), [[0, 2, 120], [1, 3, 230]]);
  const second = frames[1].bytes;
  assert.equal(second[6], 1);
  assert.equal(second[22] & 1, 1);
  assert.equal(second[28], 0);
  assert.equal(second.at(-1), 59);
  assert.throws(() => parseGif(bytes.slice(0, -2)));
  assert.throws(() => parseGif(Uint8Array.from([...header, ...frame(4, 10, 0, 0), 59])));
  assert.throws(() => parseGif(Uint8Array.from([...header, 59])));
});

test("GIF resampling and bounded atlas match firmware playhead", () => {
  const schedule = scheduleFrames(Array.from({ length: 100 }, () => ({ delay: 50 })));
  assert.ok(schedule.length <= 32);
  assert.equal(schedule.reduce((sum, frame) => sum + frame.delay, 0), 5000);
  const { width, height, columns, rows } = atlasLayout(1920, 1080, 32);
  assert.ok(width * columns <= 2048 && height * rows <= 2048 && width * height * columns * rows <= 120000);
  assert.ok(columns * rows >= 32);
  const sprite = { columns: 2, delays_ms: [100, 200, 300] };
  assert.deepEqual([0,99,100,299,300,599,600].map(ms => frameAt(sprite, ms)), [0,0,1,1,2,2,0]);
});

test("GIF compositing applies disposal after drawing, including restoring previous pixels", async t => {
  const calls = [];
  const previous = globalThis.document;
  t.after(() => { if (previous) globalThis.document = previous; else delete globalThis.document; });
  globalThis.document = {
    createElement() {
      return {
        getContext: () => ({
          drawImage: (...args) => calls.push(args.length === 3 ? "frame" : "atlas"),
          clearRect: () => calls.push("clear"),
          getImageData: () => { calls.push("save"); return {}; },
          putImageData: () => calls.push("restore"),
        }),
        toDataURL: () => "data:image/png;base64,",
      };
    },
  };
  const { makeAtlas } = await import("../src/face_editor/gif.js");
  const result = await makeAtlas(new Blob([bytes]), async src => ({ src }), new AbortController().signal);
  assert.deepEqual(calls, ["frame", "atlas", "clear", "save", "frame", "atlas", "restore"]);
  assert.deepEqual(result.sprite.delays_ms, [120, 230]);
  assert.match(result.image.src, /^data:image\/png/);
  assert.deepEqual(scheduleFrames([{ delay: 100 }, { delay: 20 }]).map(f => f.index), [0,1]);
});
