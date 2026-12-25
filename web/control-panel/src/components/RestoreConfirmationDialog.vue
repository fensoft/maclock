<script setup>
import { vDialogFocus } from "./dialogFocus.js";
import MacButton from "./MacButton.vue";
defineProps({ open: Boolean, preview: Object, file: Object, busy: String, t: Function });
defineEmits(["cancel", "confirm"]);
const parts = defineModel("parts", { type: Array, required: true });
</script>

<template>
  <Transition name="dialog">
    <div v-if="open" class="dialog-shade" @click.self="!busy && $emit('cancel')">
      <section v-dialog-focus tabindex="-1" class="classic-confirm" role="alertdialog"
               aria-modal="true" aria-labelledby="restore-backup-title" aria-describedby="restore-backup-message">
        <div class="confirm-icon" aria-hidden="true">!</div>
        <div>
          <h2 id="restore-backup-title">{{ t('restoreConfirmTitle') }}</h2>
          <p id="restore-backup-message">{{ t('restoreConfirmMessage', { name: file?.name || '' }) }}</p>
          <div class="restore-groups">
            <label v-for="(label, index) in t('restoreGroups').split(' | ')" :key="index">
              <input v-model="parts" type="checkbox" :value="1 << index" :disabled="!!busy">
              {{ label }}<span v-if="preview?.counts?.[index] != null"> ({{ preview.counts[index] }})</span>
            </label>
          </div>
          <div v-if="preview" aria-live="polite">
            <p>{{ t('restoreSpace', { required: Math.ceil(preview.required / 1024), free: Math.floor(preview.available / 1024) }) }}</p>
            <p v-if="preview.missingProjects?.length" class="missing-projects">
              <strong>{{ t('restoreMissingProjects') }}:</strong> {{ preview.missingProjects.join(', ') }}
            </p>
            <strong v-if="preview.mqttConflict">{{ t('restoreMqttConflict') }}</strong>
            <strong v-if="!preview.fits">{{ t('restoreFull') }}</strong>
            <details v-for="group in ['replace', 'add']" :key="group" :open="group === 'replace' && !!preview[group].length">
              <summary>{{ group === 'replace' ? t('restoreReplace') : t('restoreAdd') }} ({{ preview[group].length }})</summary>
              <ul><li v-for="path in preview[group]" :key="path">{{ path }}</li></ul>
            </details>
          </div>
          <p v-if="parts.includes(1)">{{ t('restoreConfirmNetwork') }}</p>
        </div>
        <div class="confirm-actions">
          <MacButton secondary :disabled="!!busy" @click="$emit('cancel')">{{ t('cancel') }}</MacButton>
          <MacButton danger default-action :disabled="!!busy || !parts.length || preview?.fits === false || preview?.mqttConflict" @click="$emit('confirm')">
            {{ !preview ? t('restorePreview') : busy === 'configuration-import' ? t('restoringBackup') : t('restoreBackup') }}
          </MacButton>
        </div>
      </section>
    </div>
  </Transition>
</template>

<style scoped>
.missing-projects { overflow-wrap: anywhere; }
.restore-groups { display:grid; gap:6px; margin:14px 0; grid-template-columns:repeat(auto-fit, minmax(145px,1fr)); }
.restore-groups label { display:flex; align-items:center; gap:6px; }
</style>
