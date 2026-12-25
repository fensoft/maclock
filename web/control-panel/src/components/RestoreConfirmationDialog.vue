<script setup>
import { vDialogFocus } from "./dialogFocus";
import MacButton from "./MacButton.vue";
defineProps({ open: Boolean, file: Object, busy: String, t: Function });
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
              {{ label }}
            </label>
          </div>
          <p v-if="parts.includes(1)">{{ t('restoreConfirmNetwork') }}</p>
        </div>
        <div class="confirm-actions">
          <MacButton secondary :disabled="!!busy" @click="$emit('cancel')">{{ t('cancel') }}</MacButton>
          <MacButton danger default-action :disabled="!!busy || !parts.length" @click="$emit('confirm')">
            {{ busy === 'configuration-import' ? t('restoringBackup') : t('restoreBackup') }}
          </MacButton>
        </div>
      </section>
    </div>
  </Transition>
</template>

<style scoped>
.restore-groups { display:grid; gap:6px; margin:14px 0; grid-template-columns:repeat(auto-fit, minmax(145px,1fr)); }
.restore-groups label { display:flex; align-items:center; gap:6px; }
</style>
