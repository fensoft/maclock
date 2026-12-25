<script setup>
import { computed, ref } from "vue";
import MacButton from "../components/MacButton.vue";

const props = defineProps({ t: Function, busy: String, unsaved: Boolean });
const emit = defineEmits(["download", "choose"]);
const fileInput = ref(null);
const effects = computed(() => props.t("backupEffects").split(" | "));

function choose(event) {
  emit("choose", event);
  // Keep the selected File in the transfer controller, not the DOM.
  event.target.value = "";
}
</script>

<template>
  <section class="panel-form backup-panel">
    <div class="backup-disk-stack" aria-hidden="true"><span></span><span></span></div>
    <div>
      <h2>{{ t("backupTitle") }}</h2>
      <p class="help-text">{{ t("backupDescription") }}</p>
      <p class="help-text">{{ t("backupExcludesPassword") }}</p>
    </div>
    <table class="backup-contents">
      <thead>
        <tr><th scope="col">{{ t("backupIncluded") }}</th><th scope="col">{{ t("backupWhenSelected") }}</th></tr>
      </thead>
      <tbody>
        <tr v-for="(label, index) in t('restoreGroups').split(' | ')" :key="index">
          <th scope="row">{{ label }}</th>
          <td>{{ effects[index] }}</td>
        </tr>
      </tbody>
    </table>
    <section class="backup-action">
      <h2>{{ t("exportBackup") }}</h2>
      <p class="help-text">{{ t("exportBackupHelp") }}</p>
      <MacButton default-action :disabled="!!busy || unsaved" @click="emit('download')">
        {{ busy === "configuration-export" ? t("preparingBackup") : t("downloadBackup") }}
      </MacButton>
    </section>
    <section class="backup-action">
      <h2>{{ t("restoreBackup") }}</h2>
      <p class="help-text">{{ t("restoreBackupHelp") }}</p>
      <MacButton secondary :disabled="!!busy || unsaved" @click="fileInput?.click()">
        {{ t("chooseBackup") }}
      </MacButton>
      <input ref="fileInput" class="visually-hidden" type="file" accept=".zip,application/zip" @change="choose" />
    </section>
  </section>
</template>
