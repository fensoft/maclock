import assert from "node:assert/strict";
import { unzipEntries } from "../src/face_editor/archive.js";
import { defaultScene } from "../src/saverStudio.js";
import { readFileSync } from "node:fs";
import { registerHooks } from "node:module";
import test from "node:test";
import { setImmediate as flush } from "node:timers/promises";
import { createRenderer, nextTick } from "vue";
import { parse, compileScript } from "vue/compiler-sfc";

// Run the actual Vue setup scripts and HTTP client without a browser or device.
registerHooks({
  resolve(specifier, context, next) {
    if (/^\.{1,2}\/[^.]+$/.test(specifier)) specifier += ".js";
    return next(specifier, context);
  },
  load(url, context, next) {
    if (url.endsWith(".vue")) {
      const { descriptor } = parse(readFileSync(new URL(url), "utf8"), { filename: url });
      return { shortCircuit: true, format: "module", source: descriptor.scriptSetup ? compileScript(descriptor, { id: url }).content : "export default {}" };
    }
    if (url.endsWith("/src/api.js")) {
      return { shortCircuit: true, format: "module", source: "import.meta.env = { DEV: false };\n" + readFileSync(new URL(url), "utf8") };
    }
    return next(url, context);
  },
});

const { default: App } = await import("../src/App.vue");
const { default: Editor } = await import("../src/face_editor/FaceEditor.vue");
const renderer = createRenderer({ createComment: () => ({}), insert() {}, remove() {}, parentNode() {}, nextSibling() {} });
const json = (body) => Response.json(body);
const alarm = { enabled: true, hour: 7, minute: 0, weekdays: 1, sound: "/alarm.mp3", volume: 4, oneTime: false, gradualVolume: false, sunrise: true, label: "" };
const state = {
  appearance: { brightness: 5, language: 0, continuousSeconds: true, showSeconds: false },
  night: { enabled: false, start: 22, end: 7, screenOff: false, offHour: 0 },
  alarms: [alarm, { ...alarm, hour: 8 }], timer: {}, screensaver: {}, mqtt: {},
};

async function mount(t, component, handle = () => {}, storage = { getItem() {}, setItem() {}, removeItem() {} }, mode = "loading") {
  t.mock.timers.enable({ apis: ["setTimeout"] });
  globalThis.window = Object.assign(new EventTarget(), {
    location: { hash: "" }, setTimeout, clearTimeout, setInterval: () => 1, clearInterval() {},
    prompt: () => "my_copy", innerHeight: 900, innerWidth: 1200,
  });
  globalThis.document = { documentElement: {} };
  globalThis.history = { replaceState() {} };
  globalThis.localStorage = storage;
  globalThis.ResizeObserver = class { disconnect() {} };
  globalThis.fetch = async (path, options) => await handle(path, options) ??
    json(path === "/api/state" ? state : options?.method === "POST" ? { ok: true } : {});
  const app = renderer.createApp({ ...component, render: () => null }, component === Editor ? { mode } : {});
  const vm = app.mount({});
  let disposed = false;
  const dispose = () => { if (!disposed) app.unmount(); disposed = true; };
  t.after(dispose);
  vm.$.setupState.disposeTestApp = dispose;
  await flush();
  return vm.$.setupState;
}

test("duplicating the same reactive layer twice keeps unique IDs, nested edits and local image mappings", async (t) => {
  const editor = await mount(t, Editor);
  const image = {};
  editor.project.objects = [
    { type: "text", id: "title", x: 1, y: 2, template: "{tr.hello}", random: ["{tr.hi}"], editor: { locked: true } },
    { type: "image", id: "icon", x: 0, y: 0, template: "icon.png" },
  ];
  editor.selected = 0;
  editor.duplicateObject();
  editor.selected = 0;
  editor.duplicateObject();
  editor.object.random[0] = "changed";
  editor.object.editor.locked = false;
  assert.equal(editor.project.objects[0].editor.locked, true);
  editor.selected = 3;
  editor.imageCache.setLocal(editor.object, image);
  editor.duplicateObject();
  const copied = editor.imageCache.capture(editor.project).get(editor.object.id);
  assert.equal(copied.image, image);
  assert.equal(copied.template, "icon.png");
  const saved = JSON.parse(editor.projectJson());
  assert.equal(new Set(saved.objects.map(item => item.id)).size, 5);
  assert.deepEqual(saved.objects.slice(0, 3).map(item => item.random), [["{tr.hi}"], ["changed"], ["{tr.hi}"]]);
  assert.equal(saved.objects[4].template, "icon.png");
});

test("loading duplicate only publishes editable JSON after every asset succeeds", async (t) => {
  const requests = [];
  let fail = true;
  let saved;
  const editor = await mount(t, Editor, (path, options) => {
    if (path.startsWith("/api/loading/assets?")) return json({ assets: ["boot.png"] });
    if (path.startsWith("/api/loading/asset?")) return new Response("png");
    if (path.startsWith("/api/loading/asset/upload?")) {
      requests.push("asset");
      if (fail === "truncated") return new Response('{"ok":');
      return json({ ok: !fail });
    }
    if (path === "/api/loading/project") {
      requests.push("json");
      saved = JSON.parse(options.body.get("json"));
      return json({ ok: true });
    }
    if (path === "/api/loading/list") return json({ screens: saved ? ["my_copy"] : [] });
    if (path.startsWith("/api/loading/project?")) return json(saved);
  });
  editor.selectedFace = "original";
  const original = editor.project;
  original.protected = true;
  original.translations = { hello: { fr: "Bonjour" } };
  original.objects = [{ id: "boot", type: "image", template: "boot.png", x: 1, y: 2, width: 3, height: 4, ratio: 0.75 }];
  await editor.duplicateLoadingProject();
  assert.deepEqual(requests, ["asset"]);
  assert.equal(editor.selectedFace, "original");
  fail = "truncated";
  await editor.duplicateLoadingProject();
  assert.deepEqual(requests, ["asset", "asset"]);
  assert.equal(editor.selectedFace, "original");
  fail = false;
  await editor.duplicateLoadingProject();
  assert.deepEqual(requests, ["asset", "asset", "asset", "json"]);
  assert.equal(saved.protected, false);
  assert.equal(saved.objects[0].ratio, undefined);
  assert.equal(editor.selectedFace, "my_copy");
  assert.equal(editor.project.protected, false);
  editor.project.translations.hello.fr = "Salut";
  assert.equal(original.translations.hello.fr, "Bonjour");
  assert.equal(original.protected, true);
});

async function advance(t, ms = 500) {
  await nextTick();
  t.mock.timers.tick(ms);
  await flush();
}

test("timer drafts and actions target their own slots without saving live ticks", async t => {
  const posts = [];
  const timers = [1, 2, 3].map(minutes => ({ minutes, label: "", volume: 4, sound: "/alarm.mp3" }));
  const app = await mount(t, App, (path, options) => {
    if (path === "/api/state") return json({ ...state, timers });
    if (path === "/api/status") return json({ timer: {}, timers: [{}, {}, { active: true, remaining: 93 }], screensaver: {} });
    if (path === "/api/timer") posts.push(Object.fromEntries(options.body));
  });
  app.openApp("timer");
  app.panelState.timers[0].minutes = 8;
  app.panelState.timers[2].label = "Tea";
  await app.pollStatus();
  assert.equal(app.panelState.timers[2].remaining, 93);
  await advance(t);
  assert.deepEqual(posts.map(p => [p.index, p.action, p.minutes, p.label]),
    [["0", "save", "8", ""], ["2", "save", "3", "Tea"]]);
  app.timerAction("cancel", 2);
  await flush();
  assert.equal(posts[2].index, "2");
  assert.equal(posts[2].action, "cancel");
});

test("Studio saves the latest layer revision, launches it immediately and leaves unrelated mode edits alone", async t => {
  const posts = [];
  const app = await mount(t, App, (path, options) => {
    if (path === "/api/state")
      return json({ ...state, screensaver: { mode: 19, delay: 1, scene: defaultScene() } });
    if (path === "/api/screensaver") posts.push(Object.fromEntries(options.body));
  });
  app.openApp("screensaver");
  const saver = app.panelState.screensaver;
  saver.scene.layers[0].color = "#111111";
  saver.scene.layers[0].color = "#223344";
  saver.delay = 2;
  app.screensaverAction("launch", 19);
  await advance(t);
  assert.deepEqual(posts.map(post => post.action), ["launch", "save"]);
  for (const post of posts) {
    assert.equal(post.delay, "2");
    assert.equal(JSON.parse(post.scene).layers[0].color, "#223344");
  }
  saver.mode = 18;
  await advance(t);
  assert.deepEqual(posts[2], { action: "save", delay: "2", mode: "18" });
});

test("the icon set is stored in this browser without saving device settings", async (t) => {
  const posts = [];
  const saved = new Map();
  const app = await mount(t, App, (path, options) => {
    if (options?.method === "POST") posts.push(path);
  }, { getItem: key => saved.get(key), setItem: (key, value) => saved.set(key, value) });
  assert.equal(app.iconSet, "classic");
  app.openApp("appearance");
  app.iconSet = "mini";
  await advance(t);
  assert.equal(saved.get("maclock.iconSet"), "mini");
  assert.equal(app.readIconSet(), "mini");
  app.iconSet = "classic";
  await advance(t);
  assert.equal(app.readIconSet(), "classic");
  assert.deepEqual(posts, []);
});

test("icon selection still works when browser storage is blocked", async (t) => {
  const blocked = () => { throw new Error("storage disabled"); };
  const app = await mount(t, App, undefined, { getItem: blocked, setItem: blocked });
  assert.equal(app.iconSet, "classic");
  app.iconSet = "mini";
  await nextTick();
  assert.equal(app.iconSet, "mini");
});

test("switching and closing panels during debounce keeps both saves and warns only while dirty", async (t) => {
  const posts = [];
  const app = await mount(t, App, (path, options) => {
    if (options?.method === "POST") posts.push([path, Object.fromEntries(options.body)]);
  });
  app.openApp("appearance");
  app.panelState.appearance.brightness = 11;
  await advance(t, 100);
  app.openApp("night");
  app.panelState.night.enabled = true;
  await advance(t, 100);
  app.closeActiveApp();
  const leaving = () => window.dispatchEvent(new Event("beforeunload", { cancelable: true }));
  assert.equal(leaving(), false);
  await advance(t);
  assert.deepEqual(posts.map(([path]) => path), ["/api/appearance", "/api/night"]);
  assert.equal(posts[0][1].brightness, "11");
  assert.equal(posts[1][1].enabled, "1");
  assert.equal(leaving(), true);
});

test("two alarm edits post one frozen batch with one refresh even if the device returns old values", async (t) => {
  let reads = 0;
  const posts = [];
  const app = await mount(t, App, (path, options) => {
    if (path === "/api/state") reads++;
    if (path === "/api/alarm") posts.push([options.body.get("index"), options.body.get("hour")]);
  });
  app.openApp("alarms");
  await nextTick();
  app.panelState.alarms[0].hour = 10;
  app.panelState.alarms[1].hour = 11;
  await advance(t);
  assert.deepEqual(posts, [["0", "10"], ["1", "11"]]);
  assert.equal(reads, 2);
  assert.deepEqual(app.panelState.alarms.map(item => item.hour), [10, 11]);
});

test("a slow save cannot overwrite a newer revision; a disconnected edit remains retryable after reopen", async (t) => {
  const slow = Promise.withResolvers();
  const posts = [];
  const app = await mount(t, App, (path, options) => {
    if (path !== "/api/appearance") return;
    posts.push(options.body.get("brightness"));
    if (posts.length === 1) return slow.promise;
    if (posts.length === 2) throw new Error("offline");
  });
  app.openApp("appearance");
  app.panelState.appearance.brightness = 11;
  await advance(t);
  app.panelState.appearance.brightness = 5;
  await advance(t);
  assert.deepEqual(posts, ["11"]);
  slow.resolve(json({ ok: true }));
  await flush();
  await advance(t);
  assert.deepEqual(posts, ["11", "5"]);
  app.closeActiveApp();
  await nextTick();
  app.openApp("appearance");
  await nextTick();
  assert.equal(app.panelState.appearance.brightness, 5);
  assert.equal(app.saveFailed, true);
  app.retrySaves();
  await advance(t);
  assert.deepEqual(posts, ["11", "5", "5"]);
  assert.equal(app.unsaved, false);
});

test("late state and status responses cannot undo saved settings or replace a newer alarm summary", async (t) => {
  const reading = Promise.withResolvers();
  const polling = Promise.withResolvers();
  let reads = 0;
  const app = await mount(t, App, path => {
    if (path === "/api/state" && ++reads === 2) return reading.promise;
    if (path === "/api/status") return polling.promise;
  });
  const reload = app.loadState({ quiet: true });
  const poll = app.pollStatus();
  app.openApp("appearance");
  app.panelState.appearance.brightness = 11;
  await advance(t);
  app.panelState.upcomingAlarm = { label: "New" };
  reading.resolve(json(state));
  polling.resolve(json({ timer: {}, screensaver: {}, upcomingAlarm: { label: "Old" } }));
  await Promise.all([reload, poll]);
  assert.equal(app.panelState.appearance.brightness, 11);
  assert.equal(app.panelState.upcomingAlarm.label, "New");
});

test("a partial alarm batch keeps only the failed revision dirty across a refresh and retry", async (t) => {
  const posts = [];
  const app = await mount(t, App, (path, options) => {
    if (path !== "/api/alarm") return;
    posts.push(options.body.get("label"));
    return json({ ok: posts.length !== 2 });
  });
  app.openApp("alarms");
  app.panelState.alarms[0].label = "Early";
  app.panelState.alarms[1].label = "Late";
  await advance(t);
  await app.loadState({ quiet: true });
  assert.equal(app.saveFailed, true);
  assert.equal(app.panelState.alarms[1].label, "Late");
  app.retrySaves();
  await advance(t);
  assert.deepEqual(posts, ["Early", "Late", "Late"]);
  assert.equal(app.unsaved, false);
});

test("loading duplicate never writes to the original or another saved project", async (t) => {
  const posts = [];
  const editor = await mount(t, Editor, (path, options) => {
    if (options?.method === "POST") posts.push(path);
    if (path === "/api/loading/list") return json({ screens: ["original", "other"] });
    if (path.startsWith("/api/loading/project?")) return json({ objects: [] });
    if (path.startsWith("/api/loading/assets?")) return json({ assets: [] });
  });
  editor.selectedFace = "original";
  Object.assign(editor.project, { format: "maclock-loading-screen", width: 304, height: 224, version: 1 });
  for (const name of ["Original", "other"]) {
    window.prompt = () => name;
    await editor.duplicateLoadingProject();
    assert.equal(editor.selectedFace, "original");
  }
  assert.deepEqual(posts, []);
});

test("a truncated success response is not a save acknowledgement", async (t) => {
  const app = await mount(t, App, path => {
    if (path === "/api/night") return new Response('{"ok":');
  });
  app.openApp("night");
  app.panelState.night.enabled = true;
  await advance(t);
  assert.equal(app.unsaved, true);
  assert.equal(app.saveFailed, true);
});

test("backup cannot race a pending autosave from another app", async (t) => {
  const transfers = [];
  const app = await mount(t, App, path => {
    if (path.startsWith("/api/configuration/")) transfers.push(path);
  });
  app.openApp("night");
  app.panelState.night.enabled = true;
  app.openApp("backup");
  assert.equal(app.unsaved, true);
  await app.downloadConfigurationBackup();
  app.chooseConfigurationBackup({ target: { files: [{ name: "backup.zip" }] } });
  assert.equal(app.restoreConfirmation, false);
  assert.deepEqual(transfers, []);
});

test("appearance lazily loads 13 faces without flooding the device; a brightness edit is one POST", async t => {
  const calls = [];
  const app = await mount(t, App, path => {
    calls.push(path);
    if (path === "/api/appearance/catalog") return json({
      faces: Array.from({ length: 13 }, (_, i) => ({ id: "f" + i, name: "Face " + i })),
      screens: [{ id: "boot", name: "Boot" }, { id: "boot2", name: "Second" }],
    });
  });
  assert.deepEqual(calls, ["/api/state"]);
  app.openApp("appearance");
  await flush();
  assert.equal(app.faceOptions.length, 13);
  assert.equal(app.faceOptions[4].name, "Face 4");
  assert.equal(app.loadingScreenOptions.length, 2);
  assert.deepEqual(calls, ["/api/state", "/api/appearance/catalog"]);
  app.panelState.appearance.brightness = 12;
  await advance(t);
  assert.deepEqual(calls.slice(2), ["/api/appearance"]);
});

test("status polling shares one request, aborts on unmount and discards late responses", async t => {
  const pending = Promise.withResolvers();
  let requests = 0, signal;
  const app = await mount(t, App, (path, options) => {
    if (path !== "/api/status") return;
    requests++;
    signal = options.signal;
    return pending.promise;
  });
  const a = app.pollStatus(), b = app.pollStatus();
  await advance(t, 6000);
  assert.equal(requests, 1);
  app.disposeTestApp();
  assert.equal(signal.aborted, true);
  pending.resolve(json({ timer: { remaining: 111 }, screensaver: {} }));
  await Promise.all([a, b]);
  assert.equal(app.panelState.timers[0].remaining, undefined);
  await advance(t, 6000);
  assert.equal(requests, 1);
});

test("Escape dismisses confirmation before closing its parent; busy transfers stay modal", async t => {
  const app = await mount(t, App);
  const escape = () => window.dispatchEvent(Object.assign(new Event("keydown", { cancelable: true }), { key: "Escape" }));
  app.openApp("backup");
  app.chooseConfigurationBackup({ target: { files: [{ name: "test.zip" }] } });
  app.busy = "configuration-import";
  escape();
  assert.equal(app.restoreConfirmation, true);
  app.busy = "";
  escape();
  assert.equal(app.restoreConfirmation, false);
  assert.equal(app.activeApp, "backup");
  escape();
  assert.equal(app.activeApp, null);
});

test("hidden panels suspend status and refresh on return, but not after unmount", async t => {
  let polls = 0;
  const app = await mount(t, App, path => {
    if (path === "/api/status") { polls++; return json({ timer: {}, screensaver: {} }); }
  });
  const visibility = hidden => {
    document.hidden = hidden;
    window.dispatchEvent(new Event("visibilitychange"));
  };
  visibility(true);
  await advance(t, 9000);
  assert.equal(polls, 0);
  visibility(false);
  await flush();
  assert.equal(polls, 1);
  await advance(t, 3000);
  assert.equal(polls, 2);
  app.disposeTestApp();
  visibility(false);
  assert.equal(polls, 2);
});

test("lean status preserves settings and refreshes changed release notes just once", async t => {
  let notesKey = 1, reads = 0;
  const app = await mount(t, App, path => {
    if (path === "/api/state") return json({ ...state, mqtt: { host: "saved" }, update: { notesKey, releaseNotes: "old" } });
    if (path === "/api/status") return json({ timer: {}, screensaver: {}, mqtt: { connected: true }, update: { notesKey, progress: 5 } });
    if (path === "/api/update/status") { reads++; return json({ update: { notesKey, releaseNotes: "new" } }); }
  });
  await app.pollStatus();
  assert.equal(app.panelState.update.releaseNotes, "old");
  assert.equal(app.panelState.mqtt.host, "saved");
  assert.equal(app.panelState.mqtt.connected, true);
  notesKey++;
  await app.pollStatus();
  await app.pollStatus();
  assert.equal(app.panelState.update.releaseNotes, "new");
  assert.equal(reads, 1);
});

test("version cleanup excludes the open draft and requires explicit confirmation", async t => {
  const posted = [];
  const orphan = "rev_" + "a".repeat(24) + "_0.png";
  const draft = "rev_" + "b".repeat(24) + "_0.png";
  const editor = await mount(t, Editor, (path, options) => {
    if (path.startsWith("/api/project/orphans?")) return json({ images: [
      { name: orphan, bytes: 42 }, { name: draft, bytes: 33 },
    ] });
    if (options?.method === "POST") posted.push(new URLSearchParams(options.body));
  });
  editor.selectedFace = "custom";
  editor.project.objects = [{ type: "image", template: draft }];
  window.confirm = text => {
    assert.ok(text.includes(orphan));
    assert.ok(!text.includes(draft));
    return false;
  };
  await editor.cleanUnusedImages();
  assert.equal(posted.length, 0);
  window.confirm = () => true;
  await editor.cleanUnusedImages();
  assert.equal(posted.length, 1);
  assert.equal(posted[0].get("confirm"), orphan);
  assert.equal(posted[0].get("kind"), "loading");
  assert.equal(posted[0].get("name"), "custom");
});

test("changing restore categories invalidates the preview and requires a new one", async t => {
  const calls = [];
  const app = await mount(t, App, path => {
    if (!path.startsWith("/api/configuration/")) return;
    calls.push(path);
    return json({ ok: true, fits: true, add: [], replace: [], required: 100, available: 500 });
  });
  app.openApp("backup");
  app.chooseConfigurationBackup({ target: { files: [new File(["zip"], "test.zip")] } });
  await app.confirmConfigurationRestore();
  assert.ok(app.restorePreview);
  app.selectedParts = [2];
  assert.equal(app.restorePreview, null);
  await app.confirmConfigurationRestore();
  await app.confirmConfigurationRestore();
  assert.deepEqual(calls, [
    "/api/configuration/preview?parts=127",
    "/api/configuration/preview?parts=2",
    "/api/configuration/import?parts=2",
  ]);
});

test("new layers never reuse a live ID after a removal or replace the wrong project", async t => {
  const editor = await mount(t, Editor);
  editor.makeObject("text");
  editor.makeObject("text");
  editor.selected = 0;
  editor.removeObject();
  editor.makeObject("text");
  assert.equal(new Set(editor.project.objects.map(item => item.id)).size, 2);

  const pending = [];
  globalThis.FileReader = class {
    readAsDataURL(file) { this.result = file.name; this.onload(); }
  };
  globalThis.Image = class {
    naturalWidth = 12;
    naturalHeight = 8;
    set src(value) { pending.push(() => this.onload()); }
  };
  t.after(() => { delete globalThis.FileReader; delete globalThis.Image; });
  const add = name => editor.addImage({ target: { files: [{ name, size: 2 }] } });
  editor.project.objects = [{ id: "image_2", type: "image", template: "existing.png" }];
  const first = add("next.png");
  await flush();
  pending.shift()();
  await first;
  assert.notEqual(editor.project.objects[1].id, "image_2");
  const stale = add("stale.png");
  await flush();
  editor.newProject();
  pending.shift()();
  await stale;
  assert.equal(editor.project.objects.length, 0);
});

test("late project responses cannot overwrite the active editor", async t => {
  let complete;
  const stale = new Promise(resolve => { complete = resolve; });
  const editor = await mount(t, Editor, path => {
    if (path === "/api/loading/project?name=first") return stale;
    if (path === "/api/loading/project?name=second") return json({ name: "second", objects: [] });
  });
  const opening = editor.openFromMaclock("first");
  assert.equal(await editor.openFromMaclock("second"), true);
  complete(json({ name: "first", objects: [] }));
  assert.equal(await opening, false);
  assert.equal(editor.project.name, "second");
  assert.equal(editor.selectedFace, "second");
});

test("a failed image decode leaves the previous draft intact", async t => {
  const editor = await mount(t, Editor, path => {
    if (path === "/api/loading/project?name=broken")
      return json({ name: "broken", objects: [{ type: "image", id: "icon", template: "broken.png" }] });
  });
  const draft = editor.project;
  globalThis.Image = class { set src(_) { this.onerror(new Error("broken")); } };
  t.after(() => { delete globalThis.Image; });
  editor.selectedFace = "previous";
  assert.equal(await editor.openFromMaclock("broken"), false);
  assert.equal(editor.project, draft);
  assert.equal(editor.selectedFace, "previous");
});

test("remote preview cannot replace an unsaved local image", async t => {
  const editor = await mount(t, Editor);
  const local = { naturalWidth: 10, naturalHeight: 10 };
  const layer = { type: "image", id: "image_1", template: "local.png" };
  editor.imageCache.setLocal(layer, local);
  let resolve;
  globalThis.Image = class {
    naturalWidth = 12;
    naturalHeight = 8;
    set src(_) { resolve = () => this.onload(); }
  };
  t.after(() => { delete globalThis.Image; });
  layer.template = "remote.png";
  editor.ensureImage(layer);
  resolve();
  await flush();
  layer.template = "local.png";
  assert.equal(editor.ensureImage(layer), local);
  assert.equal(editor.imageCache.capture({ objects: [layer] }).get(layer.id).image, local);
});

test("ZIP export and duplication include distinct draft pixels even with identical filenames", async t => {
  let zip, manifest;
  const copied = new Map();
  const editor = await mount(t, Editor, (path, options) => {
    if (path === "/api/loading/list") return json({ screens: ["original"] });
    if (path.startsWith("/api/loading/project?")) return json({
      format: "maclock-loading-screen", version: 1, name: "original", width: 304, height: 224, objects: [],
    });
    if (path.startsWith("/api/loading/assets?")) return json({ assets: ["boot.png"] });
    if (path.startsWith("/api/loading/asset?")) return new Response("stock");
    if (path.startsWith("/api/loading/asset/upload?")) {
      const file = options.body.get("file");
      copied.set(file.name, file);
      return json({ ok: true });
    }
    if (path === "/api/loading/project") {
      manifest = JSON.parse(options.body.get("json"));
      return json({ ok: true });
    }
  });
  t.mock.method(URL, "createObjectURL", blob => { zip = blob; return "blob:test"; });
  document.createElement = tag => {
    if (tag === "a") return { click() {} };
    let pixels;
    return {
      getContext: () => ({ drawImage: image => { pixels = image.pixels; } }),
      toBlob: callback => callback(new Blob([pixels], { type: "image/png" })),
    };
  };
  editor.selectedFace = "original";
  editor.project.objects = ["stock", "first", "second"].map(id =>
    ({ type: "image", id, template: "boot.png", x: 0, y: 0, width: 10, height: 10 }));
  const items = editor.project.objects;
  for (const item of items.slice(1))
    editor.imageCache.setLocal(item, { naturalWidth: 10, naturalHeight: 10, pixels: item.id });
  await editor.exportArchive();
  const entries = await unzipEntries(await zip.arrayBuffer());
  const decode = bytes => new TextDecoder().decode(bytes);
  const exported = JSON.parse(decode(entries.get("loading.json")));
  for (const item of exported.objects) assert.equal(decode(entries.get(item.template)), item.id);
  assert.deepEqual(items.map(item => item.template), ["boot.png", "boot.png", "boot.png"]);
  await editor.duplicateLoadingProject();
  for (const item of manifest.objects) assert.equal(await copied.get(item.template).text(), item.id);
  assert.equal(copied.size, 3);
});

test("clipboard round trip keeps matching unsaved images but not replaced ones", async t => {
  const editor = await mount(t, Editor);
  const local = { naturalWidth: 10, naturalHeight: 8 };
  editor.project.objects = ["keep", "replace"].map(id =>
    ({ id, type: "image", template: id + ".png", x: 1, y: 1, width: 10, height: 8 }));
  for (const layer of editor.project.objects) editor.imageCache.setLocal(layer, local);
  const edited = JSON.parse(editor.projectJson());
  edited.objects[0].x = 40;
  edited.objects[1].template = "other.png";
  const previous = Object.getOwnPropertyDescriptor(navigator, "clipboard");
  Object.defineProperty(navigator, "clipboard", {
    configurable: true, value: { readText: async () => JSON.stringify(edited) },
  });
  t.after(() => {
    if (previous) Object.defineProperty(navigator, "clipboard", previous);
    else delete navigator.clipboard;
  });
  await editor.importJson();
  assert.equal(editor.project.objects[0].x, 40);
  const captured = editor.imageCache.capture(editor.project);
  assert.equal(captured.get("keep")?.image, local);
  assert.equal(captured.has("replace"), false);
  editor.project.objects[1].template = "replace.png";
  assert.equal(editor.imageCache.capture(editor.project).has("replace"), false);
});

test("late post-delete fallback never clears a newer project", async t => {
  let deleted = false, loads = 0, release;
  const delayed = new Promise(resolve => { release = resolve; });
  const editor = await mount(t, Editor, path => {
    if (path === "/api/loading/delete") {
      deleted = true;
      return json({ ok: true });
    }
    if (path === "/api/loading/list") return json({ screens: deleted ? ["fallback"] : [] });
    if (path === "/api/loading/project?name=fallback") {
      if (++loads === 1) return json({ name: "fallback", objects: [] }); // catalog metadata
      return delayed;
    }
  });
  editor.selectedFace = "remove";
  const removing = editor.deleteLoadingProject();
  await flush();
  assert.equal(loads, 2);
  editor.newProject();
  editor.makeObject("text");
  const fresh = editor.project;
  release(json({ name: "fallback", objects: [] }));
  await removing;
  assert.equal(editor.project, fresh);
  assert.equal(editor.project.objects.length, 1);
  assert.equal(editor.selectedFace, "");
});

test("in-place edits made while opening another project survive the response", async t => {
  let release;
  const delayed = new Promise(resolve => { release = resolve; });
  const editor = await mount(t, Editor, path =>
    path === "/api/loading/project?name=other" ? delayed : undefined);
  editor.selectedFace = "here";
  const opening = editor.openFromMaclock("other");
  editor.project.name = "latest edit";
  release(json({ name: "other", objects: [] }));
  assert.equal(await opening, false);
  assert.equal(editor.project.name, "latest edit");
  assert.equal(editor.selectedFace, "here");
});

test("duplicating a loading screen does not discard edits made during publication", async t => {
  let complete, published;
  const delayed = new Promise(resolve => { complete = resolve; });
  const editor = await mount(t, Editor, (path, options) => {
    if (path === "/api/loading/list") return json({ screens: published ? ["original", "my_copy"] : [] });
    if (path.startsWith("/api/loading/assets?")) return json({ assets: [] });
    if (path === "/api/loading/project") {
      published = JSON.parse(options.body.get("json"));
      return delayed;
    }
    if (path.startsWith("/api/loading/project?")) return json(published);
  });
  editor.selectedFace = "original";
  editor.makeObject("text");
  editor.object.template = "before";
  const draft = editor.project;
  const saving = editor.duplicateLoadingProject();
  await flush();
  assert.equal(published.objects[0].template, "before");
  editor.object.template = "after";
  complete(json({ ok: true }));
  await saving;
  assert.equal(editor.project, draft);
  assert.equal(editor.project.objects[0].template, "after");
  assert.equal(editor.selectedFace, "original");
  assert.ok(editor.savedFaces.includes("my_copy"));
});

test("face preview respects clock format, seconds, language and weather independently", async t => {
  const appearance = { ...state.appearance, hourFormat: 1, showSeconds: true };
  const editor = await mount(t, Editor, path =>
    path === "/api/state" ? json({ ...state, appearance }) : undefined, undefined, "face");
  assert.equal(editor.format("{time} {meridiem}"), "04:42:37 PM");
  editor.project.translations = { greeting: { en: "Time {time_min}", fr: "Heure {time_min}" } };
  const expected = {
    en: ["Sunny", "Cloudy", "Rainy"], fr: ["Ensoleillé", "Nuageux", "Pluvieux"],
    es: ["Soleado", "Nublado", "Lluvioso"], de: ["Sonnig", "Bewölkt", "Regnerisch"],
    it: ["Soleggiato", "Nuvoloso", "Piovoso"],
  };
  const original = editor.projectJson();
  for (const [locale, labels] of Object.entries(expected)) {
    editor.previewLanguage = locale;
    for (const [index, condition] of ["sunny", "cloudy", "rainy"].entries()) {
      editor.setPreviewWeather(condition);
      assert.equal(editor.format("{weather}"), labels[index]);
      assert.equal(editor.format("macos8_{weather_asset}.png"), "macos8_" + condition + ".png");
      for (const twelve of [false, true]) {
        editor.previewHourFormat = Number(twelve);
        for (const seconds of [false, true]) {
          editor.values.show_time_seconds = seconds;
          const hour = twelve ? "04" : "16";
          assert.equal(editor.format("{time}"), hour + ":42" + (seconds ? ":37" : ""));
          assert.equal(editor.format("{hour_tens}{hour_ones} {time_seconds}"), hour + " " + hour + ":42:37");
          assert.equal(editor.format("{tr.greeting}"), (locale === "fr" ? "Heure " : "Time ") + hour + ":42");
          assert.equal(editor.isVisible("show_time_seconds == true"), seconds);
        }
      }
    }
  }
  editor.values.weather_available = false;
  assert.equal(editor.format("{weather}"), "--");
  assert.equal(editor.projectJson(), original);
});

test("random text preview matches firmware bucket boundaries including a zero interval", async t => {
  const editor = await mount(t, Editor, () => {}, undefined, "face");
  const layer = { type: "text", random: ["alpha", "beta", "gamma"] };
  for (const [interval, duration] of [[0, 1], [1, 1], [60, 60], [undefined, 60]]) {
    editor.project.random_interval_seconds = interval;
    for (let bucket = 0; bucket < 7; bucket++) {
      for (const delta of [0, duration - 1]) {
        editor.tick = bucket * duration + delta;
        assert.equal(editor.randomText(layer), layer.random[bucket % 3]);
      }
    }
  }
});

test("arrow keys edit native controls without moving the selected layer", async t => {
  const editor = await mount(t, Editor);
  editor.makeObject("text");
  const y = editor.object.y;
  const down = () => Object.assign(new Event("keydown", { cancelable: true }), { key: "ArrowDown" });
  for (const tagName of ["SELECT", "INPUT", "TEXTAREA"]) {
    document.activeElement = { tagName };
    assert.equal(window.dispatchEvent(down()), true, tagName);
  }
  document.activeElement = { isContentEditable: true };
  assert.equal(window.dispatchEvent(down()), true);
  document.activeElement = { tagName: "CANVAS" };
  const handled = down();
  handled.preventDefault();
  window.dispatchEvent(handled);
  assert.equal(editor.object.y, y);
  assert.equal(window.dispatchEvent(down()), false);
  assert.equal(editor.object.y, y + 1);
});

test("loading labels translate once and keep clock tokens literal in pixels and selection bounds", async t => {
  const editor = await mount(t, Editor);
  const literal = "Time {time_min}{newline}";
  editor.project.translations = { hello: { en: literal + "\nOK", fr: "" } };
  editor.previewLanguage = "fr";
  const label = { type: "text", template: "{tr.hello}", x: 1, y: 1, font_family: "test" };
  const dot = { advance: 1, lineHeight: 1, baseLine: 0, width: 1, height: 1, offsetX: 0, offsetY: 0, pixels: "1" };
  for (let code = 0; code < 128; code++) editor.glyphs.set("test:" + code, dot);
  assert.deepEqual(editor.objectBounds(label), { x: 1, y: 1, w: literal.length, h: 2 });
  document.createElement = () => ({ getContext: () => ({}) });
  const points = [];
  editor.pixelText({ fillRect(x, y) { points.push([x, y]); } }, label);
  assert.equal(points.length, literal.length + 2);
  assert.deepEqual(points.slice(-2), [[1, 2], [2, 2]]);
  assert.equal(editor.format("plugin_{i2c}.png", { i2c: "0x38" }), "plugin_0x38.png");
});

test("editor history restores local images, groups drags and branches after undo", async t => {
  const editor = await mount(t, Editor);
  const image = {};
  const layer = { id: "local", type: "image", template: "icon.png", x: 1, y: 1 };
  editor.imageCache.setLocal(layer, image);
  editor.project.objects.push(layer);
  editor.selected = 0;
  await nextTick();
  editor.drag = {};
  editor.object.x = 2;
  await nextTick();
  editor.object.x = 3;
  editor.endDrag();
  await nextTick();
  editor.removeObject();
  await nextTick();
  editor.undo();
  assert.equal(editor.object.x, 3);
  assert.equal(editor.imageCache.capture(editor.project).get("local").image, image);
  editor.undo();
  assert.equal(editor.object.x, 1);
  editor.redo();
  assert.equal(editor.object.x, 3);
  editor.undo();
  editor.object.y = 5;
  await nextTick();
  assert.equal(editor.canRedo, false);
  editor.newProject();
  await nextTick();
  assert.equal(editor.canUndo, false);
});

test("tap zones are undoable and do not paint into the clock face preview", async t => {
  const editor = await mount(t, Editor, undefined, undefined, "face");
  editor.addTapZone();
  await nextTick();
  const zone = editor.object;
  assert.equal(zone.tap_action, "timer");
  const painted = [];
  const ctx = {
    beginPath() {}, rect() {}, fillRect(...rect) { painted.push(rect); },
    strokeRect(...rect) { painted.push(rect); }, save() {}, restore() {}, setLineDash() {},
  };
  const canvas = { getContext: () => ctx };
  editor.drawProject(canvas, editor.project, false);
  assert.deepEqual(painted, [[0, 0, 304, 224]]);
  editor.drawProject(canvas, editor.project, true);
  assert.deepEqual(painted[2], [zone.x, zone.y, zone.width, zone.height]);
  editor.undo();
  assert.equal(editor.project.objects.length, 0);
  editor.redo();
  assert.equal(editor.object.tap_action, "timer");
});

test("the tap preview includes both endpoints and the stroke of a reversed line", async t => {
  const editor = await mount(t, Editor, undefined, undefined, "face");
  const layer = { type: "line", x: 25, y: 30, width: -15, height: 0, stroke_width: 3, tap_action: "world" };
  assert.deepEqual(editor.objectBounds(layer), { x: 9, y: 29, w: 18, h: 3 });
});

test("widget presets create editable, undoable layers with valid firmware tokens", async t => {
  const editor = await mount(t, Editor, undefined, undefined, "face");
  for (const key of ["time", "date", "weather", "internal_temp", "timer_remaining"]) {
    editor.widget.kind = key;
    editor.widget.size = 32;
    editor.widget.color = "#aabbcc";
    editor.addWidget();
    await nextTick();
    assert.ok(editor.object.template.includes("{" + key + "}"));
    assert.equal(editor.object.font_family, "lv_font_chicago_32");
    assert.equal(editor.object.stroke, "#aabbcc");
  }
  editor.undo();
  assert.equal(editor.project.objects.length, 4);
  assert.equal(editor.object.template, "{internal_temp}{temperature_unit}");
});

test("restricted Maclock Plus panes discard private data on close and when access expires", async (t) => {
  const { default: Pane } = await import("../src/apps/PlusPane.vue");
  const original = globalThis.fetch;
  t.after(() => { globalThis.fetch = original; });
  globalThis.fetch = async () => json({ items: ["private appointment"] });
  const app = renderer.createApp({ ...Pane, render: () => null }, {
    restricted: true, section: "calendar", language: 0,
  });
  const pane = app.mount({}).$.setupState;
  t.after(() => app.unmount());
  pane.toggle({ target: { open: true } });
  await flush();
  assert.equal(pane.data.items[0], "private appointment");
  pane.toggle({ target: { open: false } });
  assert.equal(pane.data, null);
  pane.toggle({ target: { open: true } });
  await flush();
  globalThis.fetch = async () => new Response(null, { status: 403 });
  await pane.request();
  assert.equal(pane.data, null);
  assert.match(pane.status, /Unlock/);
});

test("failed and missing glyphs are cached and painted locally without request loops", async t => {
  const calls = [];
  const editor = await mount(t, Editor, path => {
    if (!path.includes("/glyph?")) return;
    calls.push(path);
    if (path.endsWith("__65")) throw new Error("offline");
    return json(null);
  });
  const letters = [];
  document.createElement = () => ({ getContext: () => ({ fillStyle: "#121212" }) });
  const ctx = { save() {}, restore() {}, fillText: letter => letters.push(letter) };
  const layer = { type: "text", template: "AB", font_size: 24, width: 100, x: 0, y: 0 };
  editor.pixelText(ctx, layer);
  await flush();
  letters.length = 0;
  editor.pixelText(ctx, layer);
  await flush();
  assert.equal(calls.length, 2);
  assert.deepEqual(letters, ["A", "B"]);
});

test("cleanup protects image revisions reachable through undo or redo", async t => {
  const names = ["a", "b"].map(c => "rev_" + c.repeat(24) + "_0.png");
  let deletes = 0;
  const editor = await mount(t, Editor, (path, options) => {
    if (path.startsWith("/api/project/orphans?")) return json({ images: names.map(name => ({ name, bytes: 42 })) });
    if (options?.method === "POST") ++deletes;
  });
  editor.selectedFace = "custom";
  window.confirm = () => true;
  for (const template of names) {
    editor.project.objects = [{ id: "test", type: "image", template }];
    await nextTick();
  }
  editor.undo();
  await editor.cleanUnusedImages();
  editor.redo();
  await editor.cleanUnusedImages();
  assert.equal(deletes, 0);
});
