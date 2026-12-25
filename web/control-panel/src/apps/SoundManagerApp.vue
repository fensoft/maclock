<script setup>
import { ref } from "vue";
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  sounds: Array,
  busy: String,
  previewSound: Function,
  volumeLevels: Array,
  downloadedSounds: Array,
  formatSoundSize: Function,
  downloadedSoundBytes: Number,
  requestSoundDeletion: Function,
  dropSoundFile: Function,
  chooseSoundFile: Function,
  importSound: Function,
  searchMyInstants: Function,
  myInstantsSearched: Boolean,
  myInstantsResults: Array,
  previewMyInstants: Function,
  importMyInstantsResult: Function,
});
const soundFileInput = ref(null);
const soundDragActive = defineModel("soundDragActive");
const soundImportUrl = defineModel("soundImportUrl");
const myInstantsQuery = defineModel("myInstantsQuery");
</script>

<template>
  <form class="sound-manager" @submit.prevent>
    <div class="speaker-icon" aria-hidden="true">
      <span></span>
    </div>

    <div class="sound-settings">
      <div class="sound-setting">
        <strong>{{ t("startupSound") }}</strong>
        <label class="field">
          <span>{{ t("soundFile") }}</span>
          <div class="sound-line">
            <select v-model="panelState.systemSounds.startup">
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
              :aria-label="t('previewStartup')"
              :disabled="!!busy"
              @click="
                previewSound(
                  panelState.systemSounds.startup,
                  panelState.systemSounds.startupVolume,
                )
              "
            >
              ▶
            </MacButton>
          </div>
        </label>
        <label class="field">
          <span class="field-line">
            <span>{{ t("volume") }}</span>
            <output>
              {{ panelState.systemSounds.startupVolume }}%
            </output>
          </span>
          <select
            v-model.number="panelState.systemSounds.startupVolume"
          >
            <option
              v-for="volume in volumeLevels"
              :key="volume"
              :value="volume"
            >
              {{ volume }}%
            </option>
          </select>
        </label>
      </div>

      <div class="sound-setting">
        <strong>{{ t("floppySound") }}</strong>
        <label class="field">
          <span>{{ t("soundFile") }}</span>
          <div class="sound-line">
            <select v-model="panelState.systemSounds.floppy">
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
              :aria-label="t('previewFloppy')"
              :disabled="!!busy"
              @click="
                previewSound(
                  panelState.systemSounds.floppy,
                  panelState.systemSounds.floppyVolume,
                )
              "
            >
              ▶
            </MacButton>
          </div>
        </label>
        <label class="field">
          <span class="field-line">
            <span>{{ t("volume") }}</span>
            <output>
              {{ panelState.systemSounds.floppyVolume }}%
            </output>
          </span>
          <select
            v-model.number="panelState.systemSounds.floppyVolume"
          >
            <option
              v-for="volume in volumeLevels"
              :key="volume"
              :value="volume"
            >
              {{ volume }}%
            </option>
          </select>
        </label>
      </div>
    </div>

    <section class="sound-library" :aria-label="t('soundLibrary')">
      <h2>{{ t("soundLibrary") }}</h2>

      <section class="sound-browser">
        <div class="sound-browser-heading">
          <h3>{{ t("installedSounds") }}</h3>
          <span>{{
            t("soundStorage", {
              count: downloadedSounds.length,
              used: formatSoundSize(downloadedSoundBytes),
              free: formatSoundSize(panelState.storage?.free),
            })
          }}</span>
        </div>
        <ul v-if="downloadedSounds.length" class="sound-file-list">
          <li
            v-for="sound in downloadedSounds"
            :key="sound.path"
            class="sound-file-row"
          >
            <div class="pixel-icon" data-icon="soundFile" aria-hidden="true"></div>
            <div class="sound-file-details">
              <strong>{{ sound.name }}</strong>
              <span>
                {{ formatSoundSize(sound.size) }}
                <template v-if="sound.inUse">
                  · {{ t("inUse") }}
                </template>
              </span>
            </div>
            <div class="sound-file-actions">
              <MacButton
                secondary
                :aria-label="
                  t('previewNamedSound', { name: sound.name })
                "
                :disabled="!!busy"
                @click="previewSound(sound.path, 60)"
              >
                ▶
              </MacButton>
              <MacButton
                danger
                :aria-label="
                  t('removeNamedSound', { name: sound.name })
                "
                :title="
                  sound.inUse
                      ? t('inUseCannotRemove')
                      : t('removeSound')
                "
                :disabled="!!busy || sound.inUse"
                @click="requestSoundDeletion(sound)"
              >
                {{ t("remove") }}
              </MacButton>
            </div>
          </li>
        </ul>
        <p v-else class="empty-sound-list">
          {{ t("noSoundsInstalled") }}
        </p>
      </section>

      <div
        class="sound-drop-zone"
        :class="{ dragging: soundDragActive }"
        role="button"
        tabindex="0"
        @click="soundFileInput?.click()"
        @keydown.enter.prevent="soundFileInput?.click()"
        @keydown.space.prevent="soundFileInput?.click()"
        @dragenter.prevent="soundDragActive = true"
        @dragover.prevent="soundDragActive = true"
        @dragleave.prevent="soundDragActive = false"
        @drop.prevent="dropSoundFile"
      >
        <span class="pixel-icon" data-icon="soundDrop" aria-hidden="true"></span>
        <strong>{{ t("dropMp3") }}</strong>
        <span>{{ t("orChooseFile") }}</span>
        <small>{{ t("mp3Limit") }}</small>
      </div>
      <input
        ref="soundFileInput"
        class="visually-hidden"
        type="file"
        accept=".mp3,audio/mpeg"
        @change="chooseSoundFile"
      />

      <div class="sound-source-grid">
        <section class="sound-source-box">
          <h3>{{ t("importFromUrl") }}</h3>
          <p>{{ t("importUrlHelp") }}</p>
          <div class="sound-import-line">
            <input
              v-model="soundImportUrl"
              type="url"
              inputmode="url"
              :placeholder="t('mp3UrlPlaceholder')"
              :aria-label="t('mp3UrlPlaceholder')"
              @keydown.enter.prevent="importSound"
            />
            <MacButton
              default-action
              :disabled="!!busy || !soundImportUrl.trim()"
              @click="importSound"
            >
              {{ t("importSound") }}
            </MacButton>
          </div>
        </section>

        <section class="sound-source-box">
          <h3>{{ t("browseMyInstants") }}</h3>
          <p>{{ t("myInstantsHelp") }}</p>
          <div class="sound-import-line">
            <input
              v-model="myInstantsQuery"
              type="search"
              :placeholder="t('searchSounds')"
              :aria-label="t('searchSounds')"
              @keydown.enter.prevent="searchMyInstants"
            />
            <MacButton
              secondary
              :disabled="
                !!busy || myInstantsQuery.trim().length < 2
              "
              @click="searchMyInstants"
            >
              {{
                busy === "myinstants-search"
                  ? t("searching")
                  : t("search")
              }}
            </MacButton>
          </div>

          <div
            v-if="myInstantsSearched"
            class="myinstants-browser"
            aria-live="polite"
          >
            <div class="myinstants-browser-heading">
              <strong>{{ t("myInstantsResults") }}</strong>
              <span>
                {{
                  t("resultCount", {
                    count: myInstantsResults.length,
                  })
                }}
              </span>
            </div>
            <ul
              v-if="myInstantsResults.length"
              class="myinstants-result-list"
            >
              <li
                v-for="result in myInstantsResults"
                :key="result.mp3Url"
                class="myinstants-result-row"
              >
                <span>{{ result.name }}</span>
                <div class="sound-file-actions">
                  <MacButton
                    secondary
                    :aria-label="
                      t('previewNamedSound', {
                        name: result.name,
                      })
                    "
                    :disabled="!!busy"
                    @click="previewMyInstants(result)"
                  >
                    ▶
                  </MacButton>
                  <MacButton
                    default-action
                    :disabled="!!busy"
                    @click="importMyInstantsResult(result)"
                  >
                    {{ t("addSound") }}
                  </MacButton>
                </div>
              </li>
            </ul>
            <p v-else class="empty-sound-list">
              {{ t("noMyInstantsResults") }}
            </p>
          </div>
        </section>
      </div>

    </section>
  </form>
</template>
