<script setup>
import { ref, watch, shallowRef, onBeforeUnmount } from "vue";
import { readFont, drawLettering } from "./lettering.js";

defineProps({ t: { type: Function, required: true } });
const emit = defineEmits(["insert"]);
const font = shallowRef(null);
const canvas = ref(null), text = ref("Maclock"), size = ref(36), ink = ref("#101010");
const ready = ref(false), failed = ref(false);
let request = 0;
function release() {
  ++request;
  if (font.value) document.fonts.delete(font.value);
  font.value = null;
  ready.value = false;
}
onBeforeUnmount(release);
async function choose(event) {
  const file = event.target.files?.[0];
  if (!file) return;
  release();
  failed.value = false;
  const id = request;
  try {
    const loaded = await readFont(file);
    if (id !== request) return;
    document.fonts.add(loaded);
    font.value = loaded;
  } catch {
    if (id === request) failed.value = true;
  }
}
watch([font, size, ink, text], () => {
  ready.value = false;
  if (!font.value) return;
  try {
    drawLettering(canvas.value, font.value.family, text.value, size.value, ink.value);
    ready.value = true;
  } catch { /* Wait for a complete size and non-empty text. */ }
});
</script>

<template>
  <details>
    <summary>{{ t("editorLettering") }}</summary>
    <div class="face-editor__section">
      <p class="face-editor__hint">{{ t("editorLetteringHint") }}</p>
      <input type="file" accept=".ttf,.otf" :aria-label="t('editorLettering')" @change="choose">
      <span v-if="failed" role="alert">{{ t('editorFontError') }}</span>
      <label>{{ t('faceEditorText') }}<input v-model="text" maxlength="128"></label>
      <div class="settings">
        <label>{{ t('faceEditorFontSize') }}<input v-model.number="size" type="number" min="6" max="224"></label>
        <label>{{ t('faceEditorStroke') }}<input v-model="ink" type="color"></label>
      </div>
      <div v-show="ready" class="sample"><canvas ref="canvas" /></div>
      <button type="button" :disabled="!ready" @click="emit('insert', canvas.toDataURL())">
        {{ t('faceEditorAddObject') }}
      </button>
    </div>
  </details>
</template>

<style scoped>
.settings { display:grid; grid-template-columns: 1fr 1fr; gap:8px; }
input { width:100%; min-width:0; }
.sample { text-align:center; padding:8px; background:repeating-conic-gradient(#ddd 0 25%, #fff 0 50%) 0 0/12px 12px; }
canvas { max-width:100%; height:auto; vertical-align:middle; }
</style>
