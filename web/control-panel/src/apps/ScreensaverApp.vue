<script setup>
import { nextTick, ref } from "vue";
import MacButton from "../components/MacButton.vue";
import SaverStudio from "../components/SaverStudio.vue";
import { studioMode } from "../saverStudio.js";

const props = defineProps({
  t: Function,
  panelState: Object,
  screensaverOptions: Array,
  busy: String,
  screensaverAction: Function,
  screensaverDelayOptions: Array,
  chooseScreensaverPhoto: Function,
  screensaverPhotos: Array,
  screensaverPhotoUrl: Function,
  removeScreensaverPhoto: Function,
});
const screensaverPhotoInput = ref(null);
const studio = ref(null);

async function openStudio() {
  props.panelState.screensaver.mode = studioMode;
  await nextTick();
  studio.value?.$el.scrollIntoView({ block: "start" });
}
</script>

<template>
  <form
    class="panel-form"
    @submit.prevent
  >
    <div
      class="saver-status"
      :class="{ active: panelState.screensaver.active }"
      role="status"
    >
      <span aria-hidden="true"></span>
      {{
        panelState.screensaver.active
          ? t("screensaverRunning")
          : t("screensaverReady")
      }}
    </div>

    <MacButton v-if="panelState.screensaver.scene" @click="openStudio">
      {{ t("studioEditor") }} · {{ t("saverStudio") }}
    </MacButton>

    <fieldset class="radio-box screensaver-modes">
      <legend>{{ t("screensaverMode") }}</legend>
      <div
        v-for="(name, index) in screensaverOptions"
        :key="name"
        class="screensaver-mode-row"
      >
        <label class="classic-radio">
          <input
            v-model.number="panelState.screensaver.mode"
            type="radio"
            :value="index"
          />
          <span>{{ name }}</span>
        </label>
        <MacButton
          class="screensaver-play"
          :disabled="!!busy || index === 0"
          :aria-label="`${t('launchNow')}: ${name}`"
          :title="`${t('launchNow')}: ${name}`"
          @click="screensaverAction('launch', index)"
        >
          ▶
        </MacButton>
      </div>
    </fieldset>

    <SaverStudio
      ref="studio"
      v-if="panelState.screensaver.mode === studioMode && panelState.screensaver.scene"
      :scene="panelState.screensaver.scene"
      :hour-format="panelState.appearance.hourFormat"
      :t="t"
      :busy="busy"
      @launch="screensaverAction('launch', studioMode)"
    />

    <label class="field">
      <span>{{ t("startAfter") }}</span>
      <select v-model.number="panelState.screensaver.delay">
        <option
          v-for="(name, index) in screensaverDelayOptions"
          :key="name"
          :value="index"
        >
          {{ name }}
        </option>
      </select>
    </label>

    <p class="help-text">{{ t("screensaverHelp") }}</p>

    <fieldset class="photo-manager">
      <legend>{{ t("slideshowPhotos") }}</legend>
      <div class="photo-upload-row">
        <input
          ref="screensaverPhotoInput"
          class="visually-hidden"
          type="file"
          accept="image/jpeg,.jpg,.jpeg"
          @change="chooseScreensaverPhoto"
        />
        <MacButton
          :disabled="!!busy"
          @click="screensaverPhotoInput?.click()"
        >
          {{ t("addPhoto") }}
        </MacButton>
        <span class="help-text">{{ t("photoResizeHelp") }}</span>
      </div>
      <p v-if="!screensaverPhotos.length" class="empty-state">
        {{ t("noSlideshowPhotos") }}
      </p>
      <div v-else class="photo-grid">
        <article
          v-for="photo in screensaverPhotos"
          :key="photo.name"
          class="photo-card"
        >
          <a
            :href="screensaverPhotoUrl(photo.name)"
            target="_blank"
            rel="noopener"
          >
            <img
              :src="screensaverPhotoUrl(photo.name)"
              :alt="photo.name"
              width="152"
              height="112"
            />
          </a>
          <div class="photo-card-footer">
            <span :title="photo.name">{{ photo.name }}</span>
            <MacButton
              danger
              :disabled="!!busy"
              @click="removeScreensaverPhoto(photo)"
            >
              {{ t("remove") }}
            </MacButton>
          </div>
        </article>
      </div>
    </fieldset>

  </form>
</template>
