<script setup>
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  upcomingAlarmText: String,
  weekdays: Array,
  alarmWeekdayEnabled: Function,
  toggleAlarmWeekday: Function,
  sounds: Array,
  busy: String,
  previewSound: Function,
  volumeOptions: Array,
});
</script>

<template>
  <div class="upcoming-alarm-preview" role="status">
    <span class="pixel-icon" data-icon="alarm" aria-hidden="true"></span>
    <strong>{{ upcomingAlarmText }}</strong>
  </div>

  <div class="alarm-grid">
    <form
      v-for="(alarm, alarmIndex) in panelState.alarms"
      :key="alarmIndex"
      class="alarm-card"
      @submit.prevent
    >
      <div class="alarm-heading">
        <strong>{{ t("alarm") }} {{ alarmIndex + 1 }}</strong>
        <label class="switch-label">
          <input v-model="alarm.enabled" type="checkbox" />
          <span>{{ alarm.enabled ? t("on") : t("off") }}</span>
        </label>
      </div>

      <label class="field">
        <span>{{ t("alarmLabel") }}</span>
        <input
          v-model.trim="alarm.label"
          type="text"
          maxlength="24"
          :placeholder="`${t('alarm')} ${alarmIndex + 1}`"
        />
      </label>

      <div class="time-entry">
        <label>
          <span>{{ t("hour") }}</span>
          <input
            v-model.number="alarm.hour"
            type="number"
            min="0"
            max="23"
          />
        </label>
        <b aria-hidden="true">:</b>
        <label>
          <span>{{ t("minute") }}</span>
          <input
            v-model.number="alarm.minute"
            type="number"
            min="0"
            max="59"
          />
        </label>
      </div>

      <label class="check-line alarm-option">
        <input v-model="alarm.oneTime" type="checkbox" />
        <span>{{ t("oneTimeAlarm") }}</span>
      </label>

      <fieldset
        class="weekdays"
        :disabled="alarm.oneTime"
      >
        <legend>{{ t("repeat") }}</legend>
        <button
          v-for="(day, dayIndex) in weekdays"
          :key="dayIndex"
          type="button"
          :class="{
            selected: alarmWeekdayEnabled(alarm, dayIndex),
          }"
          :aria-pressed="alarmWeekdayEnabled(alarm, dayIndex)"
          @click="toggleAlarmWeekday(alarm, dayIndex)"
        >
          {{ day }}
        </button>
      </fieldset>

      <label class="field">
        <span>{{ t("sound") }}</span>
        <div class="sound-line">
          <select v-model="alarm.sound">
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
            :aria-label="t('previewAlarm')"
            :disabled="!!busy"
            @click="
              previewSound(alarm.sound, alarm.volume, true)
            "
          >
            ▶
          </MacButton>
        </div>
      </label>

      <label class="field">
        <span>{{ t("volume") }}</span>
        <select v-model.number="alarm.volume">
          <option
            v-for="(name, index) in volumeOptions"
            :key="name"
            :value="index"
          >
            {{ name }}
          </option>
        </select>
      </label>

      <div class="alarm-options">
        <label class="check-line">
          <input
            v-model="alarm.gradualVolume"
            type="checkbox"
          />
          <span>{{ t("gradualVolume") }}</span>
        </label>
        <label class="check-line">
          <input v-model="alarm.sunrise" type="checkbox" />
          <span>{{ t("sunriseScreen") }}</span>
        </label>
      </div>

    </form>
  </div>
</template>
