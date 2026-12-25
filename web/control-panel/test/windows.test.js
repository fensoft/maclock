import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { registerHooks } from "node:module";
import test from "node:test";
import { h } from "vue";
import { renderToString } from "vue/server-renderer";
import { parse, compileScript } from "vue/compiler-sfc";
import { translate } from "../src/i18n.js";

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
