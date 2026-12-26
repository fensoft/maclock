import test from "node:test";
import assert from "node:assert/strict";
import { editableSnapshot } from "../src/editableSnapshot.js";
import { defaultScene, layerPosition, limitText } from "../src/saverStudio.js";

test("Studio motions start at the requested position and reflect at both edges", () => {
  const layer = { x: 25, y: 50, speed: 50, motion: 1 };
  assert.deepEqual(layerPosition(layer, 100, 200, 0), [25, 100]);
  assert.deepEqual(layerPosition(layer, 100, 200, 2000), [75, 170]);
  assert.deepEqual(layerPosition(layer, 100, 200, 4000), [25, 160]);
  layer.motion = 2;
  assert.deepEqual(layerPosition(layer, 100, 200, 1000), [75, 100]);
  layer.motion = 3;
  assert.deepEqual(layerPosition(layer, 100, 200, 1000), [25, 150]);
  layer.motion = 0;
  assert.deepEqual(layerPosition(layer, 100, 200, 1000), [25, 100]);
  assert.deepEqual(layerPosition(layer, 0, 0, 1000), [0, 0]);
});

test("Studio autosave detaches scene changes and excludes live status", () => {
  const screensaver = { mode: 19, delay: 2, active: true, scene: defaultScene() };
  const draft = editableSnapshot("screensaver", { value: { screensaver } });
  assert.equal(draft.active, undefined);
  const old = screensaver.scene.layers[0].x;
  screensaver.scene.layers[0].x++;
  assert.equal(JSON.parse(draft.scene).layers[0].x, old);
  assert.notEqual(editableSnapshot("screensaver", { value: { screensaver } }).scene, draft.scene);
});

test("text stays within the device byte budget without splitting UTF-8", () => {
  assert.equal(limitText("é".repeat(25)), "é".repeat(24));
  assert.equal(limitText("a".repeat(47) + "é"), "a".repeat(47));
});
