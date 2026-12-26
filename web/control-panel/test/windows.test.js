import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { registerHooks } from "node:module";
import test from "node:test";
import { h } from "vue";
import { renderToString } from "vue/server-renderer";
import { parse, compileScript } from "vue/compiler-sfc";
import { languageCodes, translate } from "../src/i18n.js";

registerHooks({
  load(url, context, next) {
    if (!url.endsWith(".vue")) return next(url, context);
    const { descriptor } = parse(readFileSync(new URL(url), "utf8"), { filename: url });
    return { shortCircuit: true, format: "module", source: compileScript(descriptor, { id: url, inlineTemplate: true }).content };
  },
});

test("backup renders five locales and blocks transfers while busy or dirty", async () => {
  const { default: Backup } = await import("../src/apps/ConfigurationBackupApp.vue");
  for (let locale = 0; locale < 5; locale++) {
    const t = (key, values) => translate(locale, key, values);
    for (const [busy, unsaved] of [["", false], ["", true], ["configuration-export", false]]) {
      const html = await renderToString(h(Backup, { busy, unsaved, t }));
      assert.ok(html.includes(t(busy ? "preparingBackup" : "downloadBackup")));
      assert.equal((html.match(/<button[^>]* disabled/g) || []).length, busy || unsaved ? 2 : 0);
      assert.match(html, /accept=".zip,application\/zip"/);
    }
  }
});

test("backup coverage matches the seven restore categories in every manual", async () => {
  const { default: Backup } = await import("../src/apps/ConfigurationBackupApp.vue");
  for (const [locale, code] of languageCodes.entries()) {
    const t = key => translate(locale, key);
    const html = await renderToString(h(Backup, { busy: "", unsaved: false, t }));
    const file = code === "en" ? "manual.md" : `manual.${code}.md`;
    const manual = readFileSync(new URL(`../../../${file}`, import.meta.url), "utf8");
    const groups = t("restoreGroups").split(" | ");
    const effects = t("backupEffects").split(" | ");
    assert.equal(groups.length, 7);
    assert.equal(effects.length, groups.length);
    assert.equal((html.match(/<th scope="row">/g) || []).length, groups.length);
    groups.forEach((name, i) => {
      assert.ok(html.includes(`<th scope="row">${name}</th><td>${effects[i]}</td>`), name);
      assert.ok(manual.includes(`| ${name} | ${effects[i]} |`), file);
    });
    assert.ok(html.includes(t("backupExcludesPassword")));
    assert.ok(manual.includes(t("backupExcludesPassword")));
  }
});

test("unavailable projects warn without blocking a settings-only restore", async () => {
  const { default: Dialog } = await import("../src/components/RestoreConfirmationDialog.vue");
  const t = (key, values) => translate(1, key, values);
  const preview = { fits: true, required: 1, available: 2, replace: [], add: [],
                    missingProjects: ["clockface/mine", "loading/custom"] };
  const html = await renderToString(h(Dialog, { open: true, parts: [1], preview, busy: "", t }));
  assert.ok(html.includes(t("restoreMissingProjects")));
  assert.ok(html.includes("clockface/mine, loading/custom"));
  assert.doesNotMatch(html, /<button[^>]* disabled/);
});

test("dialog focuses Cancel, wraps in both directions and returns focus", async () => {
  const { vDialogFocus } = await import("../src/components/dialogFocus.js");
  const ownerDocument = new EventTarget();
  const control = () => ({ focus() { ownerDocument.activeElement = this; }, isConnected: true });
  const trigger = control(), cancel = control(), confirm = control();
  const dialog = { ...control(), ownerDocument, querySelectorAll: () => [cancel, confirm] };
  trigger.focus();
  vDialogFocus.mounted(dialog);
  assert.equal(ownerDocument.activeElement, cancel);
  const tab = shiftKey => ownerDocument.dispatchEvent(Object.assign(new Event("keydown", { cancelable: true }), { key: "Tab", shiftKey }));
  assert.equal(tab(true), false);
  assert.equal(ownerDocument.activeElement, confirm);
  assert.equal(tab(false), false);
  assert.equal(ownerDocument.activeElement, cancel);
  vDialogFocus.beforeUnmount(dialog);
  assert.equal(ownerDocument.activeElement, trigger);
  assert.equal(tab(false), true);
});

test("every extracted pane owns its content and resolves its template bindings", () => {
  for (const pane of ["Appearance", "Location", "Screensaver", "Timer", "Alarms",
    "NightMode", "HourlyChime", "Mqtt", "MiniVmacFiles", "SoftwareUpdate", "SoundManager"]) {
    const filename = pane + "App.vue";
    const source = readFileSync(new URL("../src/apps/" + filename, import.meta.url), "utf8");
    const { descriptor } = parse(source, { filename });
    assert.doesNotMatch(descriptor.template.content, /<slot/, pane);
    const compiled = compileScript(descriptor, { id: pane, inlineTemplate: true });
    assert.deepEqual(compiled.content.match(/_ctx\.\w+/g) || [], [], pane);
  }
});

test("update panel reports only actual project conflicts in five languages", async () => {
  const { default: Update } = await import("../src/apps/SoftwareUpdateApp.vue");
  for (const [locale] of languageCodes.entries()) {
    const t = key => translate(locale, key);
    const render = projectConflicts => renderToString(h(Update, {
      panelState: { update: { stage: "idle", projectConflicts } }, busy: "", t,
    }));
    const label = t("preservedProjects");
    assert.ok((await render(3)).includes(`<dt>${label}</dt><dd>3</dd>`));
    assert.ok(!(await render(0)).includes(label));
    assert.ok(!(await render(undefined)).includes(label));
  }
});

test("timer shows the live countdown and disables actions while busy", async () => {
  const { default: Timer } = await import("../src/apps/TimerApp.vue");
  const html = await renderToString(h(Timer, {
    panelState: { timers: [
      { active: true, minutes: 1, remaining: 55, label: "Tea" },
      { active: true, minutes: 8, remaining: 373, label: "Eggs" },
      { active: false, minutes: 30, remaining: 0, label: "Break" },
    ] },
    busy: "timer", t: key => key, volumeOptions: [], sounds: [],
  }));
  assert.match(html, /00:00:55/);
  assert.match(html, /00:06:13/);
  assert.match(html, /Break/);
  assert.match(html, /<button[^>]* disabled/);
});

test("restore dialog updates keyboard order as categories and details change", async () => {
  const { vDialogFocus } = await import("../src/components/dialogFocus.js");
  const ownerDocument = new EventTarget();
  const control = tagName => ({ tagName, focus() { ownerDocument.activeElement = this; } });
  const box = control("INPUT"), details = control("SUMMARY");
  const cancel = control("BUTTON"), confirm = control("BUTTON");
  let controls = [box, cancel, confirm];
  const dialog = { ...control("SECTION"), ownerDocument, querySelectorAll(selector) {
    return controls.filter(item => selector.includes(item.tagName.toLowerCase()));
  } };
  const button = control("BUTTON");
  button.isConnected = true;
  button.focus();
  vDialogFocus.mounted(dialog);
  const tab = shiftKey => ownerDocument.dispatchEvent(Object.assign(
    new Event("keydown", { cancelable: true }), { key: "Tab", shiftKey }));
  assert.equal(ownerDocument.activeElement, cancel);
  tab(true);
  assert.equal(ownerDocument.activeElement, box);
  controls = [];
  tab(false);
  assert.equal(ownerDocument.activeElement, dialog);
  controls = [box, details, cancel, confirm];
  tab(true);
  assert.equal(ownerDocument.activeElement, confirm);
  tab(false);
  tab(false);
  assert.equal(ownerDocument.activeElement, details);
  vDialogFocus.beforeUnmount(dialog);
  assert.equal(ownerDocument.activeElement, button);
});
