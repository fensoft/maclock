<script setup>
import NavigationSettings from "./NavigationSettings.vue";

defineProps({
  t: Function,
  panelState: Object,
  languageOptions: Array,
  faceOptions: Array,
  loadingScreenOptions: Array,
  hourFormatOptions: Array,
});
const iconSet = defineModel("iconSet");
const colonBlinkEnabled = defineModel("colonBlinkEnabled");
</script>

<template>
  <form class="panel-form" @submit.prevent>
    <label class="field">
      <span>{{ t("language") }}</span>
      <select v-model.number="panelState.appearance.language">
        <option
          v-for="(name, index) in languageOptions"
          :key="name"
          :value="index"
        >
          {{ name }}
        </option>
      </select>
    </label>

    <fieldset class="radio-box icon-sets">
      <legend>{{ t("browserIcons") }}</legend>
      <label class="classic-radio" data-icon-set="classic">
        <input v-model="iconSet" type="radio" name="iconSet" value="classic" />
        <span class="pixel-icon" data-icon="appearance" aria-hidden="true"></span>
        {{ t("classicIcons") }}
      </label>
      <label class="classic-radio" data-icon-set="mini">
        <input v-model="iconSet" type="radio" name="iconSet" value="mini" />
        <span class="pixel-icon" data-icon="appearance" aria-hidden="true"></span>
        {{ t("miniIcons") }}
      </label>
    </fieldset>

    <label class="field">
      <span>{{ t("clockFace") }}</span>
      <select v-model="panelState.appearance.customClockFace">
        <option
          v-for="face in faceOptions"
          :key="face.id"
          :value="face.id"
        >
          {{ face.name }}
        </option>
      </select>
    </label>

    <label class="field">
      <span>{{ t("loadingScreen") }}</span>
      <select v-model="panelState.appearance.loadingScreen">
        <option value="">{{ t("firstAvailable") }}</option>
        <option
          v-for="screen in loadingScreenOptions"
          :key="screen.id"
          :value="screen.id"
        >
          {{ screen.name }}
        </option>
      </select>
    </label>

    <label class="field"><span>{{ t("animationSpeed") }}</span><select v-model.number="panelState.appearance.animationSpeed"><option value="0">{{ t("slow") }}</option><option value="1">{{ t("normal") }}</option><option value="2">{{ t("fast") }}</option></select></label>
    <label class="check-line"><input v-model="colonBlinkEnabled" type="checkbox"><span>{{ t("colonBlink") }}</span></label>
    <label class="check-line"><input v-model="panelState.appearance.continuousSeconds" type="checkbox"><span>{{ t("continuousSeconds") }}</span></label>
    <label class="check-line"><input v-model="panelState.appearance.showSeconds" type="checkbox"><span>{{ t("showSeconds") }}</span></label>

    <fieldset class="radio-box">
      <legend>{{ t("hourFormat") }}</legend>
      <label
        v-for="(name, index) in hourFormatOptions"
        :key="name"
        class="classic-radio"
      >
        <input
          v-model.number="panelState.appearance.hourFormat"
          type="radio"
          :value="index"
        />
        <span>{{ name }}</span>
      </label>
    </fieldset>


    <label class="field">
      <span class="field-line">
        <span>{{ t("brightness") }}</span>
        <output>{{ panelState.appearance.brightness }} / 12</output>
      </span>
      <input
        v-model.number="panelState.appearance.brightness"
        type="range"
        min="0"
        max="12"
      />
    </label>

  </form>
  <NavigationSettings :language="Number(panelState.appearance.language)" />
</template>
