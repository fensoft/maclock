import { computed, onBeforeUnmount, shallowReactive, watch } from "vue";
import { postForm } from "./api";

// Each entry owns a detached revision. A response can retire only the exact
// revision it posted, even when the user has since reverted to an earlier value.
export function useAutosave({ activeApp, panelState, editableSnapshot, busy, onSaved, onError }) {
  const pending = shallowReactive(new Map());
  const ready = new Set();
  const timers = new Map();
  const unsaved = computed(() => pending.size > 0);
  const saveFailed = computed(() => [...pending.values()].some(entry => entry.failed));
  let disposed = false;

  function schedule(section, delay = 500) {
    ready.delete(section);
    window.clearTimeout(timers.get(section));
    timers.set(section, window.setTimeout(() => {
      timers.delete(section);
      ready.add(section);
      drain();
    }, delay));
  }

  watch(
    () => ({
      section: activeApp.value,
      panel: panelState.value,
      snapshot: editableSnapshot(activeApp.value),
    }),
    ({ section, panel, snapshot }, previous) => {
      // Navigation and state refreshes are not edits. Capture changes before
      // the active window can be closed or switched in the same event loop.
      if (!snapshot || panel !== previous.panel || section !== previous.section) return;
      const indexed = section === "alarms" || section === "timer";
      const items = indexed ? snapshot : [snapshot];
      let changed = false;
      items.forEach((item, index) => {
        const before = indexed ? previous.snapshot[index] : previous.snapshot;
        if (JSON.stringify(item) === JSON.stringify(before)) return;
        const key = indexed ? `${section}-${index}` : section;
        const values = JSON.parse(JSON.stringify(item));
        for (const field in values) {
          if (typeof values[field] === "boolean") values[field] = Number(values[field]);
        }
        if (indexed) values.index = index;
        if (section === "location") values.country = String(values.country || "").trim().toUpperCase();
        // A mode/delay change must not overwrite a scene edited on another device.
        if (section === "screensaver" && before.scene === item.scene && !pending.get(key)?.values.scene)
          delete values.scene;
        if (section === "screensaver" || section === "timer") values.action = "save";
        pending.set(key, { key, section, values });
        changed = true;
      });
      if (changed) schedule(section);
    },
    { flush: "sync" },
  );

  async function drain() {
    if (busy.value || !ready.size || disposed) return;
    const section = ready.values().next().value;
    ready.delete(section);
    const batch = [...pending.values()].filter(entry => entry.section === section);
    if (!batch.length) return;
    busy.value = "autosave";
    try {
      let saved = false;
      for (const entry of batch) {
        try {
          const result = await postForm(`/api/${section === "alarms" ? "alarm" : section}`, entry.values);
          if (result.ok !== true) throw new Error("Missing save acknowledgement");
          if (pending.get(entry.key) === entry) pending.delete(entry.key);
          saved = true;
        } catch {
          if (pending.get(entry.key) === entry) pending.set(entry.key, { ...entry, failed: true });
        }
      }
      if (saved && !disposed) await onSaved(section, batch);
      if (saveFailed.value && !disposed) onError();
    } finally {
      busy.value = "";
    }
  }

  watch(busy, () => { if (!busy.value) drain(); }, { flush: "sync" });

  function retrySaves() {
    for (const [key, entry] of pending) {
      if (!entry.failed) continue;
      pending.set(key, { ...entry, failed: false });
      schedule(entry.section, 0);
    }
  }

  function protectDrafts(state) {
    for (const { section, values } of pending.values()) {
      if (section === "timer") {
        // Keep only draft fields, so a Start/Cancel acknowledgement can
        // still update the running flag and remaining time immediately.
        const { minutes, sound, volume, label } = values;
        Object.assign(state.timers[values.index], { minutes, sound, volume, label });
        continue;
      }
      const field = section === "sounds" ? "systemSounds" : section;
      state[field] = panelState.value[field];
    }
  }

  function beforeUnload(event) {
    event.preventDefault();
    event.returnValue = true;
  }
  watch(unsaved, dirty => {
    if (dirty) window.addEventListener("beforeunload", beforeUnload);
    else window.removeEventListener("beforeunload", beforeUnload);
  }, { flush: "sync" });

  onBeforeUnmount(() => {
    disposed = true;
    for (const timer of timers.values()) window.clearTimeout(timer);
    window.removeEventListener("beforeunload", beforeUnload);
  });

  return { unsaved, saveFailed, retrySaves, protectDrafts };
}
