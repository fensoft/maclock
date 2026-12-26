import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { spawnSync } from "node:child_process";
import { projectError } from "../src/face_editor/projectContract.js";

test("tracked projects and boundary fixtures match the firmware contract", () => {
  const fixtures = [];
  function check(project, valid, loading = false, json = JSON.stringify(project)) {
    fixtures.push([loading ? "L" : "C", json, Number(valid)]);
    assert.equal(!projectError(project, loading, json), valid, projectError(project, loading, json) || json.slice(0, 100));
  }
  for (const group of ["clockface", "loading"]) {
    const root = new URL("../../../data/" + group + "/", import.meta.url);
    for (const dir of readdirSync(root, { withFileTypes: true }).filter(d => d.isDirectory() && !d.name.startsWith("."))) {
      const project = JSON.parse(readFileSync(new URL(dir.name + "/" + group + ".json", root)));
      check(project, true, group === "loading");
      if (group === "loading") {
        check({ ...project, sound_volume: 255 }, false, true);
        delete project.objects.find(item => item.id === "module").next_module_y;
        check(project, false, true);
      }
    }
  }
  const base = { format: "maclock-clock-face", version: 1, width: 304, height: 224, objects: [] };
  const zone = { type: "rectangle", x: 8, y: 12, width: 48, height: 36, fill: "transparent", stroke_width: 0 };
  for (const tap_action of ["timer", "pomodoro", "agenda", "month", "forecast", "history", "world",
    "countdown", "inbox", "home", "rss", "jukebox", "arcade", "pixel", "terminal", "parody", "diagnostic", "alarms"])
    check({ ...base, objects: [{ ...zone, tap_action }] }, true);
  for (const tap_action of [false, 0, {}, "", "Timer", "unknown", "timer\u0000more", "constructor"])
    check({ ...base, objects: [{ ...zone, tap_action }] }, false);
  check({ ...base, format: "maclock-loading-screen", objects: [{ ...zone, tap_action: "world" }] }, false, true);
  check({ ...base, objects: [{ ...zone, type: "text", tap_action: "world" }] }, true);
  const sprite = { columns: 2, delays_ms: [100, 200, 300] };
  const gif = { type: "image", x: 0, y: 0, width: 100, height: 100, template: "atlas.png", sprite };
  check({ ...base, objects: [gif, gif] }, true);
  check({ ...base, objects: [gif, gif, gif] }, false);
  for (const bad of [{ columns: 0 }, { columns: 4 }, { delays_ms: [20, 100] }, { delays_ms: Array(33).fill(100) }])
    check({ ...base, objects: [{ ...gif, sprite: { ...sprite, ...bad } }] }, false);
  for (const change of [{ width: 304, height: 224 }, { type: "text" }, { template: "{weather_asset}.png" }])
    check({ ...base, objects: [{ ...gif, ...change }] }, false);
  check({ ...base, format: "maclock-loading-screen", objects: [gif] }, false, true);
  const animation = { effect: "slide", distance: 18, period_ms: 2400 };
  const moving = { type: "rectangle", x: 8, y: 8, width: 10, height: 20, animation };
  check({ ...base, objects: Array(8).fill(moving) }, true);
  check({ ...base, objects: Array(9).fill(moving) }, false);
  for (const bad of [{ effect: "spin" }, { distance: 0 }, { distance: 101 }, { period_ms: 799 }, { period_ms: 30001 }])
    check({ ...base, objects: [{ ...moving, animation: { ...animation, ...bad } }] }, false);
  check({ ...base, format: "maclock-loading-screen", objects: [moving] }, false, true);
  check({ ...base, version: 2 }, false);
  check({ ...base, objects: undefined }, false);
  for (const size of [32768, 32769]) check(base, size === 32768, false, JSON.stringify(base).padEnd(size));
  for (const [type, limit] of [["rectangle", 64], ["text", 32], ["image", 8]]) {
    const item = { type, x: 0, y: 0, width: 10, height: 10, template: "{weather_asset}.png" };
    for (const n of [limit, limit + 1]) check({ ...base, objects: Array(n).fill(item) }, n === limit);
    check({ ...base, objects: [{ ...item, width: 305 }] }, false);
  }
  for (const loading of [false, true]) {
    const limit = loading ? 159 : 191;
    const label = { type: "text", id: "welcome", x: 0, y: 0, width: 280, height: 12, template: "{tr.hello}" };
    const project = { ...base, format: loading ? "maclock-loading-screen" : base.format, objects: [label],
      translations: { hello: { en: "Hello", fr: "é".repeat((limit - 1) / 2) + "!" } } };
    check(project, true, loading);
    project.translations.hello.fr += "!";
    check(project, false, loading);
    assert.match(projectError(project, loading), /^welcome: template.*fr/);
    label.template = "{tr." + "a".repeat(48) + "}";
    check(project, false, loading);
    if (!loading) {
      label.template = "OK";
      label.random = ["OK", "{tr.hello}"];
      check(project, false);
      assert.match(projectError(project, false), /^welcome: random\[1\].*fr/);
    }
  }
  if (process.env.PROJECT_VALIDATOR) {
    const result = spawnSync(process.env.PROJECT_VALIDATOR, [], {
      input: fixtures.map(([kind, json]) => kind + json).join("\n"), encoding: "utf8"
    });
    assert.equal(result.status, 0, result.stderr);
    assert.deepEqual(result.stdout.trim().split("\n").map(Number), fixtures.map(f => f[2]));
  }
});

test("invisible tap zones round-trip without editor decorations and actions can be cleared", async () => {
  const { createTapZone, setTapAction } = await import("../src/face_editor/tapActions.js");
  const { serializeProject } = await import("../src/face_editor/projectAssets.js");
  const layer = createTapZone([]);
  const second = createTapZone([layer]);
  assert.notEqual(layer.id, second.id);
  assert.equal(layer.type, "rectangle");
  assert.equal(layer.fill, "transparent");
  assert.equal(layer.stroke_width, 0);
  assert.ok(layer.width > 0 && layer.height > 0);
  setTapAction(layer, "agenda");
  const saved = JSON.parse(serializeProject({ objects: [layer] })).objects[0];
  assert.equal(saved.tap_action, "agenda");
  setTapAction(saved, "");
  assert.ok(!("tap_action" in saved));
});

test("failed replacement at either image or manifest leaves the old revision readable after reopen", async () => {
  const { publishRevision } = await import("../src/face_editor/projectRevision.js");
  const original = {
    format: "maclock-clock-face", version: 1, width: 304, height: 224,
    objects: ["a", "b"].map(id => ({ id, type: "image", x: 0, y: 0, width: 2, height: 2, template: id + ".png" })),
  };
  for (const fail of [1, 2, 3, 0]) {
    const disk = { "a.png": "old a", "b.png": "old b", manifest: JSON.stringify(original) };
    let operation = 0;
    async function write(key, value) {
      if (++operation === fail) return { ok: false };
      disk[key] = value;
      return { ok: true };
    }
    const save = publishRevision({
      project: original, loading: false,
      changed: new Map([["a", "new a"], ["b", "new b"]]),
      upload: write, commit: json => write("manifest", json),
    });
    if (fail) await assert.rejects(save); else await save;
    assert.equal(operation, fail || 3);
    for (const fs of [disk, JSON.parse(JSON.stringify(disk))]) {
      const current = JSON.parse(fs.manifest);
      for (const item of current.objects) assert.equal(fs[item.template], (fail ? "old " : "new ") + item.id);
    }
    assert.equal(original.objects[0].template, "a.png");
  }
});

test("late image requests and save acknowledgements cannot replace newer pixels", async () => {
  const { createImageCache } = await import("../src/face_editor/projectAssets.js");
  const cache = createImageCache();
  const layer = { type: "image", id: "image", template: "photo.png" };
  const draft = { objects: [layer] };
  const revision = { objects: [{ ...layer, template: "rev_a.png" }] };
  const old = {}, current = {};
  cache.setLocal(layer, old);
  const captured = cache.capture(draft);
  assert.equal(cache.matches(draft, captured), true);
  cache.setLocal(layer, current);
  assert.equal(cache.matches(draft, captured), false);
  cache.acknowledge(draft, revision, captured, name => name);
  assert.equal(layer.template, "photo.png");
  assert.equal(cache.capture(draft).get(layer.id).image, current);
  cache.acknowledge(draft, revision, cache.capture(draft), name => name);
  assert.equal(cache.capture(draft).size, 0);
  assert.equal(cache.preview(layer.id, layer.template, "rev_a.png"), current);

  const requests = [];
  const ready = [];
  const request = () => cache.preview("reused", "a.png", "a.png",
    () => new Promise(resolve => requests.push(resolve)), image => ready.push(image));
  request();
  cache.clear();
  request();
  requests[1](current);
  requests[0](old);
  await Promise.resolve();
  assert.deepEqual(ready, [current]);
  assert.equal(request(), current);
});

test("project copies preserve unpreviewed variants and bound collision names", async () => {
  const { planProjectCopy } = await import("../src/face_editor/projectAssets.js");
  const remote = ["sunny", "cloudy", "rainy"].map(key => "face_" + key + ".png");
  const snapshot = { objects: [{ type: "image", id: "weather", template: "face_{weather_asset}.png" }] };
  assert.throws(() => planProjectCopy(snapshot, remote.slice(0, 2), new Map()), /face_rainy.png/);
  const template = "a".repeat(60) + ".png";
  const entry = { image: {}, template };
  const draft = new Map([["a", entry], ["b", entry]]);
  for (const id of draft.keys()) snapshot.objects.push({ id, type: "image", template });
  const files = planProjectCopy(snapshot, [...remote, template.toUpperCase()], draft);
  assert.equal(files.length, 5);
  assert.equal(files[4].name.length, 64);
  assert.ok(files[4].name.endsWith("_2.png"));
  assert.equal(snapshot.objects[1].template, snapshot.objects[2].template);
  assert.equal(snapshot.objects[1].template, files[4].name);
});
