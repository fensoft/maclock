<script setup>

defineProps({
  t: Function,
  panelState: Object,
});
</script>

<template>
  <form class="panel-form" @submit.prevent>
    <label class="check-line">
      <input v-model="panelState.night.enabled" type="checkbox" />
      <span>{{ t("automaticDim") }}</span>
    </label>

    <div class="two-column">
      <label class="field">
        <span>{{ t("dimFrom") }}</span>
        <select v-model.number="panelState.night.start">
          <option v-for="hour in 24" :key="hour" :value="hour - 1">
            {{ String(hour - 1).padStart(2, "0") }}:00
          </option>
        </select>
      </label>
      <label class="field">
        <span>{{ t("normalAt") }}</span>
        <select v-model.number="panelState.night.end">
          <option v-for="hour in 24" :key="hour" :value="hour - 1">
            {{ String(hour - 1).padStart(2, "0") }}:00
          </option>
        </select>
      </label>
    </div>

    <hr />

    <label class="check-line">
      <input v-model="panelState.night.screenOff" type="checkbox" />
      <span>{{ t("screenOff") }}</span>
    </label>

    <label class="field">
      <span>{{ t("screenOffTime") }}</span>
      <select
        v-model.number="panelState.night.offHour"
        :disabled="!panelState.night.screenOff"
      >
        <option v-for="hour in 24" :key="hour" :value="hour - 1">
          {{ String(hour - 1).padStart(2, "0") }}:00
        </option>
      </select>
    </label>
    <p class="help-text">{{ t("wakeHelp") }}</p>

  </form>
</template>
