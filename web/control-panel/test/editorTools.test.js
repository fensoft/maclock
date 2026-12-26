import test from "node:test";
import assert from "node:assert/strict";
import { drawLettering, readFont } from "../src/face_editor/lettering.js";

test("bitmap lettering bounds include overhangs and shrink to the physical canvas", () => {
  const calls = [];
  const ctx = {
    measureText: () => ({ actualBoundingBoxLeft: 3, actualBoundingBoxRight: 605,
      actualBoundingBoxAscent: 80, actualBoundingBoxDescent: 20 }),
    scale: (...args) => calls.push(args), fillText: (...args) => calls.push(args),
  };
  const canvas = { getContext: () => ctx };
  drawLettering(canvas, "Italic", "Maclock", 72, "#123456");
  assert.equal(canvas.width, 304);
  assert.equal(canvas.height, 50);
  assert.equal(ctx.fillStyle, "#123456");
  assert.deepEqual(calls, [[0.5, 0.5], ["Maclock", 3, 80]]);
  assert.throws(() => drawLettering(canvas, "Italic", "  ", 8, "#000000"));
});

test("font import checks file and sfnt signature before decoding", async () => {
  await assert.rejects(readFont(new File(["not a font"], "bad.ttf")));
  await assert.rejects(readFont(new File(["OTTO"], "wrong.svg")));
});
