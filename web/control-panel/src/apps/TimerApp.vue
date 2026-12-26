<script setup>
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  timerAction: Function,
  volumeOptions: Array,
  sounds: Array,
  busy: String,
  previewSound: Function,
});

function countdown(seconds) {
  return [Math.floor(seconds / 3600), Math.floor(seconds / 60) % 60, seconds % 60]
    .map(value => String(value).padStart(2, "0"))
    .join(":");
}
</script>

<template>
  <div class="alarm-grid timer-grid">
    <form
      v-for="(timer, index) in panelState.timers"
      :key="index"
      class="alarm-card"
      @submit.prevent="timerAction('start', index)"
    >
      <strong class="alarm-heading">{{ t("timer") }} {{ index + 1 }}</strong>
      <div
        class="timer-display"
        :class="{ active: timer.active }"
        aria-live="polite"
      >
        {{ timer.paused ? "Ⅱ " : "" }}{{ timer.active ? countdown(timer.remaining) : t("ready") }}
      </div>

      <label class="field">
        <span>{{ t("timerLabel") }}</span>
        <input
          v-model.trim="timer.label"
          type="text"
          maxlength="24"
          :placeholder="`${t('timer')} ${index + 1}`"
        />
      </label>

      <div class="timer-fields">
        <label class="field">
          <span>{{ t("minutes") }}</span>
          <input
            v-model.number="timer.minutes"
            type="number"
            min="1"
            max="1440"
          />
        </label>
        <label class="field">
          <span>{{ t("volume") }}</span>
          <select v-model.number="timer.volume">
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
          <select v-model="timer.sound">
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
                timer.sound,
                timer.volume,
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
          v-if="timer.active"
          danger
          :disabled="!!busy"
          @click="timerAction('cancel', index)"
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
  </div>
</template>
