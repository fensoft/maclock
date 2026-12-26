<script setup>
import { ref, watch, computed, onBeforeUnmount } from "vue";
import { catalogFaces, offlineFaces, installFace } from "./catalog.js";
import { remoteJson } from "./generator.js";
import { saveClockFace } from "../api";

const props = defineProps({ t: Function, existing: Array });
const emit = defineEmits(["preview", "design", "installed"]);
const url = ref(""), faces = ref(offlineFaces()), index = ref(0), preview = ref(null);
const busy = ref(false), message = ref(""), open = ref(false);
const draft = computed(() => faces.value[index.value]);
watch([open, draft], () => {
  message.value = "";
  emit("preview", open.value ? { canvas: preview.value, project: draft.value } : null);
}, { flush: "post" });
let request;
onBeforeUnmount(() => request?.abort());

async function load() {
  const controller = request = new AbortController();
  const timer = setTimeout(() => controller.abort(), 15000);
  busy.value = true;
  try {
    const list = url.value
      ? catalogFaces(await remoteJson(url.value, { signal: controller.signal }, 32768))
      : offlineFaces();
    index.value = 0;
    faces.value = list;
  } catch { message.value = props.t("editorCatalogError"); }
  finally { clearTimeout(timer); busy.value = false; }
}

async function install() {
  busy.value = true;
  try {
    const name = await installFace(draft.value, props.existing, saveClockFace);
    message.value = props.t("editorInstalled", { name });
    emit("installed");
  } catch { message.value = props.t("faceEditorSaveFailed", { project: props.t("clockFace") }); }
  finally { busy.value = false; }
}
</script>

<template>
  <details @toggle="open = $event.target.open">
    <summary>{{ t("editorShop") }}</summary>
    <div class="face-editor__section">
      <form class="row" @submit.prevent="load">
        <input v-model.trim="url" :placeholder="t('editorCatalogUrl')" :aria-label="t('editorCatalogUrl')" type="url" autocomplete="off">
        <button :disabled="busy">{{ url ? t("editorFetch") : t("editorBuiltIn") }}</button>
      </form>
      <select v-model="index" :disabled="busy" :aria-label="t('clockFace')">
        <option v-for="(face, i) of faces" :key="i" :value="i">{{ face.name }}</option>
      </select>
      <canvas ref="preview" width="304" height="224" :aria-label="draft.name" />
      <div class="row">
        <button type="button" :disabled="busy" @click="emit('design', draft)">{{ t("edit") }}</button>
        <button type="button" :disabled="busy" @click="install">{{ t("editorInstall") }}</button>
      </div>
      <span v-if="message" role="status">{{ message }}</span>
    </div>
  </details>
</template>
<style scoped>
.row { display:grid; grid-template-columns:minmax(0,1fr) auto; gap:5px; }
input,select { min-width:0; }
canvas { width:100%; max-width:304px; height:auto; border:1px solid; justify-self:center; image-rendering:pixelated; }
</style>
