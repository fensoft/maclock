<script setup>
import { ref, onBeforeUnmount } from "vue";
import { generateFace } from "./generator.js";
defineProps({ t: { type: Function, required: true } });
const emit = defineEmits(["design"]);
const prompt = ref(""), endpoint = ref(""), busy = ref(false), failed = ref(false);
let request;
onBeforeUnmount(() => request?.abort());
async function create() {
  const controller = request = new AbortController();
  const timer = setTimeout(() => controller.abort(), 20000);
  failed.value = false;
  busy.value = true;
  try {
    const project = await generateFace(prompt.value, endpoint.value, controller.signal);
    if (!controller.signal.aborted) emit("design", project);
  } catch { failed.value = true; }
  finally { clearTimeout(timer); busy.value = false; }
}
</script>
<template>
  <details>
    <summary>{{ t("editorDesign") }}</summary>
    <form class="face-editor__section" @submit.prevent="create">
      <textarea v-model="prompt" rows="3" maxlength="512" :placeholder="t('editorPrompt')" :aria-label="t('editorDesign')" required />
      <label>{{ t("editorEndpoint") }}
        <input v-model.trim="endpoint" type="url" autocomplete="off" placeholder="https://…" spellcheck="false">
      </label>
      <p class="face-editor__hint">{{ endpoint ? t('editorRemoteHint') : t('editorOfflineHint') }}</p>
      <span v-if="failed" role="alert">{{ t('editorDesignError') }}</span>
      <button :disabled="busy || !prompt.trim()">{{ busy ? '…' : t('editorGenerate') }}</button>
    </form>
  </details>
</template>
