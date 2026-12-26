import { computed, ref, watch } from "vue";

// JSON snapshots never clone decoded image data. Maps share immutable local
// entries and let the browser reclaim removed pixels as old steps fall off.
export function editorHistory(project, selected, drag, images) {
  const steps = [];
  const cursor = ref(-1), count = ref(0);
  function snapshot() {
    const json = JSON.stringify(project.value);
    const assets = new Set(project.value.objects.flatMap(item =>
      item.type === "image" ? [item.template, item.source, item.assetName] : []));
    return { json, selected: selected.value, images: images.snapshot(), assets };
  }
  function reset() {
    steps.splice(0, steps.length, snapshot());
    cursor.value = 0;
    count.value = 1;
  }
  function record() {
    if (drag.value) return;
    const entry = snapshot();
    const current = steps[cursor.value];
    if (entry.json === current.json) {
      current.selected = entry.selected;
      return;
    }
    steps.splice(cursor.value + 1, Infinity, entry);
    if (steps.length > 51) steps.shift();
    cursor.value = steps.length - 1;
    count.value = steps.length;
  }
  function move(delta) {
    if (drag.value) return;
    record();
    const entry = steps[cursor.value + delta];
    if (!entry) return;
    cursor.value += delta;
    images.restore(entry.images);
    project.value = JSON.parse(entry.json);
    selected.value = entry.selected;
  }
  reset();
  watch([project, selected, drag], record, { deep: true });
  return {
    resetHistory: reset,
    historyUses: file => steps.some(step => step.assets.has(file)),
    canUndo: computed(() => cursor.value > 0),
    canRedo: computed(() => cursor.value + 1 < count.value),
    undo: () => move(-1), redo: () => move(1),
  };
}
