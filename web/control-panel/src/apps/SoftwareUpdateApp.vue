<script setup>
import { ref } from "vue";
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  busy: String,
  checkForUpdates: Function,
  installUpdate: Function,
  dismissUpdate: Function,
  rebootForUpdate: Function,
  chooseFirmware: Function,
});
const firmwareFileInput = ref(null);
</script>

<template>
  <section class="panel-form update-panel">
    <div class="update-computer" aria-hidden="true">
      <span>1.0</span>
    </div>

    <dl class="location-summary update-summary">
      <div>
        <dt>{{ t("installedFirmware") }}</dt>
        <dd>{{ panelState.update.currentVersion }}</dd>
      </div>
      <div>
        <dt>{{ t("installedAssets") }}</dt>
        <dd>{{ panelState.update.assetVersion }}</dd>
      </div>
      <div>
        <dt>{{ t("latestRelease") }}</dt>
        <dd>
          {{ panelState.update.latestVersion || t("notChecked") }}
        </dd>
      </div>
      <div>
        <dt>{{ t("changedAssets") }}</dt>
        <dd>{{ panelState.update.changedAssets }}</dd>
      </div>
      <div v-if="panelState.update.projectConflicts > 0">
        <dt>{{ t("preservedProjects") }}</dt>
        <dd>{{ panelState.update.projectConflicts }}</dd>
      </div>
    </dl>

    <div
      class="update-status"
      :class="{
        error: panelState.update.stage === 'error',
        ready: panelState.update.rebootRequired,
      }"
      role="status"
      aria-live="polite"
    >
      <strong>{{ t(`updateStage_${panelState.update.stage}`) }}</strong>
      <span>{{ panelState.update.message }}</span>
    </div>

    <div
      v-if="panelState.update.busy"
      class="update-progress"
      role="progressbar"
      :aria-valuenow="panelState.update.progress"
      aria-valuemin="0"
      aria-valuemax="100"
    >
      <span
        :style="{ width: `${panelState.update.progress}%` }"
      ></span>
    </div>

    <p
      v-if="panelState.update.releaseNotes"
      class="update-release-notes"
    >
      {{ panelState.update.releaseNotes }}
    </p>

    <div class="button-row update-actions">
      <MacButton
        secondary
        :disabled="!!busy || panelState.update.busy"
        @click="checkForUpdates"
      >
        {{ t("checkNow") }}
      </MacButton>
      <MacButton
        v-if="panelState.update.available"
        default-action
        :disabled="!!busy || panelState.update.busy"
        @click="installUpdate"
      >
        {{ t("installUpdate") }}
      </MacButton>
      <MacButton
        v-if="panelState.update.available"
        secondary
        :disabled="!!busy"
        @click="dismissUpdate('later')"
      >
        {{ t("later") }}
      </MacButton>
      <MacButton
        v-if="panelState.update.available"
        secondary
        :disabled="!!busy"
        @click="dismissUpdate('ignore')"
      >
        {{ t("ignoreVersion") }}
      </MacButton>
      <MacButton
        v-if="panelState.update.rebootRequired"
        default-action
        :disabled="!!busy"
        @click="rebootForUpdate"
      >
        {{ t("rebootNow") }}
      </MacButton>
    </div>

    <section class="firmware-upload">
      <h2>{{ t("manualFirmware") }}</h2>
      <p class="help-text">{{ t(panelState.update.acceptsBin ? "manualFirmwareLegacy" : "manualFirmwareWarning") }}</p>
      <MacButton
        secondary
        :disabled="!!busy || panelState.update.busy"
        @click="firmwareFileInput?.click()"
      >
        {{ t(panelState.update.acceptsBin ? "chooseLegacyFirmware" : "chooseFirmware") }}
      </MacButton>
      <input
        ref="firmwareFileInput"
        class="visually-hidden"
        type="file"
        :accept="panelState.update.acceptsBin ? '.uf2,.bin' : '.uf2'"
        @change="chooseFirmware"
      />
    </section>
  </section>
</template>
