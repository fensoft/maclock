<script setup>
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  chimeOptions: Array,
  sounds: Array,
  busy: String,
  previewSound: Function,
  volumeOptions: Array,
});
</script>

<template>
  <form class="panel-form" @submit.prevent>
    <label class="field">
      <span>{{ t("schedule") }}</span>
      <select v-model.number="panelState.chime.mode">
        <option
          v-for="(name, index) in chimeOptions"
          :key="name"
          :value="index"
        >
          {{ name }}
        </option>
      </select>
    </label>

    <label class="field">
      <span>{{ t("sound") }}</span>
      <div class="sound-line">
        <select v-model="panelState.chime.sound">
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
          :aria-label="t('previewChime')"
          :disabled="!!busy"
          @click="
            previewSound(
              panelState.chime.sound,
              panelState.chime.volume,
              true,
            )
          "
        >
          ▶
        </MacButton>
      </div>
    </label>

    <label class="field">
      <span>{{ t("volume") }}</span>
      <select v-model.number="panelState.chime.volume">
        <option
          v-for="(name, index) in volumeOptions"
          :key="name"
          :value="index"
        >
          {{ name }}
        </option>
      </select>
    </label>

    <label class="check-line">
      <input v-model="panelState.chime.quiet" type="checkbox" />
      <span>{{ t("quietHours") }}</span>
    </label>

    <div class="two-column">
      <label class="field">
        <span>{{ t("quietFrom") }}</span>
        <select v-model.number="panelState.chime.quietStart">
          <option v-for="hour in 24" :key="hour" :value="hour - 1">
            {{ String(hour - 1).padStart(2, "0") }}:00
          </option>
        </select>
      </label>
      <label class="field">
        <span>{{ t("resumeAt") }}</span>
        <select v-model.number="panelState.chime.quietEnd">
          <option v-for="hour in 24" :key="hour" :value="hour - 1">
            {{ String(hour - 1).padStart(2, "0") }}:00
          </option>
        </select>
      </label>
    </div>

  </form>
</template>
