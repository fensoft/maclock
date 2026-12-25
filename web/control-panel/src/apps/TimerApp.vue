<script setup>
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  timerAction: Function,
  timerText: String,
  volumeOptions: Array,
  sounds: Array,
  busy: String,
  previewSound: Function,
});
</script>

<template>
  <form class="panel-form" @submit.prevent="timerAction('start')">
    <div
      class="timer-display"
      :class="{ active: panelState.timer.active }"
      aria-live="polite"
    >
      {{ panelState.timer.active ? timerText : t("ready") }}
    </div>

    <div class="timer-fields">
      <label class="field">
        <span>{{ t("minutes") }}</span>
        <input
          v-model.number="panelState.timer.minutes"
          type="number"
          min="1"
          max="1440"
        />
      </label>
      <label class="field">
        <span>{{ t("volume") }}</span>
        <select v-model.number="panelState.timer.volume">
          <option
            v-for="(name, index) in volumeOptions"
            :key="name"
            :value="index"
          >
            {{ name }}
          </option>
        </select>
      </label>
    </div>

    <label class="field">
      <span>{{ t("sound") }}</span>
      <div class="sound-line">
        <select v-model="panelState.timer.sound">
          <option
            v-for="sound in sounds"
            :key="sound.path"
            :value="sound.path"
          >
            {{ sound.name }}
          </option>
        </select>
        <MacButton
          secondary
          :aria-label="t('previewTimer')"
          :disabled="!!busy"
          @click="
            previewSound(
              panelState.timer.sound,
              panelState.timer.volume,
              true,
            )
          "
        >
          ▶
        </MacButton>
      </div>
    </label>

    <div class="button-row button-row--split">
      <MacButton
        v-if="panelState.timer.active"
        danger
        :disabled="!!busy"
        @click="timerAction('cancel')"
      >
        {{ t("cancel") }}
      </MacButton>
      <MacButton
        default-action
        type="submit"
        :disabled="!!busy"
      >
        {{ t("start") }}
      </MacButton>
    </div>
  </form>
</template>
