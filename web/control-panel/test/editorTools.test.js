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

import { generateFace, designFace } from "../src/face_editor/generator.js";
import { projectError } from "../src/face_editor/projectContract.js";

test("generator is offline by default and understands localized intent", async t => {
  t.mock.method(globalThis, "fetch", () => assert.fail("unexpected network"));
  const face = await generateFace("Cadran sombre bleu avec météo, date et secondes");
  assert.equal(projectError(face, false), "");
  assert.equal(face.background, "#101820");
  assert.ok(face.objects.some(layer => layer.template === "{time_seconds}"));
  assert.ok(face.objects.some(layer => layer.template === "{weather}"));
  assert.ok(face.objects.some(layer => layer.template === "{date}"));
  const analog = await generateFace("analogico con temperatura");
  assert.equal(analog.objects.filter(layer => layer.angle).length, 2);
});

test("generator endpoint gets only the request and a constrained design vocabulary", async t => {
  t.mock.method(globalThis, "fetch", async (url, options) => {
    assert.equal(url, "https://example.test/generate");
    assert.equal(options.credentials, "omit");
    assert.equal(options.redirect, "error");
    assert.equal(JSON.parse(options.body).prompt, "morning");
    return Response.json({ layout: "digital", background: "#001122", fields: ["date"] });
  });
  const result = await generateFace("morning", "https://example.test/generate");
  assert.equal(result.background, "#001122");
  await assert.rejects(generateFace("test", "https://user:pass@example.test"));
  await assert.rejects(generateFace("test", "javascript:void(0)"));
  assert.throws(() => designFace({ layout: "evil", fields: [] }));
  assert.throws(() => designFace({ layout: "digital", fields: ["{x}"] }));
  assert.throws(() => designFace({ layout: "digital", objects: [{ type: "image" }] }));
});

import { catalogFaces, offlineFaces, installFace } from "../src/face_editor/catalog.js";

test("shop has offline previews and validates all remote designs before installation", async () => {
  const designs = offlineFaces();
  assert.ok(designs.length >= 3);
  assert.ok(designs.every(project => !projectError(project, false)));
  assert.throws(() => catalogFaces({ faces: [{ layout: "digital", name: "Nice", image: "https://example.test" }] }));
  assert.throws(() => catalogFaces({ faces: Array(25).fill({ layout: "digital" }) }));
  let published;
  const name = await installFace(designs[0], ["paper"], async (...args) => {
    published = args;
    return { ok: true };
  });
  assert.equal(name, "paper_2");
  assert.deepEqual(published, [name, JSON.stringify(designs[0]), true]);
  await assert.rejects(installFace(designs[0], [], async () => ({ ok: false })));
});

import { motionOffset } from "../src/face_editor/animation.js";
test("motion returns to origin and matches firmware offsets", () => {
  const animation = { effect: "slide", distance: 20, period_ms: 1000 };
  assert.deepEqual(motionOffset(animation, 250), { x: 10, y: 0 });
  assert.deepEqual(motionOffset({ ...animation, effect: "bounce", distance: -20 }, 250), { x: 0, y: -15 });
  assert.deepEqual(motionOffset(animation, 1000), { x: 0, y: 0 });
});
