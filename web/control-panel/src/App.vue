<script setup>
import {
  computed,
  nextTick,
  onBeforeUnmount,
  onMounted,
  ref,
  watch,
} from "vue";

import {
  deleteScreensaverPhoto,
  deleteSound,
  fetchMiniVmacFiles,
  fetchAppearanceCatalog,
  fetchScreensaverPhotos,
  fetchState,
  importSoundUrl,
  miniVmacDownloadUrl,
  postForm,
  searchMyInstants as searchMyInstantsApi,
  uploadSound,
  uploadFirmware,
  uploadMiniVmacFile,
  uploadScreensaverPhoto,
  screensaverPhotoUrl,
} from "./api";
import { useBackupTransfers } from "./useBackupTransfers";
import { editableSnapshot } from "./editableSnapshot";
import { useStatusPolling } from "./useStatusPolling";
import { useAutosave } from "./useAutosave";
import MacButton from "./components/MacButton.vue";
import MacWindow from "./components/MacWindow.vue";
import ControlPanelMenuBar from "./components/ControlPanelMenuBar.vue";
import ControlPanelLauncher from "./components/ControlPanelLauncher.vue";
import ActiveAppWindow from "./components/ActiveAppWindow.vue";
import ControlPanelNotice from "./components/ControlPanelNotice.vue";
import RestoreConfirmationDialog from "./components/RestoreConfirmationDialog.vue";
import DeleteSoundConfirmationDialog from "./components/DeleteSoundConfirmationDialog.vue";
import PlusApp from "./apps/PlusApp.vue";
import MirrorPanel from "./apps/MirrorPanel.vue";
import AppearanceApp from "./apps/AppearanceApp.vue";
import LocationApp from "./apps/LocationApp.vue";
import MqttApp from "./apps/MqttApp.vue";
import ScreensaverApp from "./apps/ScreensaverApp.vue";
import { studioMode } from "./saverStudio.js";
import TimerApp from "./apps/TimerApp.vue";
import AlarmsApp from "./apps/AlarmsApp.vue";
import NightModeApp from "./apps/NightModeApp.vue";
import HourlyChimeApp from "./apps/HourlyChimeApp.vue";
import SoundManagerApp from "./apps/SoundManagerApp.vue";
import SoftwareUpdateApp from "./apps/SoftwareUpdateApp.vue";
import ConfigurationBackupApp from "./apps/ConfigurationBackupApp.vue";
import MiniVmacFilesApp from "./apps/MiniVmacFilesApp.vue";
import FaceEditor from "./face_editor/FaceEditor.vue";
import {
  languageCodes,
  languageOptions,
  translate,
} from "./i18n";

const volumeLevels = [10, 20, 40, 60, 80, 100];
const volumeOptions = volumeLevels.map((volume) => `${volume}%`);
// The desktop belongs to the browser, not the device's autosaved appearance.
const iconSetKey = "maclock.iconSet";
function readIconSet() {
  try {
    return localStorage.getItem(iconSetKey) === "mini" ? "mini" : "classic";
  } catch {
    return "classic";
  }
}

const iconSet = ref(readIconSet());
watch(iconSet, (value) => {
  try {
    localStorage.setItem(iconSetKey, value);
  } catch {
    // Storage may be disabled; keep the selection for this page.
  }
});

// Sprite columns are shared by both icon sets.
const launcherApps = [
  { id: "appearance", titleKey: "appearance", icon: 0 },
  { id: "location", titleKey: "location", icon: 1 },
  { id: "mqtt", titleKey: "mqtt", icon: 2 },
  { id: "screensaver", titleKey: "screensaver", icon: 3 },
  { id: "timer", titleKey: "timer", icon: 4 },
  { id: "alarms", titleKey: "alarmClock", icon: 5 },
  { id: "night", titleKey: "nightMode", icon: 6 },
  { id: "chime", titleKey: "hourlyChime", icon: 7 },
  { id: "sounds", titleKey: "soundManager", icon: 8 },
  { id: "update", titleKey: "softwareUpdate", icon: 9 },
  { id: "backup", titleKey: "configurationBackup", icon: 10 },
  { id: "minivmac", titleKey: "miniVmacFiles", icon: 11 },
  { id: "faceEditor", titleKey: "faceEditor", icon: 12 },
  { id: "loadingEditor", titleKey: "loadingEditor", icon: 13 },
  { id: "mirror", titleKey: "screenMirror", icon: 18 },
  { id: "plus", titleKey: "maclockPlus" },
];

const panelState = ref(null);
const miniVmacFiles = ref([]);
const loading = ref(true);
const busy = ref("");
const notice = ref(null);
const selectedApp = ref(null);
const activeApp = ref(null);
const launcherRef = ref(null);
const activeWindowRef = ref(null);
const soundDragActive = ref(false);
const soundImportUrl = ref("");
const myInstantsQuery = ref("");
const myInstantsResults = ref([]);
const myInstantsSearched = ref(false);
const deleteSoundTarget = ref(null);
const screensaverPhotos = ref([]);
const faceOptions = ref([]);
const loadingScreenOptions = ref([]);
const colonBlinkEnabled = computed({
  get: () => panelState.value?.appearance?.colonBlink !== 2,
  set: (enabled) => {
    if (panelState.value?.appearance) {
      panelState.value.appearance.colonBlink = enabled ? 0 : 2;
    }
  },
});
const { pollStatus, invalidateStatus } = useStatusPolling(panelState);
let disposed = false;
let noticeTimeout = 0;
let stateRevision = 0;
let myInstantsAudio = null;

const sounds = computed(() => panelState.value?.sounds || []);
const downloadedSounds = computed(() =>
  sounds.value.filter((sound) => sound.downloaded),
);
const downloadedSoundBytes = computed(() =>
  downloadedSounds.value.reduce(
    (total, sound) => total + (Number(sound.size) || 0),
    0,
  ),
);
const currentLanguage = computed(
  () => Number(panelState.value?.appearance?.language) || 0,
);
const t = (key, replacements) =>
  translate(currentLanguage.value, key, replacements);
const activeAppEntry = computed(
  () => launcherApps.find((app) => app.id === activeApp.value) || null,
);
const activeAppTitle = computed(() =>
  activeAppEntry.value ? t(activeAppEntry.value.titleKey) : "",
);
const hourFormatOptions = computed(() =>
  ["hour24", "hour12"].map((key) => t(key)),
);
const chimeOptions = computed(() =>
  ["off", "hourly", "quarterHour"].map((key) => t(key)),
);
const screensaverOptions = computed(() =>
  [
    "off",
    "afterDark",
    "starfield",
    "bouncingMac",
    "matrixRain",
    "pipes",
    "flyingClocks",
    "randomRotation",
    "flyingToasters",
    "marqueeMessage",
    "digitalRainClock",
    "mystify",
    "aquarium",
    "gameOfLife",
    "maze",
    "errorParade",
    "rainyWindow",
    "fireworks",
    "photoSlideshow",
    "saverStudio",
  ].map((key) => t(key)),
);
const screensaverDelayOptions = computed(() =>
  [
    "after1Minute",
    "after5Minutes",
    "after10Minutes",
    "after30Minutes",
  ].map((key) => t(key)),
);
const weekdays = computed(() => t("weekdays"));
const upcomingAlarmText = computed(() => {
  const upcoming = panelState.value?.upcomingAlarm;
  if (!upcoming?.valid) return t("noUpcomingAlarm");
  const label =
    String(upcoming.label || "").trim() ||
    `${t("alarm")} ${Number(upcoming.index) + 1}`;
  let day = t("today");
  if (Number(upcoming.dayOffset) === 1) {
    day = t("tomorrow");
  } else if (Number(upcoming.dayOffset) > 1) {
    day = t("weekdayNames")[Number(upcoming.weekday)] || "";
  }
  const time = `${String(upcoming.hour).padStart(2, "0")}:${String(
    upcoming.minute,
  ).padStart(2, "0")}`;
  const schedule = upcoming.snoozed
    ? t("snoozed")
    : upcoming.oneTime
      ? t("oneTime")
      : day;
  return `${t("nextAlarm")}: ${label} — ${schedule}, ${time}`;
});

function appUrlId(appId) {
  return String(appId || "").replace(/([a-z])([A-Z])/g, "$1-$2").toLowerCase();
}

function appFromUrl() {
  const value = decodeURIComponent(window.location.hash.slice(1)).toLowerCase();
  return launcherApps.find((app) => app.id === value || appUrlId(app.id) === value)?.id || null;
}

function updateAppUrl(appId) {
  const hash = appId ? `#${appUrlId(appId)}` : "";
  if (window.location.hash !== hash) history.replaceState(null, "", `${window.location.pathname}${window.location.search}${hash}`);
}

async function focusActiveWindow() {
  await nextTick();
  activeWindowRef.value?.focusAndReveal();
}

async function focusLauncher() {
  await nextTick();
  launcherRef.value?.focus({ preventScroll: true });
  launcherRef.value?.scrollIntoView({
    behavior: window.matchMedia("(prefers-reduced-motion: reduce)").matches
      ? "auto"
      : "smooth",
    block: "start",
  });
}

function commitAppTransition({
  target,
  selection = target,
  focusHome = false,
}) {
  activeApp.value = target;
  selectedApp.value = selection;
  updateAppUrl(target);
  if (target) {
    focusActiveWindow();
  } else if (focusHome) {
    focusLauncher();
  }
}

function requestAppTransition(transition) {
  if (busy.value && busy.value !== "autosave") return;
  if (transition.target === activeApp.value) {
    selectedApp.value = transition.selection;
    if (transition.target) {
      focusActiveWindow();
    } else if (transition.focusHome) {
      focusLauncher();
    }
    return;
  }
  commitAppTransition(transition);
}

function selectApp(appId) {
  selectedApp.value = appId;
}

function openApp(appId) {
  requestAppTransition({
    target: appId,
    selection: appId,
    focusHome: false,
  });
}

function closeActiveApp(clearSelection = false) {
  if (!activeApp.value) {
    if (clearSelection) selectedApp.value = null;
    focusLauncher();
    return;
  }
  requestAppTransition({
    target: null,
    selection: clearSelection ? null : activeApp.value,
    focusHome: true,
  });
}

function handleGlobalKeydown(event) {
  if (event.key !== "Escape" || event.defaultPrevented) return;
  if (busy.value && (restoreConfirmation.value || deleteSoundTarget.value)) return;
  event.preventDefault();
  if (deleteSoundTarget.value) {
    deleteSoundTarget.value = null;
  } else if (restoreConfirmation.value) {
    cancelConfigurationRestore();
  } else if (activeApp.value) {
    closeActiveApp();
  }
}

function handleHashChange() {
  const appId = appFromUrl();
  if (appId) openApp(appId);
  else if (activeApp.value) closeActiveApp(true);
}

function handleGlobalPointerDown(event) {
  if (
    !activeApp.value ||
    deleteSoundTarget.value ||
    restoreConfirmation.value
  ) {
    return;
  }
  if (!(event.target instanceof Element)) return;
  if (event.target.closest(".active-window-slot > .mac-window")) return;
  if (event.target.closest(".menu-bar, .save-status")) return;
  closeActiveApp();
}

function showNotice(message, kind = "success") {
  notice.value = { message, kind };
  window.clearTimeout(noticeTimeout);
  noticeTimeout = window.setTimeout(() => {
    notice.value = null;
  }, 3800);
}

async function loadState({ quiet = false } = {}) {
  if (!quiet) loading.value = true;
  try {
    const revision = ++stateRevision;
    const state = await fetchState();
    if (revision !== stateRevision) return;
    invalidateStatus();
    state.timers ||= [state.timer];
    protectDrafts(state);
    panelState.value = state;
    if (panelState.value.mqtt) {
      panelState.value.mqtt.password = "";
      panelState.value.mqtt.clearPassword = false;
    }
  } catch (error) {
    showNotice(t("contactError"), "error");
  } finally {
    loading.value = false;
  }
}

async function resizeScreensaverPhoto(file) {
  const bitmap = await createImageBitmap(file);
  const canvas = document.createElement("canvas");
  canvas.width = 304;
  canvas.height = 224;
  const context = canvas.getContext("2d", { alpha: false });
  const scale = Math.max(304 / bitmap.width, 224 / bitmap.height);
  const width = bitmap.width * scale;
  const height = bitmap.height * scale;
  context.fillStyle = "#000";
  context.fillRect(0, 0, 304, 224);
  context.drawImage(bitmap, (304 - width) / 2, (224 - height) / 2,
    width, height);
  bitmap.close?.();
  const blob = await new Promise((resolve, reject) => {
    canvas.toBlob(
      (result) => result ? resolve(result) : reject(new Error("JPEG encode failed")),
      "image/jpeg", 0.88,
    );
  });
  const base = (file.name || "photo")
    .replace(/\.[^.]+$/, "")
    .replace(/[^a-z0-9_-]+/gi, "-")
    .replace(/^-+|-+$/g, "") || "photo";
  return new File([blob], `${base}.jpg`, { type: "image/jpeg" });
}

async function addScreensaverPhoto(file) {
  if (!file || busy.value) return;
  if (!/^image\/jpe?g$/i.test(file.type) && !/\.jpe?g$/i.test(file.name)) {
    showNotice(t("jpegOnly"), "error");
    return;
  }
  busy.value = "screensaver-photo-upload";
  try {
    const resized = await resizeScreensaverPhoto(file);
    await uploadScreensaverPhoto(resized);
    const result = await fetchScreensaverPhotos();
    screensaverPhotos.value = result.photos || [];
    showNotice(t("photoUploaded"));
  } catch {
    showNotice(t("photoOperationError"), "error");
  } finally {
    busy.value = "";
  }
}

function chooseScreensaverPhoto(event) {
  addScreensaverPhoto(event.target.files?.[0]);
  event.target.value = "";
}

async function removeScreensaverPhoto(photo) {
  if (!photo || busy.value) return;
  busy.value = `screensaver-photo-delete-${photo.name}`;
  try {
    await deleteScreensaverPhoto(photo.name);
    const result = await fetchScreensaverPhotos();
    screensaverPhotos.value = result.photos || [];
    showNotice(t("photoDeleted"));
  } catch {
    showNotice(t("photoOperationError"), "error");
  } finally {
    busy.value = "";
  }
}

async function chooseMiniVmacFile(event, slot) {
  const file = event.target.files?.[0];
  if (!file || busy.value) return;
  busy.value = `minivmac-${slot}`;
  try {
    await uploadMiniVmacFile(slot, file);
    const result = await fetchMiniVmacFiles();
    miniVmacFiles.value = result.files || [];
    showNotice(t("miniVmacFileInstalled"));
  } catch (error) {
    showNotice(error?.message || t("miniVmacFileError"), "error");
  } finally {
    busy.value = "";
    event.target.value = "";
  }
}

async function runAction(
  key,
  path,
  values,
  successMessage,
  { refresh = true } = {},
) {
  if (busy.value) return;
  busy.value = key;
  try {
    await postForm(path, values);
    showNotice(successMessage);
    if (refresh) await loadState({ quiet: true });
  } catch (error) {
    showNotice(t("saveError"), "error");
  } finally {
    busy.value = "";
  }
}

function saveMqtt() {
  const mqtt = panelState.value.mqtt;
  runAction(
    "mqtt",
    "/api/mqtt",
    {
      enabled: mqtt.enabled ? 1 : 0,
      host: mqtt.host,
      port: mqtt.port,
      username: mqtt.username,
      password: mqtt.password || "",
      clearPassword: mqtt.clearPassword ? 1 : 0,
    },
    t("mqttSaved"),
  );
  mqtt.password = "";
  mqtt.clearPassword = false;
}

function screensaverAction(action, mode = null) {
  const screensaver = panelState.value.screensaver;
  runAction(
    `screensaver-${action}`,
    "/api/screensaver",
    {
      action,
      mode: mode ?? screensaver.mode,
      ...((mode ?? screensaver.mode) === studioMode && screensaver.mode === studioMode && screensaver.scene
        ? { scene: JSON.stringify(screensaver.scene) } : {}),
      delay: screensaver.delay,
    },
    action === "launch"
      ? t("screensaverLaunched")
      : t("screensaverSaved"),
    { refresh: action !== "launch" },
  );
}

function alarmWeekdayEnabled(alarm, index) {
  return (alarm.weekdays & (1 << index)) !== 0;
}

function toggleAlarmWeekday(alarm, index) {
  alarm.weekdays ^= 1 << index;
}

function timerAction(action, index) {
  const timer = panelState.value.timers[index];
  runAction(
    `timer-${index}-${action}`,
    "/api/timer",
    {
      action,
      index,
      label: timer.label || "",
      minutes: timer.minutes,
      sound: timer.sound,
      volume: timer.volume,
    },
    action === "start" ? t("timerStarted") : t("timerSaved"),
  );
}

const { unsaved, saveFailed, retrySaves, protectDrafts } = useAutosave({
  activeApp, panelState, busy,
  editableSnapshot: id => editableSnapshot(id, panelState),
  onError: () => showNotice(t("saveError"), "error"),
  async onSaved(section, batch) {
    ++stateRevision;
    invalidateStatus();
    // The device acknowledges individual posts. Refresh only derived data,
    // never replace an editable form with a potentially older state response.
    if (["alarms", "location", "sounds", "chime", "timer"].includes(section)) {
      try {
        const state = await fetchState();
        if (state.upcomingAlarm) panelState.value.upcomingAlarm = state.upcomingAlarm;
        if (state.sounds) panelState.value.sounds = state.sounds;
        if (section === "location" && state.location) {
          const { resolved, timezone } = state.location;
          Object.assign(panelState.value.location, { resolved, timezone });
        }
      } catch {
        // An unavailable refresh does not undo a successful device write.
      }
    }
    if (unsaved.value) return;
    const messages = {
      appearance: t("appearanceSaved"), location: t("locationSaved"),
      screensaver: t("screensaverSaved"), timer: t("timerSaved"),
      alarms: t("alarmSaved", { number: batch.map(entry => entry.values.index + 1).join(", ") }),
      night: t("nightSaved"), chime: t("chimeSaved"), sounds: t("soundsSaved"),
    };
    showNotice(messages[section]);
  },
});

function previewSound(sound, volume, levelScale = false) {
  const previewVolume = levelScale
    ? volumeLevels[Number(volume)] || 80
    : Number(volume);
  runAction(
    `preview-${sound}`,
    "/api/preview",
    { sound, volume: previewVolume },
    t("playing"),
    { refresh: false },
  );
}

function formatSoundSize(bytes) {
  const size = Number(bytes) || 0;
  if (size < 1024) return `${size} B`;
  if (size < 1024 * 1024) return `${Math.round(size / 1024)} KB`;
  return `${(size / (1024 * 1024)).toFixed(1)} MB`;
}

async function refreshSoundLibrary(successMessage) {
  await loadState({ quiet: true });
  showNotice(successMessage);
}

async function addSoundFile(file) {
  if (!file || busy.value) return;
  if (!/\.mp3$/i.test(file.name || "")) {
    showNotice(t("mp3Only"), "error");
    return;
  }
  if (file.size > 6 * 1024 * 1024) {
    showNotice(t("mp3TooLarge"), "error");
    return;
  }
  busy.value = "sound-upload";
  try {
    await uploadSound(file);
    await refreshSoundLibrary(t("soundUploaded"));
  } catch {
    showNotice(t("soundOperationError"), "error");
  } finally {
    busy.value = "";
    soundDragActive.value = false;
  }
}

function chooseSoundFile(event) {
  addSoundFile(event.target.files?.[0]);
  event.target.value = "";
}

function dropSoundFile(event) {
  soundDragActive.value = false;
  addSoundFile(event.dataTransfer?.files?.[0]);
}

async function importSound() {
  const url = soundImportUrl.value.trim();
  if (!url || busy.value) return;
  busy.value = "sound-import";
  try {
    await importSoundUrl(url);
    soundImportUrl.value = "";
    await refreshSoundLibrary(t("soundImported"));
  } catch {
    showNotice(t("soundOperationError"), "error");
  } finally {
    busy.value = "";
  }
}

function stopMyInstantsPreview() {
  if (!myInstantsAudio) return;
  myInstantsAudio.pause();
  myInstantsAudio.src = "";
  myInstantsAudio = null;
}

function previewMyInstants(result) {
  stopMyInstantsPreview();
  myInstantsAudio = new Audio(result.mp3Url);
  myInstantsAudio.volume = 0.7;
  myInstantsAudio.addEventListener(
    "ended",
    () => {
      myInstantsAudio = null;
    },
    { once: true },
  );
  myInstantsAudio.play().catch(() => {
    stopMyInstantsPreview();
    showNotice(t("myInstantsPreviewError"), "error");
  });
}

async function searchMyInstants() {
  const query = myInstantsQuery.value.trim();
  if (query.length < 2 || busy.value) return;
  stopMyInstantsPreview();
  busy.value = "myinstants-search";
  myInstantsSearched.value = false;
  try {
    const response = await searchMyInstantsApi(query);
    myInstantsResults.value = response.results || [];
    myInstantsSearched.value = true;
  } catch {
    myInstantsResults.value = [];
    showNotice(t("myInstantsSearchError"), "error");
  } finally {
    busy.value = "";
  }
}

async function importMyInstantsResult(result) {
  if (!result || busy.value) return;
  busy.value = `myinstants-import-${result.mp3Url}`;
  try {
    await importSoundUrl(result.mp3Url, result.name);
    await refreshSoundLibrary(t("soundImported"));
  } catch {
    showNotice(t("soundOperationError"), "error");
  } finally {
    busy.value = "";
  }
}

function requestSoundDeletion(sound) {
  if (!sound.downloaded || sound.inUse || busy.value) return;
  deleteSoundTarget.value = sound;
}

async function confirmSoundDeletion() {
  const target = deleteSoundTarget.value;
  if (!target || busy.value) return;
  busy.value = "sound-delete";
  try {
    await deleteSound(target.path);
    deleteSoundTarget.value = null;
    await loadState({ quiet: true });
    showNotice(t("soundDeleted"));
  } catch {
    showNotice(t("soundOperationError"), "error");
  } finally {
    busy.value = "";
  }
}

async function checkForUpdates() {
  await runAction(
    "update-check",
    "/api/update/check",
    {},
    t("updateCheckStarted"),
    { refresh: false },
  );
  window.setTimeout(() => loadState({ quiet: true }), 1200);
}

async function installUpdate() {
  await runAction(
    "update-install",
    "/api/update/install",
    {},
    t("updateInstallStarted"),
    { refresh: false },
  );
}

async function dismissUpdate(action) {
  await runAction(
    `update-${action}`,
    "/api/update/dismiss",
    { action },
    t(action === "ignore" ? "updateIgnored" : "updateLater"),
  );
}

async function chooseFirmware(event) {
  const file = event.target.files?.[0];
  if (!file || busy.value) return;
  const legacy = panelState.value?.update?.acceptsBin === true;
  if (!/\.uf2$/i.test(file.name) && !(legacy && /\.bin$/i.test(file.name))) {
    showNotice(t(legacy ? "firmwareUf2OrBin" : "firmwareUf2Only"), "error");
    return;
  }
  busy.value = "firmware-upload";
  try {
    await uploadFirmware(file);
    await loadState({ quiet: true });
    showNotice(t("firmwareUploaded"));
  } catch {
    showNotice(t("firmwareUploadError"), "error");
  } finally {
    busy.value = "";
    event.target.value = "";
  }
}

async function rebootForUpdate() {
  await runAction(
    "update-reboot",
    "/api/update/reboot",
    {},
    t("rebooting"),
    { refresh: false },
  );
}

const {
  restoreConfirmation, pendingBackupFile, selectedParts, restorePreview,
  downloadConfigurationBackup, chooseConfigurationBackup,
  cancelConfigurationRestore, confirmConfigurationRestore,
} = useBackupTransfers({ busy, unsaved, showNotice, t, loadState });

onMounted(async () => {
  await loadState();
  if (disposed) return;
  const linkedApp = appFromUrl();
  if (linkedApp) openApp(linkedApp);
  window.addEventListener("keydown", handleGlobalKeydown);
  window.addEventListener("pointerdown", handleGlobalPointerDown, true);
  window.addEventListener("hashchange", handleHashChange);
});

watch(
  currentLanguage,
  (language) => {
    document.documentElement.lang = languageCodes[language] || "en";
  },
  { immediate: true },
);

watch(activeApp, async (app, previous, onCleanup) => {
  if (app !== "sounds") stopMyInstantsPreview();
  const controller = new AbortController();
  const { signal } = controller;
  onCleanup(() => controller.abort());
  try {
    if (app === "appearance" || app === "plus") {
      const { faces, screens } = await fetchAppearanceCatalog(signal);
      if (signal.aborted) return;
      faceOptions.value = faces || [];
      loadingScreenOptions.value = screens || [];
    } else if (app === "minivmac") {
      const result = await fetchMiniVmacFiles(signal);
      if (!signal.aborted) miniVmacFiles.value = result.files || [];
    } else if (app === "screensaver") {
      const result = await fetchScreensaverPhotos(signal);
      if (!signal.aborted) screensaverPhotos.value = result.photos || [];
    }
  } catch {
    if (!signal.aborted) showNotice(t("contactError"), "error");
  }
});

onBeforeUnmount(() => {
  stopMyInstantsPreview();
  disposed = true;
  ++stateRevision;
  window.clearTimeout(noticeTimeout);
  window.removeEventListener("keydown", handleGlobalKeydown);
  window.removeEventListener("pointerdown", handleGlobalPointerDown, true);
  window.removeEventListener("hashchange", handleHashChange);
});
</script>

<template>
  <div class="desktop" :data-icon-set="iconSet">
    <ControlPanelMenuBar :active-app="activeApp" :t="t" @home="closeActiveApp(true)" @open="openApp" />

    <div v-if="!unsaved && panelState?.maintenanceAllowed === false &&
      ['minivmac', 'backup', 'update', 'mqtt'].includes(activeApp)" class="save-status" role="status">
      {{ t("maintenanceLocked") }}
    </div>
    <div v-if="unsaved" class="save-status" role="status">
      {{ t("unsavedTitle") }}
      <MacButton v-if="saveFailed" :disabled="!!busy" @click="retrySaves">{{ t("retrySave") }}</MacButton>
    </div>

    <main>
      <div v-if="loading" class="startup-screen" role="status">
        <div class="pixel-icon watch-cursor" data-icon="wait" aria-hidden="true"></div>
        <strong>{{ t("opening") }}</strong>
      </div>

      <template v-else-if="panelState">
        <MacWindow v-if="!activeApp" id="welcome" :title="t('panelTitle')" wide>
          <div class="welcome-layout">
            <div class="classic-mac" aria-hidden="true">
              <div class="classic-mac__screen">
                <i></i><i></i>
                <b></b>
              </div>
              <span></span>
            </div>
            <div>
              <h1>{{ t("panelTitle") }}</h1>
              <p>{{ t("welcome") }}</p>
              <div class="connection-badge">
                <span aria-hidden="true"></span>
                {{ t("connected") }}
              </div>
            </div>
          </div>
        </MacWindow>

        <ControlPanelLauncher v-if="!activeApp" ref="launcherRef" :apps="launcherApps" :selected-app="selectedApp" :t="t" @select="selectApp" @open="openApp" />

        <div v-if="activeApp" class="active-window-slot">
          <ActiveAppWindow
            v-if="activeApp === 'faceEditor'"
            ref="activeWindowRef"
            app-id="face-editor"
            :title="activeAppTitle"
            class="mac-window--wide"
            :close-label="t('closeWindow', { title: activeAppTitle })"
            @close="closeActiveApp()"
          >
            <FaceEditor />
          </ActiveAppWindow>
          <ActiveAppWindow
            v-if="activeApp === 'loadingEditor'"
            ref="activeWindowRef"
            app-id="loading-editor"
            :title="activeAppTitle"
            class="mac-window--wide"
            :close-label="t('closeWindow', { title: activeAppTitle })"
            @close="closeActiveApp()"
          >
            <FaceEditor mode="loading" @project-changed="loadState({ quiet: true })" />
          </ActiveAppWindow>
          <ActiveAppWindow
            v-if="!['faceEditor', 'loadingEditor'].includes(activeApp)"
            :key="activeApp"
            ref="activeWindowRef"
            :app-id="activeApp"
            :title="activeAppTitle"
            :wide="['alarms', 'timer', 'minivmac', 'update', 'sounds'].includes(activeApp)"
            :close-label="t('closeWindow', { title: activeAppTitle })"
            @close="closeActiveApp()"
          >
            <MirrorPanel v-if="activeApp === 'mirror'" :language="currentLanguage" />
            <PlusApp v-if="activeApp === 'plus'" :language="currentLanguage" :faces="faceOptions" :sounds="sounds" />
            <AppearanceApp
              v-if="activeApp === 'appearance'"
              :t="t"
              :panelState="panelState"
              :languageOptions="languageOptions"
              :faceOptions="faceOptions"
              :loadingScreenOptions="loadingScreenOptions"
              :hourFormatOptions="hourFormatOptions"
              v-model:iconSet="iconSet"
              v-model:colonBlinkEnabled="colonBlinkEnabled"
            />
            <LocationApp
              v-if="activeApp === 'location'"
              :t="t"
              :panelState="panelState"
            />
            <ScreensaverApp
              v-if="activeApp === 'screensaver'"
              :t="t"
              :panelState="panelState"
              :screensaverOptions="screensaverOptions"
              :busy="busy"
              :screensaverAction="screensaverAction"
              :screensaverDelayOptions="screensaverDelayOptions"
              :chooseScreensaverPhoto="chooseScreensaverPhoto"
              :screensaverPhotos="screensaverPhotos"
              :screensaverPhotoUrl="screensaverPhotoUrl"
              :removeScreensaverPhoto="removeScreensaverPhoto"
            />
            <TimerApp
              v-if="activeApp === 'timer'"
              :t="t"
              :panelState="panelState"
              :timerAction="timerAction"
              :volumeOptions="volumeOptions"
              :sounds="sounds"
              :busy="busy"
              :previewSound="previewSound"
            />
            <AlarmsApp
              v-if="activeApp === 'alarms'"
              :t="t"
              :panelState="panelState"
              :upcomingAlarmText="upcomingAlarmText"
              :weekdays="weekdays"
              :alarmWeekdayEnabled="alarmWeekdayEnabled"
              :toggleAlarmWeekday="toggleAlarmWeekday"
              :sounds="sounds"
              :busy="busy"
              :previewSound="previewSound"
              :volumeOptions="volumeOptions"
            />
            <NightModeApp
              v-if="activeApp === 'night'"
              :t="t"
              :panelState="panelState"
            />
            <HourlyChimeApp
              v-if="activeApp === 'chime'"
              :t="t"
              :panelState="panelState"
              :chimeOptions="chimeOptions"
              :sounds="sounds"
              :busy="busy"
              :previewSound="previewSound"
              :volumeOptions="volumeOptions"
            />
            <MqttApp
              v-if="activeApp === 'mqtt'"
              :t="t"
              :panelState="panelState"
              :saveMqtt="saveMqtt"
              :busy="busy"
            />
            <MiniVmacFilesApp
              v-if="activeApp === 'minivmac'"
              :t="t"
              :miniVmacFiles="miniVmacFiles"
              :formatSoundSize="formatSoundSize"
              :busy="busy"
              :chooseMiniVmacFile="chooseMiniVmacFile"
              :miniVmacDownloadUrl="miniVmacDownloadUrl"
            />
            <ConfigurationBackupApp v-if="activeApp === 'backup'" :busy="busy" :unsaved="unsaved" :t="t"
              @download="downloadConfigurationBackup" @choose="chooseConfigurationBackup" />
            <SoftwareUpdateApp
              v-if="activeApp === 'update'"
              :t="t"
              :panelState="panelState"
              :busy="busy"
              :checkForUpdates="checkForUpdates"
              :installUpdate="installUpdate"
              :dismissUpdate="dismissUpdate"
              :rebootForUpdate="rebootForUpdate"
              :chooseFirmware="chooseFirmware"
            />
            <SoundManagerApp
              v-if="activeApp === 'sounds'"
              :t="t"
              :panelState="panelState"
              :sounds="sounds"
              :busy="busy"
              :previewSound="previewSound"
              :volumeLevels="volumeLevels"
              :downloadedSounds="downloadedSounds"
              :formatSoundSize="formatSoundSize"
              :downloadedSoundBytes="downloadedSoundBytes"
              :requestSoundDeletion="requestSoundDeletion"
              :dropSoundFile="dropSoundFile"
              :chooseSoundFile="chooseSoundFile"
              :importSound="importSound"
              :searchMyInstants="searchMyInstants"
              :myInstantsSearched="myInstantsSearched"
              :myInstantsResults="myInstantsResults"
              :previewMyInstants="previewMyInstants"
              :importMyInstantsResult="importMyInstantsResult"
              v-model:soundDragActive="soundDragActive"
              v-model:soundImportUrl="soundImportUrl"
              v-model:myInstantsQuery="myInstantsQuery"
            />
          </ActiveAppWindow>
        </div>

        <footer class="corner-footer">
          <a
            class="github-link"
            href="https://github.com/fensoft/maclock"
            target="_blank"
            rel="noopener noreferrer"
            aria-label="GitHub"
          >
            github
          </a>
        </footer>
      </template>
    </main>

    <RestoreConfirmationDialog :preview="restorePreview" v-model:parts="selectedParts" :open="restoreConfirmation" :file="pendingBackupFile" :busy="busy" :t="t" @cancel="cancelConfigurationRestore" @confirm="confirmConfigurationRestore" />

    <DeleteSoundConfirmationDialog :sound="deleteSoundTarget" :busy="busy" :t="t" @cancel="deleteSoundTarget = null" @confirm="confirmSoundDeletion" />

    <ControlPanelNotice :notice="notice" :t="t" @dismiss="notice = null" />
  </div>
</template>
