<script setup>
import { frameAt, makeAtlas } from "./gif.js";
import { motionOffset } from "./animation.js";
import FaceShop from "./FaceShop.vue";
import { shallowRef } from "vue";
import GeneratorTool from "./GeneratorTool.vue";
import LetteringTool from "./LetteringTool.vue";
import { checkLayerIds, checkSound, customSound, maxArchive, readProjectArchive, zipEntries } from "./archive";
import { uploadSound } from "../api";
import { editorHistory } from "./history";
import { createImageCache, encodeChanges, missingModuleImage, nextLayerId, planProjectCopy, serializeProject } from "./projectAssets";
import { projectOptions } from "./projectOptions";
import { publishRevision } from "./projectRevision";
import { projectError } from "./projectContract";
import { createTapZone, setTapAction, tapActions } from "./tapActions.js";
import { computed, nextTick, onBeforeUnmount, onMounted, reactive, ref, watch } from "vue";
import { clockFaceAssetUrl, deleteLoadingScreen, fetchClockFaceFonts, fetchClockFaceGlyph, fetchClockFaces, fetchLoadingScreens, fetchState, listClockFaceAssets, listLoadingScreenAssets, loadClockFace, loadLoadingScreen, loadingScreenAssetUrl, previewLoadingScreen, renameLoadingScreen, saveClockFace, saveLoadingScreen, selectClockFace, uploadClockFaceAsset, uploadLoadingScreenAsset } from "../api";
import { previewUnusedImages, removeUnusedImage } from "../api";
import { languageCodes, translate } from "../i18n";

const props = defineProps({ mode: { type: String, default: "face" } });
const emit = defineEmits(["project-changed"]);

const W = 304;
const H = 224;
const isLoading = computed(() => props.mode === "loading");
const projectFormat = computed(() => isLoading.value ? "maclock-loading-screen" : "maclock-clock-face");
const projectFilename = computed(() => isLoading.value ? "loading.json" : "clockface.json");
const projectLabel = computed(() => t(isLoading.value ? "loadingScreen" : "clockFace"));
const canvas = ref(null);
const preview = ref(null);
const menuBar = ref(null);
const upload = ref(null);
const archiveUpload = ref(null);
const openMenu = ref(null);
const selected = ref(-1);
const status = ref("");
const newObjectType = ref("rectangle");
const selectedPlaceholder = ref("time");
const previewLanguage = ref("en");
const previewHourFormat = ref(0);
const previewLocale = computed(() => Math.max(0, languageCodes.indexOf(previewLanguage.value)));
const savedFaces = ref([]);
const savedFaceOptions = ref([]);
const selectedFace = ref("");
let openGeneration = 0;
const lastProjectKey = computed(() => isLoading.value ? "maclock.loading-editor.last-screen" : "maclock.face-editor.last-face");
const lvglFonts = ref([]);
const sounds = ref([]);
const freeStorage = ref(Infinity);
const language = ref(0);
const t = (key, replacements = {}) => translate(language.value, key, replacements);
const local = (labels) => labels[language.value] || labels[0];
const tick = ref(0);
const previewScale = ref(2);
const drag = ref(null);
const imageCache = createImageCache();
const glyphs = new Map();
const project = ref({
  format: projectFormat.value, version: 1, name: isLoading.value ? "Untitled Loading Screen" : "Untitled Face",
  width: W, height: H, background: "#ffffff", random_interval_seconds: 60, translations: {}, objects: [],
});
const { resetHistory, historyUses, undo, redo, canUndo, canRedo } = editorHistory(project, selected, drag, imageCache);
const values = reactive({
  // An afternoon sample makes 12/24-hour changes visible in the preview.
  get time() { return this.show_time_seconds ? this.time_seconds : this.time_min; },
  get time_min() { return `${this.hour}:${this.minute}`; },
  get time_seconds() { return `${this.time_min}:${this.second}`; },
  get hour() { return previewHourFormat.value === 1 ? "04" : "16"; },
  get hour_tens() { return this.hour[0]; },
  get hour_ones() { return this.hour[1]; },
  hour12: "04", minute: "42", minute_tens: "4", minute_ones: "2",
  second: "37", second_tens: "3", second_ones: "7", meridiem: "PM",
  get weather() {
    return this.weather_available ? translate(previewLocale.value, `faceEditorWeather_${this.weather_asset}`) : "--";
  },
  get weekday_short() { return ["Sun", "Dim", "Dom", "Son", "Dom"][previewLocale.value]; },
  date: "09/08/2026", date_iso: "2026-08-09", weekday: "Sunday", day: "09", month: "08", month_name: "August", month_short: "Aug", year: "2026", face_name: "Compact Digital",
  internal_temp: "21.5", external_temp: "18.2", external_min: "12.1", external_max: "23.8", temperature_unit: "°C", pressure: "1013", humidity: "48", weather_asset: "sunny", city: "Paris", wifi_ssid: "Mac Host Network", wifi_rssi: "-42", alarm_next: "07:30", alarm_label: "Wake up", get timer_remaining() { return this.timer_active ? "24:59" : "--:--"; },
  rtc_available: true, weather_available: true, wifi_available: true, external_sensor_available: true, timer_active: false, alarm_active: false, floppy_inserted: true, show_time_seconds: false,
  i2c: { "0x18": true, "0x38": true, "0x47": true, "0x68": true },
});
const objectTypes = computed(() => isLoading.value
  ? ["rectangle", "circle", "line", "text", "image"]
  : ["rectangle", "circle", "line", "text", "image", "flip", "odometer", "odometer_background", "flip_background", "colon"]);
const alignments = ["left", "center", "right"];
const object = computed(() => project.value.objects[selected.value] || null);
const availabilityValues = computed(() => Object.keys(values).filter((key) => typeof values[key] === "boolean" && key !== "floppy_inserted"));
const mqttKeys = Array.from({ length: 6 }, (_, index) => "mqtt." + (index + 1));
const placeholders = computed(() => isLoading.value ? Object.keys(values) : [...Object.keys(values), ...mqttKeys]);
const visiblePlaceholders = computed(() => isLoading.value
  ? placeholders.value.filter((key) => typeof values[key] === "boolean")
  : Object.keys(values));
const translationEntries = computed(() => Object.entries(project.value.translations || {}));
const placeholderOptions = computed(() => [...placeholders.value.map((key) => ({ key, label: `{${key}} (${typeof values[key] === "object" ? JSON.stringify(values[key]) : (values[key] ?? "--")})` })), ...translationEntries.value.map(([key, translations]) => ({ key: `tr.${key}`, label: `{tr.${key}} (${translations?.[previewLanguage.value] || translations?.en || ""})` }))]);
const visibleRules = computed({
  get: () => {
    const expression = object.value?.visible_if?.trim();
    if (!expression) return [];
    return expression.split(/\s+and\s+/).map((term) => {
      const plain = term.trim().match(/^(!?)(\w+)$/);
      if (plain) return { key: plain[2], operator: plain[1] ? "!=" : "==", value: "true" };
      const match = term.trim().match(/^(\w+)\s*(==|!=)\s*(.+)$/);
      return match ? { key: match[1], operator: match[2], value: match[3].replace(/^["']|["']$/g, "") } : { key: "", operator: "==", value: "" };
    }).filter((rule) => rule.key);
  },
  set: (rules) => {
    if (!object.value) return;
    object.value.visible_if = rules.filter((rule) => rule.key).map((rule) => `${rule.key} ${rule.operator} ${typeof values[rule.key] === "boolean" ? rule.value : JSON.stringify(rule.value)}`).join(" and ");
    render();
  },
});
const randomLines = computed({
  get: () => object.value?.random?.join("\n") || "",
  set: (value) => { if (object.value) object.value.random = value.split("\n").map((line) => line.trim()).filter(Boolean); },
});
const objectText = computed({
  get: () => object.value ? JSON.stringify(object.value, null, 2) : "",
  set: (value) => { try { project.value.objects[selected.value] = JSON.parse(value); render(); } catch { /* editing incomplete JSON */ } },
});

const widget = reactive({ kind: "time", size: 24, color: "#101010", align: "center" });
const widgetTemplates = {
  time: "{time}", time_seconds: "{time_seconds}", date: "{date}", weekday_short: "{weekday_short}",
  weather: "{weather}", city: "{city}", internal_temp: "{internal_temp}{temperature_unit}",
  external_temp: "{external_temp}{temperature_unit}", timer_remaining: "{timer_remaining}",
};
function addWidget() {
  const draft = project.value;
  if (isLoading.value || !Object.hasOwn(widgetTemplates, widget.kind)) return;
  const height = widget.size + 8;
  const item = {
    id: nextLayerId(draft.objects, widget.kind), type: "text", template: widgetTemplates[widget.kind],
    x: 8, y: 8 + (draft.objects.length * height) % (H - height - 15), width: W - 16, height,
    font_family: "lv_font_chicago_" + widget.size, font_size: widget.size, align: widget.align, stroke: widget.color,
  };
  const error = projectError({ ...draft, objects: [...draft.objects, item] }, false);
  if (error) { status.value = error; return; }
  draft.objects.push(item);
  selected.value = draft.objects.length - 1;
}
function makeObject(type) {
  const base = { id: nextLayerId(project.value.objects, type), type, x: 32, y: 32, width: 100, height: 40, stroke: "#000000", fill: "transparent", stroke_width: 1, border_radius: 0, visible_if: "" };
  if (type === "line") Object.assign(base, { angle: "", max: 60 });
  if (type === "flip" || type === "odometer") Object.assign(base, { template: "{hour}:{minute}:{second}", font_family: "lv_font_chicago_48", font_size: 48, align: "center" });
  if (type === "text") Object.assign(base, { template: "{time_min}", font_family: "lv_font_chicago_8", font_size: 8, align: "left", random: [] });
  project.value.objects.push(base); selected.value = project.value.objects.length - 1; render();
}
function addTapZone() {
  const draft = project.value;
  const zone = createTapZone(draft.objects);
  const error = projectError({ ...draft, objects: [...draft.objects, zone] }, false);
  if (error) { status.value = error; return; }
  draft.objects.push(zone);
  selected.value = draft.objects.length - 1;
}
function assetUrl(projectName, asset) { return isLoading.value ? loadingScreenAssetUrl(projectName, asset) : clockFaceAssetUrl(projectName, asset); }
function listAssets(projectName) { return isLoading.value ? listLoadingScreenAssets(projectName) : listClockFaceAssets(projectName); }
function loadProject(projectName, signal) { return isLoading.value ? loadLoadingScreen(projectName, signal) : loadClockFace(projectName, signal); }
function saveProject(projectName, json, create) { return isLoading.value ? saveLoadingScreen(projectName, json, create) : saveClockFace(projectName, json, create); }
function uploadAsset(projectName, asset, blob, mode) { return isLoading.value ? uploadLoadingScreenAsset(projectName, asset, blob, mode) : uploadClockFaceAsset(projectName, asset, blob, mode); }
function addSelectedObject() {
  if (!objectTypes.value.includes(newObjectType.value)) return;
  if (newObjectType.value === "image") upload.value?.click();
  else makeObject(newObjectType.value);
}
function removeObject() { if (object.value) { imageCache.remove(object.value.id); project.value.objects.splice(selected.value, 1); selected.value = Math.min(selected.value, project.value.objects.length - 1); render(); } }
function duplicateObject() {
  const original = object.value;
  if (!original) return;
  // Only JSON layer data is editable. Decoded images live outside Vue's proxies.
  const copy = JSON.parse(JSON.stringify(original));
  const ids = new Set(project.value.objects.map(item => item.id));
  const base = `${original.id || original.type}_copy`;
  copy.id = base;
  for (let n = 2; ids.has(copy.id); ++n) copy.id = `${base}_${n}`;
  copy.x = Number(copy.x || 0) + 6;
  copy.y = Number(copy.y || 0) + 6;
  if (copy.type === "image") {
    imageCache.copy(original.id, copy.id);
  }
  project.value.objects.splice(selected.value + 1, 0, copy);
  selected.value++;
  render();
}
function moveObject(direction) { if (!object.value) return; const next = selected.value + direction; if (next < 0 || next >= project.value.objects.length) return; const [item] = project.value.objects.splice(selected.value, 1); project.value.objects.splice(next, 0, item); selected.value = next; render(); }
function toggleObjectFlag(key) { if (!object.value) return; object.value.editor ||= {}; object.value.editor[key] = !object.value.editor[key]; render(); }
function translation(key) {
  const entry = project.value.translations?.[key];
  const value = entry?.[previewLanguage.value];
  return (isLoading.value && !value ? entry?.en : value) ?? entry?.en ?? "";
}
function localizeTemplate(template) {
  return template.replace(/\{tr\.([^}]+)\}/g, (_, key) => translation(key));
}
function format(template = "", context = values) {
  return localizeTemplate(template).replace(/\{([\w.]+)\}/g, (_, key) => {
    if (mqttKeys.includes(key)) return "--";
    const value = context[key];
    return typeof value === "object" ? JSON.stringify(value) : (value ?? `{${key}}`);
  });
}
function valueLabel(key) { if (key === "time") return t("time"); if (key === "alarm_active") return t("faceEditorAlarmActive"); return t(`faceEditorValue_${key}`); }
function objectTypeLabel(type) { return t(`faceEditorType_${type}`); }
function alignmentLabel(alignment) { return t(`faceEditorAlignment_${alignment}`); }
function isVisible(expression = "") {
  if (!expression.trim()) return true;
  return expression.split(/\s+and\s+/).every((term) => {
    const match = term.trim().match(/^(!?)(\w+)(?:\s*(==|!=)\s*(.+))?$/); if (!match) return false;
    const [, not, key, op, raw] = match; const current = values[key];
    if (!op) return not ? !current : !!current;
    const wanted = raw.replace(/["']/g, "").trim(); const equal = String(current) === wanted;
    return op === "==" ? equal : !equal;
  });
}
function randomText(item) {
  if (!item.random?.length) return item.template || "";
  const configured = project.value.random_interval_seconds;
  const interval = Number.isInteger(configured) ? Math.max(1, configured) : 60;
  const bucket = Math.floor(tick.value / interval);
  return item.random[bucket % item.random.length];
}
function previewLines(item) {
  // Loading labels go straight to LVGL after translation, without clock tokens.
  if (isLoading.value) return localizeTemplate(item.template || "").split("\n");
  return format(randomText(item)).split(/\{newline\}|\n/);
}
function requestGlyph(font, code) {
  const key = `${font}:${code}`;
  if (glyphs.has(key)) return glyphs.get(key);
  // A null entry covers pending, offline and demo requests. Only a usable
  // bitmap can improve the fallback and therefore needs another paint.
  glyphs.set(key, null);
  fetchClockFaceGlyph(font, code).then(glyph => {
    if (lifecycle.signal.aborted || typeof glyph?.pixels !== "string" ||
        !Number.isFinite(glyph.advance) || glyph.pixels.length !== glyph.width * glyph.height) return;
    glyphs.set(key, glyph);
    render();
  }).catch(() => { /* Keep the browser fallback for this editor session. */ });
  return null;
}
function pixelText(ctx, item) {
  const font = item.font_family || "lv_font_chicago_8"; const lines = previewLines(item);
  const fallback = Number(item.font_size) || 8;
  const rgb = color(item.stroke || "#000");
  lines.forEach((line, lineIndex) => {
    const run = [...line].map((character) => ({ character, glyph: requestGlyph(font, Math.min(0xFF, character.codePointAt(0))) }));
    const width = run.reduce((total, entry) => total + (entry.glyph ? entry.glyph.advance : Math.ceil(fallback * 0.62)), 0);
    let x = Number(item.x) || 0; if (item.align === "center") x += ((Number(item.width) || 0) - width) / 2; if (item.align === "right") x += (Number(item.width) || 0) - width;
    for (const entry of run) {
      const glyph = entry.glyph;
      if (!glyph) {
        const advance = Math.ceil(fallback * 0.62);
        ctx.save();
        ctx.fillStyle = item.stroke || "#000000";
        ctx.textBaseline = "top";
        ctx.font = fallback + "px monospace";
        ctx.fillText(entry.character, x, (Number(item.y) || 0) + lineIndex * fallback, advance);
        ctx.restore();
        x += advance;
        continue;
      }
      const top = Math.round((Number(item.y) || 0) + lineIndex * glyph.lineHeight + glyph.lineHeight - glyph.baseLine - glyph.height - glyph.offsetY);
      for (let y = 0; y < glyph.height; y += 1) for (let px = 0; px < glyph.width; px += 1) if (glyph.pixels[y * glyph.width + px] === "1") { ctx.fillStyle = `rgb(${rgb[0]} ${rgb[1]} ${rgb[2]})`; ctx.fillRect(Math.floor(x + glyph.offsetX + px), top + y, 1, 1); }
      x += glyph.advance;
    }
  });
}
function objectBounds(item) {
  const x = Number(item.x) || 0, y = Number(item.y) || 0;
  const w = Number(item.width) || 0, h = Number(item.height) || 0;
  if (item.type === "line") {
    let endX = x + w, endY = y + h;
    const value = Number(format(String(item.angle)));
    if (item.angle && Number(item.max) > 0 && Number.isFinite(value)) {
      const radians = value / Number(item.max) * Math.PI * 2;
      const length = Math.abs(h || w);
      endX = x + Math.round(Math.sin(radians) * length);
      endY = y - Math.round(Math.cos(radians) * length);
    }
    const pad = Math.floor((Number(item.stroke_width) || 1) / 2);
    return { x: Math.min(x, endX) - pad, y: Math.min(y, endY) - pad,
      w: Math.abs(endX - x) + 1 + pad * 2, h: Math.abs(endY - y) + 1 + pad * 2 };
  }
  if (item.type !== "text" || item.tap_action) return { x, y, w, h };

  const font = item.font_family || "lv_font_chicago_8";
  const lines = previewLines(item);
  const fallback = Number(item.font_size) || 8;
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  lines.forEach((line, lineIndex) => {
    const run = [...line].map((character) => requestGlyph(font, Math.min(0xFF, character.codePointAt(0))));
    const textWidth = run.reduce((total, glyph) => total + (glyph ? glyph.advance : Math.ceil(fallback * 0.62)), 0);
    let cursor = x;
    if (item.align === "center") cursor += (w - textWidth) / 2;
    if (item.align === "right") cursor += w - textWidth;
    for (const glyph of run) {
      if (!glyph) {
        const top = y + lineIndex * fallback;
        minX = Math.min(minX, cursor);
        minY = Math.min(minY, top);
        cursor += Math.ceil(fallback * 0.62);
        maxX = Math.max(maxX, cursor);
        maxY = Math.max(maxY, top + fallback);
        continue;
      }
      const top = Math.round(y + lineIndex * glyph.lineHeight + glyph.lineHeight - glyph.baseLine - glyph.height - glyph.offsetY);
      minX = Math.min(minX, Math.floor(cursor + glyph.offsetX));
      minY = Math.min(minY, top);
      maxX = Math.max(maxX, Math.floor(cursor + glyph.offsetX) + glyph.width);
      maxY = Math.max(maxY, top + glyph.height);
      cursor += glyph.advance;
    }
  });
  return Number.isFinite(minX) ? { x: minX, y: minY, w: maxX - minX, h: maxY - minY } : { x, y, w, h: fallback };
}
function resolveImageUrl(item, context) {
  const source = format(item.template || item.source || "", context);
  if (!source) return "";
  if (/^(data:|https?:)/.test(source)) return source;
  const asset = source.split("/").pop();
  return selectedFace.value && asset ? assetUrl(selectedFace.value, asset) : source;
}
function ensureImage(item, context, cacheId = item.id) {
  const url = resolveImageUrl(item, context);
  const template = format(item.template || item.source || "", context);
  const image = imageCache.preview(cacheId, template, url, loadImage, render);
  // Decoding preview variants must not create edits or undo steps.
  return image;
}
function color(input) { const probe = document.createElement("canvas").getContext("2d"); probe.fillStyle = input; const hex = probe.fillStyle; const bits = hex.match(/[\da-f]{2}/gi); return bits ? bits.map((v) => parseInt(v, 16)) : [0, 0, 0]; }
const motionStart = performance.now();
let frameTime = 0;
const animated = computed(() => !isLoading.value && project.value.objects.some(item => item.animation || item.sprite));
function previewLayer(item) {
  if (isLoading.value || !item.animation) return item;
  const offset = motionOffset(item.animation, frameTime);
  return { ...item, x: Number(item.x) + offset.x, y: Number(item.y) + offset.y };
}
function setMotion(effect) {
  if (!effect) delete object.value.animation;
  else object.value.animation = { period_ms: 2400, distance: -12, ...object.value.animation, effect };
}
const shopPreview = shallowRef(null);
function render() {
  drawProject(canvas.value, project.value, true);
  if (shopPreview.value) drawProject(shopPreview.value.canvas, shopPreview.value.project, false);
}
function drawProject(el, shown, selection) {
  if (!el) return;
  const ctx = el.getContext("2d");
  ctx.imageSmoothingEnabled = false; ctx.fillStyle = shown.background || "#fff"; ctx.fillRect(0, 0, W, H);
  shown.objects.forEach((item) => {
    if (item.editor?.hidden || !isVisible(item.visible_if)) return;
    item = previewLayer(item);
    const x = Number(item.x) || 0, y = Number(item.y) || 0, w = Number(item.width) || 0, h = Number(item.height) || 0;
    ctx.lineWidth = Number(item.stroke_width) || 1; ctx.strokeStyle = item.stroke || "#000"; ctx.fillStyle = item.fill || "transparent";
    if (item.type === "rectangle") {
      ctx.beginPath();
      if (Number(item.border_radius) > 0) ctx.roundRect(x, y, w, h, Number(item.border_radius));
      else ctx.rect(x, y, w, h);
      if (item.fill && item.fill !== "transparent") ctx.fill();
      if (item.stroke_width !== 0) {
        if (Number(item.border_radius) > 0) ctx.stroke();
        else ctx.strokeRect(x + 0.5, y + 0.5, Math.max(0, w - 1), Math.max(0, h - 1));
      }
    }
    else if (item.type === "circle") { ctx.beginPath(); ctx.ellipse(x + w / 2, y + h / 2, Math.abs(w / 2), Math.abs(h / 2), 0, 0, Math.PI * 2); if (item.fill && item.fill !== "transparent") ctx.fill(); ctx.stroke(); }
    else if (item.type === "odometer_background") { ctx.beginPath(); ctx.roundRect(x, y, w, h, Number(item.border_radius) || 6); if (item.fill && item.fill !== "transparent") ctx.fill(); ctx.stroke(); }
    else if (item.type === "flip_background") { if (item.fill && item.fill !== "transparent") ctx.fillRect(x, y, w, h); ctx.strokeRect(x + 0.5, y + 0.5, Math.max(0, w - 1), Math.max(0, h - 1)); }
    else if (item.type === "line") { const value = Number(format(String(item.angle || ""))); const rotated = item.angle && Number.isFinite(value) && Number(item.max) > 0; const radians = rotated ? value / Number(item.max) * Math.PI * 2 : 0; const length = Math.abs(h || w); const endX = rotated ? x + Math.round(Math.sin(radians) * length) : x + w; const endY = rotated ? y - Math.round(Math.cos(radians) * length) : y + h; ctx.beginPath(); ctx.moveTo(x + 0.5, y + 0.5); ctx.lineTo(endX + 0.5, endY + 0.5); ctx.stroke(); }
    else if (item.type === "text") pixelText(ctx, item);
    else if (item.type === "flip") { const text = format(randomText(item)); const half = Math.floor((h - 6) / 2); ctx.fillStyle = "#55544e"; ctx.beginPath(); ctx.roundRect(x, y, w, h, 6); ctx.fill(); ctx.strokeStyle = "#77766e"; ctx.stroke(); ctx.fillStyle = "#1d1d1d"; ctx.fillRect(x + 2, y + 2, w - 4, half); ctx.fillStyle = "#101010"; ctx.fillRect(x + 2, y + 4 + half, w - 4, half); ctx.fillStyle = "#b1afa4"; ctx.beginPath(); ctx.roundRect(x + 1, y + Math.floor(h / 2) - 3, 4, 6, 2); ctx.fill(); ctx.beginPath(); ctx.roundRect(x + w - 5, y + Math.floor(h / 2) - 3, 4, 6, 2); ctx.fill(); pixelText(ctx, { ...item, y: y + Math.floor((h - (Number(item.font_size) || 48)) / 2) - 4, template: text, random: [], stroke: "#ffffff" }); }
    else if (item.type === "flip" || item.type === "odometer") { const fallback = item.type === "flip" ? "#181818" : "#080808"; const fill = item.fill && item.fill !== "transparent" ? item.fill : fallback; const text = format(randomText(item)); const cellWidth = text.length ? w / text.length : w; const textY = y + Math.floor((h - (Number(item.font_size) || 48)) / 2) - 6 + (item.type === "odometer" ? 2 : 0); ctx.fillStyle = fill; if (item.type === "odometer" || Number(item.border_radius) > 0) { ctx.beginPath(); ctx.roundRect(x, y, w, h, Number(item.border_radius) || (item.type === "odometer" ? 6 : 0)); ctx.fill(); if (item.type !== "odometer" || text.length > 1) ctx.stroke(); } else { ctx.fillRect(x, y, w, h); ctx.strokeRect(x + 0.5, y + 0.5, Math.max(0, w - 1), Math.max(0, h - 1)); } if (item.type === "flip") { ctx.beginPath(); ctx.moveTo(x, y + h / 2 + 0.5); ctx.lineTo(x + w, y + h / 2 + 0.5); ctx.stroke(); } [...text].forEach((character, index) => { let textX = x + index * cellWidth, textWidth = cellWidth; let clipped = false; if (item.type === "odometer" && /\d/.test(character)) { const windowWidth = cellWidth - 2; const windowX = textX + (cellWidth - windowWidth) / 2; ctx.beginPath(); ctx.roundRect(windowX, y, windowWidth, h, 2); ctx.stroke(); ctx.save(); ctx.beginPath(); ctx.roundRect(windowX, y, windowWidth, h, 2); ctx.clip(); textX = windowX; textWidth = windowWidth; clipped = true; } pixelText(ctx, { ...item, x: textX, y: textY, width: textWidth, template: character, random: [], stroke: "#ffffff" }); if (clipped) ctx.restore(); }); }
    else if (item.type === "colon") { if (!item.blink || tick.value % 2) { ctx.fillStyle = item.stroke || "#ffffff"; [h / 3 - 2, h * 2 / 3 - 2].forEach((dotY) => { ctx.beginPath(); ctx.arc(x + w / 2, y + dotY + 2, 2, 0, Math.PI * 2); ctx.fill(); }); } }
    else if (item.type === "image") {
      if (isLoading.value && item.id === "module" && String(item.template || "").includes("{i2c}")) {
        const offsetX = Number(item.next_module_x) || 0, offsetY = Number(item.next_module_y) || 0;
        Object.entries(values.i2c).forEach(([i2c, available], index) => {
          const module = { ...item, x: x + index * offsetX, y: y + index * offsetY };
          const cacheId = `${item.id}:${i2c}`;
          const image = ensureImage(module, { ...values, i2c }, cacheId);
          if (!image) return;
          ctx.drawImage(available ? image : missingModuleImage(image), module.x, module.y, w, h);
        });
      } else {
        const image = ensureImage(item);
        if (image && item.sprite) {
          const index = frameAt(item.sprite, frameTime);
          ctx.drawImage(image, index % item.sprite.columns * w, Math.floor(index / item.sprite.columns) * h,
            w, h, x, y, w, h);
        } else if (image) ctx.drawImage(image, x, y, w, h);
      }
    }
  });
  if (selection && object.value) {
    const item = previewLayer(object.value);
    const bounds = objectBounds(item);
    ctx.save();
    ctx.lineWidth = 1;
    ctx.setLineDash([2, 2]);
    ctx.strokeStyle = "#147ef5";
    if (item.tap_action) {
      ctx.fillStyle = "rgba(20,126,245,.12)";
      ctx.fillRect(bounds.x, bounds.y, bounds.w, bounds.h);
      ctx.strokeRect(bounds.x + .5, bounds.y + .5, bounds.w - 1, bounds.h - 1);
    } else ctx.strokeRect(bounds.x - 2, bounds.y - 2, bounds.w + 4, bounds.h + 4);
    ctx.restore();
  }
}
function pointer(event) { const rect = canvas.value.getBoundingClientRect(); return { x: Math.floor((event.clientX - rect.left) * W / rect.width), y: Math.floor((event.clientY - rect.top) * H / rect.height) }; }
function beginDrag(event) {
  if (!object.value || object.value.editor?.locked) return;
  const p = pointer(event), item = previewLayer(object.value);
  const bounds = item.type === "line" ? objectBounds(item)
    : { x: item.x, y: item.y, w: item.width, h: item.height };
  if (p.x < bounds.x || p.x >= bounds.x + bounds.w || p.y < bounds.y || p.y >= bounds.y + bounds.h) return;
  drag.value = { p, x: Number(object.value.x), y: Number(object.value.y) };
  canvas.value.setPointerCapture(event.pointerId);
}
function moveDrag(event) { if (!drag.value || !object.value) return; const p = pointer(event); object.value.x = Math.round(drag.value.x + p.x - drag.value.p.x); object.value.y = Math.round(drag.value.y + p.y - drag.value.p.y); render(); }
function endDrag() { drag.value = null; render(); }
async function addLettering(data) {
  const draft = project.value;
  try {
    const image = await loadImage(data);
    if (draft !== project.value || lifecycle.signal.aborted) return;
    const id = nextLayerId(draft.objects, "lettering");
    const width = image.naturalWidth, height = image.naturalHeight;
    const layer = { id, type: "image", template: id + ".png", width, height,
      x: Math.floor((W - width) / 2), y: Math.floor((H - height) / 2),
      ratio: width / height, keep_ratio: true };
    const error = projectError({ ...draft, objects: [...draft.objects, layer] }, isLoading.value);
    if (error) { status.value = error; return; }
    imageCache.setLocal(layer, image);
    draft.objects.push(layer);
    selected.value = draft.objects.length - 1;
  } catch { status.value = t("editorFontError"); }
}
async function addImage(event) {
  const file = event.target.files?.[0];
  if (!file) return;
  event.target.value = "";
  if (!isLoading.value && (file.type === "image/gif" || /\.gif$/i.test(file.name))) {
    const draft = project.value;
    status.value = t("editorGifReading");
    try {
      const { image, width, height, sprite } = await makeAtlas(file, loadImage, lifecycle.signal);
      const blob = await imagePng(image);
      if (draft !== project.value || lifecycle.signal.aborted) return;
      if (blob.size > freeStorage.value) { status.value = t("faceEditorImageStorageFull"); return; }
      const id = nextLayerId(draft.objects, "gif");
      const layer = { id, type: "image", template: id + ".png", sprite, width, height,
        x: Math.floor((W - width) / 2), y: Math.floor((H - height) / 2) };
      const error = projectError({ ...draft, objects: [...draft.objects, layer] }, false);
      if (error) { status.value = error; return; }
      imageCache.setLocal(layer, image);
      draft.objects.push(layer);
      selected.value = draft.objects.length - 1;
      status.value = t("editorGifReady", { count: sprite.delays_ms.length });
    } catch {
      if (draft === project.value && !lifecycle.signal.aborted) status.value = t("editorGifError");
    }
    return;
  }
  if (file.size > freeStorage.value) {
    status.value = t("faceEditorImageStorageFull");
    return;
  }
  const draft = project.value;
  try {
    const data = await fileToDataUrl(file);
    const image = await loadImage(data);
    if (draft !== project.value || lifecycle.signal.aborted) return;
    const scale = Math.min(1, 240 / image.naturalWidth, 160 / image.naturalHeight);
    const template = safeFaceName(file.name.replace(/\.[^.]+$/, "")).slice(0, 60) + ".png";
    const item = {
      id: nextLayerId(draft.objects, "image"), type: "image", template, assetName: template,
      ratio: image.naturalWidth / image.naturalHeight, x: 20, y: 20,
      width: Math.round(image.naturalWidth * scale), height: Math.round(image.naturalHeight * scale),
      keep_ratio: true, visible_if: "",
    };
    imageCache.setLocal(item, image);
    draft.objects.push(item);
    selected.value = draft.objects.length - 1;
    render();
  } catch {
    if (draft === project.value && !lifecycle.signal.aborted)
      status.value = t("faceEditorImageReadFailed", { name: file.name });
  }
}
function resizeImage(axis) { const item = object.value; if (item?.type === "image" && item.keep_ratio && item.ratio) { if (axis === "height") item.width = Math.round(Number(item.height) * item.ratio); else item.height = Math.round(Number(item.width) / item.ratio); } render(); }
function insertPlaceholder() { if (!object.value) return; object.value.template = `${object.value.template || ""}{${selectedPlaceholder.value}}`; render(); }
function insertImagePlaceholder() { if (!object.value) return; object.value.template = `${object.value.template || object.value.source || ""}{${selectedPlaceholder.value}}`; render(); }
function setPreviewWeather(asset) { values.weather_asset = asset; render(); }
function addTranslation() { const key = window.prompt(t("faceEditorTranslationKeyPrompt"), t("faceEditorTranslationKeyDefault")); const normalized = key?.trim().replace(/[^a-zA-Z0-9_-]+/g, "_"); if (!normalized) return; project.value.translations ||= {}; project.value.translations[normalized] ||= { en: normalized, fr: normalized, es: normalized, de: normalized, it: normalized }; }
function removeTranslation(key) { delete project.value.translations?.[key]; }
function addVisibleRule() { visibleRules.value = [...visibleRules.value, { key: "weather_available", operator: "==", value: "true" }]; }
function updateVisibleRule(index, field, value) { const rules = visibleRules.value; rules[index][field] = value; if (field === "key") rules[index].value = typeof values[value] === "boolean" ? "true" : String(values[value] ?? ""); visibleRules.value = rules; }
function removeVisibleRule(index) { const rules = visibleRules.value; rules.splice(index, 1); visibleRules.value = rules; }
function selectFont() { const font = lvglFonts.value.find((entry) => entry.id === object.value?.font_family); if (font) object.value.font_size = font.size; render(); }
function fileToDataUrl(file) { return new Promise((resolve, reject) => { const r = new FileReader(); r.onload = () => resolve(r.result); r.onerror = reject; r.readAsDataURL(file); }); }
function loadImage(source) { return new Promise((resolve, reject) => { const image = new Image(); image.onload = () => resolve(image); image.onerror = reject; image.src = source; }); }
function projectJson() { return serializeProject(project.value); }
function download(name, blob) { const link = document.createElement("a"); link.href = URL.createObjectURL(blob); link.download = name; link.click(); setTimeout(() => URL.revokeObjectURL(link.href), 1000); }
async function exportJson() { try { await navigator.clipboard.writeText(projectJson()); status.value = t("faceEditorJsonCopied"); } catch { status.value = t("faceEditorClipboardExportUnavailable"); } }
async function* projectFiles(source, snapshot, captured, options) {
  const { assets } = source ? await listAssets(source) : { assets: [] };
  const files = planProjectCopy(snapshot, assets, captured, options);
  const error = projectError(snapshot, isLoading.value);
  if (error) throw new Error(error);
  for (const { name, image } of files) {
    let blob;
    if (image) blob = await imagePng(image);
    else {
      const response = await fetch(assetUrl(source, name), { signal: lifecycle.signal });
      if (!response.ok) throw new Error(name);
      blob = await response.blob();
    }
    if (!blob.size) throw new Error(name);
    yield { name, blob };
  }
}

async function exportArchive() {
  const source = selectedFace.value;
  try {
    const snapshot = JSON.parse(projectJson());
    checkLayerIds(snapshot);
    const captured = imageCache.capture(snapshot);
    const entries = [];
    // The device has no sound-download route. Supply the original MP3 for
    // custom sounds; all three built-in paths exist on standard installations.
    if (isLoading.value && customSound(snapshot.sound)) {
      if (!window.confirm(t("editorArchiveSound", { path: snapshot.sound }))) return;
      const picker = document.createElement("input");
      picker.type = "file";
      picker.accept = ".mp3,audio/mpeg";
      const file = await new Promise(resolve => {
        picker.onchange = () => resolve(picker.files[0]);
        picker.oncancel = () => resolve();
        picker.click();
      });
      if (!file) return;
      if (file.size > maxArchive) throw new Error();
      const data = new Uint8Array(await file.arrayBuffer());
      checkSound(data);
      entries.push({ name: "sound.mp3", data });
    }
    for await (const { name, blob } of projectFiles(source, snapshot, captured, { referencedOnly: true }))
      entries.push({ name, data: new Uint8Array(await blob.arrayBuffer()) });
    entries.unshift({ name: projectFilename.value, data: new TextEncoder().encode(JSON.stringify(snapshot)) });
    const zip = zipEntries(entries);
    if (zip.size > maxArchive || entries.length > 256) throw new Error();
    download(`${source || safeFaceName(snapshot.name)}.zip`, zip);
    status.value = t("faceEditorArchiveExported", { count: entries.length });
  } catch {
    status.value = t("faceEditorArchiveExportFailed", { project: projectLabel.value });
  }
}
async function importArchive(event) {
  const file = event.target.files?.[0];
  if (!file) return;
  try {
    if (file.size > maxArchive) throw new Error();
    const draft = project.value, before = projectJson();
    const { entries, project: parsed } = await readProjectArchive(await file.arrayBuffer(), isLoading.value, freeStorage.value, sounds.value);
    if (lifecycle.signal.aborted) return;
    if (isLoading.value) parsed.protected = false;
    const name = window.prompt(t("faceEditorImportAs", { project: projectLabel.value }), safeFaceName(parsed.name));
    if (name === null) return;
    const face = safeFaceName(name);
    if (face.length >= (isLoading.value ? 48 : 40) || savedFaces.value.includes(face)) throw new Error();
    for (const [asset, data] of entries) {
      if (!/\.png$/i.test(asset)) continue;
      const result = await uploadAsset(face, asset, new Blob([data], { type: "image/png" }), "create");
      if (result?.ok !== true) throw new Error();
    }
    if (entries.has("sound.mp3")) {
      const result = await uploadSound(new File([entries.get("sound.mp3")], face + ".mp3", { type: "audio/mpeg" }));
      if (result?.ok !== true || !result.path) throw new Error();
      parsed.sound = result.path;
    }
    if ((await saveProject(face, JSON.stringify(parsed), true))?.ok !== true) throw new Error();
    if (isLoading.value) emit("project-changed");
    await refreshSavedFaces();
    if (lifecycle.signal.aborted || draft !== project.value || before !== projectJson()) return;
    if (await openFromMaclock(face)) status.value = t("faceEditorArchiveImported", { count: entries.size });
  } catch { status.value = t("faceEditorArchiveUnsupported", { project: projectLabel.value }); }
  finally { event.target.value = ""; }
}
function rememberProject(name) {
  try {
    if (name) localStorage.setItem(lastProjectKey.value, name);
    else localStorage.removeItem(lastProjectKey.value);
  } catch { /* Optional browser preference; the device operation already succeeded. */ }
}

async function refreshSavedFaces() {
  try {
    const result = isLoading.value ? await fetchLoadingScreens() : await fetchClockFaces();
    savedFaces.value = isLoading.value ? result.screens || [] : result.faces || [];
    savedFaceOptions.value = await projectOptions(savedFaces.value, loadProject, lifecycle.signal);
    return true;
  } catch {
    status.value = t("faceEditorListFailed", { project: projectLabel.value });
    return false;
  }
}

async function openFromMaclock(name = selectedFace.value) {
  const request = ++openGeneration;
  const previous = project.value;
  const before = projectJson();
  const current = () => request === openGeneration && !lifecycle.signal.aborted && project.value === previous;
  try {
    const loaded = await loadProject(name, lifecycle.signal);
    if (!current()) return false;
    const prepared = [];
    for (const item of loaded.objects) {
      if (item.type !== "image") continue;
      item.template ||= item.source || "";
      if (item.template.includes("{i2c}")) continue;
      const asset = format(item.template).split("/").pop();
      if (!asset) continue;
      const url = assetUrl(name, asset);
      const image = await loadImage(url);
      if (!current()) return false;
      item.assetName = asset;
      item.ratio = image.naturalWidth / image.naturalHeight;
      prepared.push({ id: item.id, image, url });
    }
    if (before !== projectJson()) return false;
    // Commit selection, manifest and pixels together only after decoding succeeds.
    imageCache.replace(prepared);
    project.value = loaded;
    selectedFace.value = name;
    selected.value = loaded.objects.length ? 0 : -1;
    resetHistory();
    rememberProject(name);
    status.value = t("faceEditorLoaded", { name });
    render();
    return true;
  } catch {
    if (current()) status.value = t("faceEditorLoadFailed", { project: projectLabel.value });
    return false;
  }
}
function safeFaceName(name) { return String(name || "").toLowerCase().replace(/[^a-z0-9_-]+/g, "_").replace(/^_+|_+$/g, "") || "clock_face"; }
function adoptDesign(design) {
  if (isLoading.value || projectError(design, false)) return;
  if ((selectedFace.value || project.value.objects.length) && !window.confirm(t("editorReplace"))) return;
  newProject();
  project.value = JSON.parse(JSON.stringify(design));
  selected.value = design.objects.findIndex(layer => layer.type === "text");
  resetHistory();
}
function newProject() {
  ++openGeneration;
  project.value = {
    format: projectFormat.value, version: 1, name: isLoading.value ? "Untitled Loading Screen" : "Untitled Face",
    width: W, height: H, background: "#ffffff", random_interval_seconds: 60, translations: {}, objects: [],
  };
  selected.value = -1;
  selectedFace.value = "";
  rememberProject("");
  imageCache.clear();
  resetHistory();
  status.value = t("faceEditorNewProject", { project: projectLabel.value });
  render();
}
async function imagePng(image) {
  const out = document.createElement("canvas");
  out.width = image.naturalWidth;
  out.height = image.naturalHeight;
  out.getContext("2d").drawImage(image, 0, 0);
  const blob = await new Promise(resolve => out.toBlob(resolve, "image/png"));
  if (!blob?.size) throw new Error();
  return blob;
}
const cleaning = ref(false);
async function cleanUnusedImages() {
  const name = selectedFace.value;
  if (!name || cleaning.value || project.value.protected) return;
  const kind = isLoading.value ? "loading" : "clockface";
  cleaning.value = true;
  try {
    const { images } = await previewUnusedImages(kind, name, lifecycle.signal);
    if (lifecycle.signal.aborted || name !== selectedFace.value) return;
    const inDraft = file => historyUses(file) || project.value.objects.some(item =>
      [item.template, item.source, item.assetName].includes(file));
    const unused = images.filter(image => !inDraft(image.name));
    if (!unused.length) {
      status.value = t("noUnusedImages");
      return;
    }
    const list = unused.map(image => image.name + " (" + image.bytes + " B)").join("\n");
    if (!window.confirm(t("removeUnusedImages", { name }) + "\n\n" + list)) return;
    for (const image of unused) {
      if (lifecycle.signal.aborted || name !== selectedFace.value || inDraft(image.name)) return;
      await removeUnusedImage(kind, name, image);
      freeStorage.value += image.bytes;
    }
    status.value = t("imagesRemoved", { count: unused.length });
  } catch (error) {
    status.value = error?.message || t("saveError");
  } finally {
    cleaning.value = false;
  }
}

async function saveToMaclock(name) {
  const json = projectJson();
  const error = projectError(JSON.parse(json), isLoading.value, json);
  if (error) { status.value = error; return; }
  const source = selectedFace.value;
  const face = typeof name === "string" ? safeFaceName(name) : source || safeFaceName(project.value.name);
  const create = face !== source;
  try {
    if (face.length >= (isLoading.value ? 48 : 40) || (create && savedFaces.value.includes(face))) throw new Error();
    const snapshot = JSON.parse(json);
    const draft = project.value;
    const captured = imageCache.capture(snapshot);
    const changed = await encodeChanges(captured, imagePng);
    if (create && source) {
      // Save As must retain unpreviewed weather and module variants too.
      for (const asset of (await listAssets(source)).assets) {
        const response = await fetch(assetUrl(source, asset));
        if (!response.ok || (await uploadAsset(face, asset, await response.blob(), "create"))?.ok !== true)
          throw new Error();
      }
    }
    const revision = await publishRevision({
      project: snapshot, loading: isLoading.value, changed,
      upload: (asset, blob) => uploadAsset(face, asset, blob, "fresh"),
      commit: data => saveProject(face, data, create),
    });
    if (source !== selectedFace.value || project.value !== draft || lifecycle.signal.aborted) return;
    imageCache.acknowledge(draft, revision, captured, asset => assetUrl(face, asset));
    selectedFace.value = face;
    rememberProject(face);
    await refreshSavedFaces();
    if (isLoading.value) emit("project-changed");
    status.value = t("faceEditorSaved", { path: `/${isLoading.value ? "loading" : "clockface"}/${face}/${projectFilename.value}` }); render();
  } catch { status.value = t("faceEditorSaveFailed", { project: projectLabel.value }); }
}
async function saveAsToMaclock() {
  const name = window.prompt(t("faceEditorSaveAs", { project: projectLabel.value }), safeFaceName(project.value.name));
  if (name === null) return;
  project.value.name = name.trim() || project.value.name;
  await saveToMaclock(name);
}
async function useOnMaclock() {
  if (!selectedFace.value) return;
  try { await selectClockFace(selectedFace.value); status.value = t("faceEditorUsing", { name: selectedFace.value }); } catch { status.value = t("faceEditorSelectFailed"); }
}
async function openAndUseFace(face) {
  if (await openFromMaclock(face.id) && !isLoading.value) await useOnMaclock();
}
async function renameLoadingProject() {
  if (!isLoading.value || !selectedFace.value) return;
  const next = window.prompt(t("faceEditorRenameLoadingScreen"), selectedFace.value);
  if (next === null || !next.trim() || next === selectedFace.value) return;
  try { await renameLoadingScreen(selectedFace.value, safeFaceName(next)); selectedFace.value = safeFaceName(next); await refreshSavedFaces(); emit("project-changed"); status.value = t("faceEditorLoadingRenamed"); } catch { status.value = t("faceEditorLoadingRenameFailed"); }
}
async function deleteLoadingProject() {
  const name = selectedFace.value;
  const draft = project.value;
  if (!isLoading.value || !name || draft.protected) {
    if (draft.protected) status.value = t("faceEditorLoadingProtected");
    return;
  }
  const request = ++openGeneration;
  const before = projectJson();
  const current = () => request === openGeneration && !lifecycle.signal.aborted && project.value === draft;
  try {
    await deleteLoadingScreen(name);
    if (project.value === draft && selectedFace.value === name && !lifecycle.signal.aborted) {
      selectedFace.value = "";
      rememberProject("");
    }
    emit("project-changed");
    if (!await refreshSavedFaces() || !current() || selectedFace.value || before !== projectJson()) return;
    if (savedFaces.value.length) {
      // A superseded or failed open must not reset the newer draft.
      if (!await openFromMaclock(savedFaces.value[0])) return;
    } else {
      newProject();
    }
    status.value = t("faceEditorLoadingDeleted");
  } catch {
    if (current()) status.value = t("faceEditorLoadingDeleteFailed");
  }
}
async function duplicateLoadingProject() {
  if (!isLoading.value || !selectedFace.value) return;
  const next = window.prompt(t("faceEditorDuplicateLoadingScreen"), `${selectedFace.value}_copy`);
  if (!next) return;
  const name = safeFaceName(next);
  const source = selectedFace.value;
  const draft = project.value;
  const request = ++openGeneration;
  const current = () => request === openGeneration && !lifecycle.signal.aborted &&
    project.value === draft && selectedFace.value === source;
  try {
    const before = projectJson();
    const copy = JSON.parse(before);
    if (copy.format !== projectFormat.value || copy.version !== 1 || copy.width !== W || copy.height !== H ||
        name === source || name.length >= 48 || !next.trim()) throw new Error();
    copy.name = `${copy.name} Copy`;
    copy.protected = false;
    const error = projectError(copy, true);
    if (error) { status.value = error; return; }
    const captured = imageCache.capture(copy);
    const { screens } = await fetchLoadingScreens();
    if (!Array.isArray(screens) || screens.includes(name)) throw new Error();
    // Publish the manifest only after every asset has been copied.
    for await (const { name: asset, blob } of projectFiles(source, copy, captured)) {
      const result = await uploadLoadingScreenAsset(name, asset, blob, "create");
      if (result.ok !== true) throw new Error();
    }
    const saved = await saveLoadingScreen(name, JSON.stringify(copy), true);
    if (saved.ok !== true) throw new Error();
    if (lifecycle.signal.aborted) return;
    emit("project-changed");
    await refreshSavedFaces();
    if (!current()) return;
    // The device already has the copy. Do not trade newer local edits for
    // an older snapshot, including new pixels under an unchanged filename.
    if (projectJson() === before && imageCache.matches(draft, captured)) {
      project.value = copy;
      selectedFace.value = name;
      imageCache.clear();
      resetHistory();
      rememberProject(name);
    }
    status.value = t("faceEditorLoadingDuplicated");
  } catch {
    if (current()) status.value = t("faceEditorLoadingDuplicateFailed");
  }
}
async function previewProject() {
  try { await previewLoadingScreen(selectedFace.value); status.value = t("loadingPreviewStarted"); } catch { status.value = t("faceEditorLoadingPreviewUnavailable"); }
}
async function importJson() {
  const request = ++openGeneration;
  const draft = project.value;
  const current = () => !lifecycle.signal.aborted && request === openGeneration && draft === project.value;
  try {
    const parsed = JSON.parse(await navigator.clipboard.readText());
    if (!current()) return;
    const error = projectError(parsed, isLoading.value);
    if (error) { status.value = error; return; }
    for (const layer of parsed.objects)
      if (layer.type === "image") layer.template ||= layer.source || "";
    imageCache.reconcile(parsed);
    project.value = parsed;
    selected.value = parsed.objects.length ? 0 : -1;
    status.value = t("faceEditorJsonImported");
    render();
  } catch {
    if (current()) status.value = t("faceEditorClipboardInvalid");
  }
}
const lifecycle = new AbortController();
let timer = 0;
let previewResizeObserver = null;
function updatePreviewScale() {
  const availableWidth = window.innerWidth <= 900
    ? Math.max(W, window.innerWidth - 32)
    : Math.max(W, window.innerWidth - 160 - 280 - 64);
  const availableHeight = Math.max(H, window.innerHeight - 210);
  previewScale.value = Math.max(1, Math.min(4, Math.floor(Math.min(availableWidth / W, availableHeight / H))));
}
function nudge(event) {
  const active = document.activeElement;
  if (event.defaultPrevented || active?.isContentEditable ||
      /^(INPUT|TEXTAREA|SELECT)$/.test(active?.tagName || "")) return;
  if ((event.ctrlKey || event.metaKey) && !event.altKey && /^[zy]$/i.test(event.key)) {
    event.preventDefault();
    if (event.shiftKey || event.key.toLowerCase() === "y") redo();
    else undo();
    return;
  }
  if (!object.value) return;
  const amount = event.shiftKey ? 10 : 1;
  const moves = { ArrowLeft: [-amount, 0], ArrowRight: [amount, 0], ArrowUp: [0, -amount], ArrowDown: [0, amount] };
  const move = moves[event.key];
  if (!move) return;
  event.preventDefault();
  object.value.x = Number(object.value.x) + move[0];
  object.value.y = Number(object.value.y) + move[1];
  render();
}
function toggleMenu(menu) { openMenu.value = openMenu.value === menu ? null : menu; }
function closeMenus() { openMenu.value = null; }
function runMenuCommand(command) { closeMenus(); return command(); }
function closeMenuOnOutsideClick(event) { if (!menuBar.value?.contains(event.target)) closeMenus(); }
function closeMenuOnEscape(event) { if (event.key === "Escape" && openMenu.value) { event.preventDefault(); closeMenus(); } }
onMounted(async () => {
  const initialDraft = projectJson();
  render();
  updatePreviewScale();
  window.addEventListener("resize", updatePreviewScale);
  previewResizeObserver = new ResizeObserver(updatePreviewScale);
  if (preview.value) previewResizeObserver.observe(preview.value);
  const [fontResult, state] = await Promise.all([fetchClockFaceFonts(), fetchState().catch(() => ({}))]);
  if (lifecycle.signal.aborted) return;
  lvglFonts.value = fontResult.fonts || [];
  sounds.value = state.sounds || [];
  freeStorage.value = Number(state.storage?.free ?? Infinity);
  language.value = Number(state.appearance?.language) || 0;
  previewLanguage.value = languageCodes[language.value] || "en";
  previewHourFormat.value = Number(state.appearance?.hourFormat) === 1 ? 1 : 0;
  values.show_time_seconds = Boolean(state.appearance?.showSeconds);
  await refreshSavedFaces();
  if (lifecycle.signal.aborted) return;
  let lastFace = "";
  try { lastFace = localStorage.getItem(lastProjectKey.value); } catch { /* private browsing */ }
  const preferred = [lastFace, isLoading.value ? "" : "compact_digital"].find(id => savedFaces.value.includes(id));
  if (savedFaces.value.length && !openGeneration && initialDraft === projectJson())
    await openFromMaclock(preferred || savedFaces.value[0]);
  if (lifecycle.signal.aborted) return;
  window.addEventListener("keydown", nudge);
  timer = window.setInterval(() => {
    const second = Math.floor(Date.now() / 1000);
    if (!animated.value && second === tick.value) return;
    if (!drag.value) frameTime = performance.now() - motionStart;
    tick.value = second;
    render();
  }, 100);
});
onMounted(() => { window.addEventListener("pointerdown", closeMenuOnOutsideClick); window.addEventListener("keydown", closeMenuOnEscape, true); });
onBeforeUnmount(() => { lifecycle.abort(); imageCache.clear(); window.clearInterval(timer); window.removeEventListener("keydown", nudge); window.removeEventListener("keydown", closeMenuOnEscape, true); window.removeEventListener("pointerdown", closeMenuOnOutsideClick); window.removeEventListener("resize", updatePreviewScale); previewResizeObserver?.disconnect(); });
watch(project, () => nextTick(render), { deep: true });
watch([previewHourFormat, previewLanguage], () => nextTick(render));
</script>

<template>
  <section class="face-editor">
    <Teleport to="#face-editor-menu-host">
    <nav ref="menuBar" class="face-editor__menu-bar" :aria-label="t('faceEditorMenus')">
      <div class="face-editor__menu"><button type="button" aria-haspopup="menu" :aria-expanded="openMenu === 'file'" @click="toggleMenu('file')">{{ t('file') }}</button><div v-if="openMenu === 'file'" class="face-editor__menu-popover" role="menu"><button type="button" role="menuitem" @click="runMenuCommand(newProject)">{{ t('faceEditorNew') }}</button><button type="button" role="menuitem" @click="runMenuCommand(() => saveToMaclock())">{{ t('save') }}</button><button type="button" role="menuitem" @click="runMenuCommand(saveAsToMaclock)">{{ t('faceEditorSaveAs') }}</button><template v-if="isLoading"><button type="button" role="menuitem" :disabled="!selectedFace" @click="runMenuCommand(previewProject)">{{ t('previewLoadingScreen') }}</button><button type="button" role="menuitem" :disabled="!selectedFace" @click="runMenuCommand(duplicateLoadingProject)">{{ t('faceEditorDuplicate') }}...</button><button type="button" role="menuitem" :disabled="!selectedFace" @click="runMenuCommand(renameLoadingProject)">{{ t('rename') }}...</button><button type="button" role="menuitem" :disabled="!selectedFace || project.protected" @click="runMenuCommand(deleteLoadingProject)">{{ t('delete') }}</button></template><hr>
        <button type="button" role="menuitem" :disabled="!selectedFace || cleaning || project.protected" @click="runMenuCommand(cleanUnusedImages)">{{ t('unusedImages') }}</button>
        <button type="button" role="menuitem" @click="runMenuCommand(() => archiveUpload?.click())">{{ t('faceEditorImportArchive') }}</button><button type="button" role="menuitem" @click="runMenuCommand(exportArchive)">{{ t('faceEditorExportArchive') }}</button><button type="button" role="menuitem" @click="runMenuCommand(importJson)">{{ t('faceEditorImportJson') }}</button><button type="button" role="menuitem" @click="runMenuCommand(exportJson)">{{ t('faceEditorExportJson') }}</button></div></div>
      <div class="face-editor__menu"><button type="button" aria-haspopup="menu" :aria-expanded="openMenu === 'edit'" @click="toggleMenu('edit')">{{ t('edit') }}</button><div v-if="openMenu === 'edit'" class="face-editor__menu-popover" role="menu">
        <button type="button" role="menuitem" :disabled="!canUndo" @click="runMenuCommand(undo)">{{ t('editorUndo') }} ⌘Z</button>
        <button type="button" role="menuitem" :disabled="!canRedo" @click="runMenuCommand(redo)">{{ t('editorRedo') }} ⇧⌘Z</button>
        <button v-if="!isLoading" type="button" role="menuitem" @click="runMenuCommand(() => upload?.click())">{{ t('editorGifImport') }}</button>
        <hr><label class="face-editor__menu-label">{{ t('faceEditorNewObject') }}<select v-model="newObjectType"><option v-for="type in objectTypes" :key="type" :value="type">{{ objectTypeLabel(type) }}</option></select></label><button type="button" role="menuitem" @click="runMenuCommand(addSelectedObject)">{{ t('faceEditorAddObject') }}</button><hr><button type="button" role="menuitem" @click="runMenuCommand(() => moveObject(-1))" :disabled="!object || selected === 0">{{ t('faceEditorBringBack') }}</button><button type="button" role="menuitem" @click="runMenuCommand(() => moveObject(1))" :disabled="!object || selected === project.objects.length - 1">{{ t('faceEditorBringForward') }}</button><button type="button" role="menuitem" @click="runMenuCommand(() => toggleObjectFlag('locked'))" :disabled="!object">{{ object?.editor?.locked ? t('faceEditorUnlock') : t('faceEditorLock') }}</button><button type="button" role="menuitem" @click="runMenuCommand(() => toggleObjectFlag('hidden'))" :disabled="!object">{{ object?.editor?.hidden ? t('faceEditorShow') : t('faceEditorHide') }}</button><button type="button" role="menuitem" @click="runMenuCommand(duplicateObject)" :disabled="!object">{{ t('faceEditorDuplicate') }}</button><button type="button" role="menuitem" @click="runMenuCommand(removeObject)" :disabled="!object">{{ t('delete') }}</button></div></div>
      <div class="face-editor__menu"><button type="button" aria-haspopup="menu" :aria-expanded="openMenu === 'object'" @click="toggleMenu('object')">{{ t('faceEditorObject') }}</button><div v-if="openMenu === 'object'" class="face-editor__menu-popover face-editor__object-list" role="menu"><button v-for="(item, index) in project.objects" :key="item.id" type="button" role="menuitem" :class="{ selected: selected === index }" @click="runMenuCommand(() => { selected = index; render(); })">{{ item.id }} <small>{{ objectTypeLabel(item.type) }}</small></button><span v-if="!project.objects.length" class="face-editor__menu-empty">{{ t('faceEditorNoObjects') }}</span></div></div>
      <div class="face-editor__menu"><button type="button" aria-haspopup="menu" :aria-expanded="openMenu === 'view'" @click="toggleMenu('view')">{{ t('view') }}</button><div v-if="openMenu === 'view'" class="face-editor__menu-popover" role="menu"><fieldset class="face-editor__availability"><legend>{{ t('faceEditorPreviewAvailability') }}</legend><label v-for="key in availabilityValues" :key="key"><input v-model="values[key]" type="checkbox" @change="render"> {{ valueLabel(key) }}</label><template v-if="isLoading"><strong>{{ t('faceEditorI2cModules') }}</strong><label v-for="(available, address) in values.i2c" :key="address"><input v-model="values.i2c[address]" type="checkbox" @change="render"> {{ address }}</label></template><label><input v-model="values.floppy_inserted" type="checkbox" @change="render"> {{ valueLabel('floppy_inserted') }}</label><label>{{ t('faceEditorWeather') }} <select :value="values.weather_asset" @change="setPreviewWeather($event.target.value)"><option value="sunny">{{ t('faceEditorWeather_sunny') }}</option><option value="cloudy">{{ t('faceEditorWeather_cloudy') }}</option><option value="rainy">{{ t('faceEditorWeather_rainy') }}</option></select></label>
          <label v-if="!isLoading">{{ t('hourFormat') }}
            <select v-model.number="previewHourFormat">
              <option :value="0">{{ t('hour24') }}</option>
              <option :value="1">{{ t('hour12') }}</option>
            </select>
          </label>
          <label>{{ t('language') }} <select v-model="previewLanguage"><option value="en">English</option><option value="fr">Français</option><option value="es">Español</option><option value="de">Deutsch</option><option value="it">Italiano</option></select></label></fieldset></div></div>
      <div class="face-editor__menu"><button type="button" aria-haspopup="menu" :aria-expanded="openMenu === 'face'" @click="toggleMenu('face')">{{ projectLabel }}</button><div v-if="openMenu === 'face'" class="face-editor__menu-popover" role="menu"><button v-for="face in savedFaceOptions" :key="face.id" type="button" role="menuitem" :class="{ selected: selectedFace === face.id }" @click="runMenuCommand(() => openAndUseFace(face))">{{ face.name }}</button><span v-if="!savedFaceOptions.length" class="face-editor__menu-empty">{{ t('faceEditorNoSaved', { project: projectLabel }) }}</span></div></div>
      <span class="face-editor__status" role="status">{{ status }}</span>
    </nav>
    </Teleport>
    <input ref="upload" class="visually-hidden" type="file" :accept="isLoading ? 'image/png,image/jpeg,image/svg+xml' : 'image/png,image/jpeg,image/svg+xml,image/gif'" @change="addImage"><input ref="archiveUpload" class="visually-hidden" type="file" accept="application/zip,.zip" @change="importArchive">
    <div class="face-editor__layout">
      <div ref="preview" class="face-editor__preview"><canvas ref="canvas" class="face-editor__main-canvas" width="304" height="224" :style="{ width: `${W * previewScale}px` }" @pointerdown="beginDrag" @pointermove="moveDrag" @pointerup="endDrag" @pointercancel="endDrag" /></div>
      <aside class="face-editor__properties">
        <details><summary>{{ projectLabel }}</summary><div class="face-editor__section"><p v-if="isLoading" class="face-editor__hint">{{ t('faceEditorBootRenderingHelp') }}</p><label>{{ t('faceEditorName') }} <input v-model="project.name"></label><label>{{ t('faceEditorId') }} <input :value="selectedFace" readonly></label><label>{{ t('faceEditorBackground') }} <input v-model="project.background"></label><label v-if="isLoading">{{ t('sound') }} <select v-model="project.sound"><option value="">{{ t('faceEditorNone') }}</option><option v-for="sound in sounds" :key="sound.path" :value="sound.path">{{ sound.name }}</option></select></label><label v-if="isLoading">{{ t('faceEditorSoundVolume') }} <input v-model.number="project.sound_volume" type="number" min="10" max="100"></label><label>{{ t('faceEditorRandomEvery') }} <input v-model.number="project.random_interval_seconds" type="number" min="1"></label></div></details>
        <details><summary>{{ t('faceEditorTranslations') }}</summary><div class="face-editor__section"><p class="face-editor__hint">{{ t('faceEditorTranslationsHelp') }}</p><div v-for="([key, entry]) in translationEntries" :key="key" class="face-editor__translation"><strong>{{ key }}</strong><button type="button" :title="t('faceEditorRemoveTranslation')" @click="removeTranslation(key)">−</button><label>EN <input v-model="entry.en"></label><label>FR <input v-model="entry.fr"></label><label>ES <input v-model="entry.es"></label><label>DE <input v-model="entry.de"></label><label>IT <input v-model="entry.it"></label></div><button type="button" @click="addTranslation">{{ t('faceEditorAddTranslation') }}</button></div></details>
        <FaceShop v-if="!isLoading" :t="t" :existing="savedFaces" @installed="refreshSavedFaces"
          @preview="shopPreview = $event; render()" @design="adoptDesign" />
        <GeneratorTool v-if="!isLoading" :t="t" @design="adoptDesign" />
        <details v-if="!isLoading">
          <summary>{{ t('editorWidgets') }}</summary>
          <div class="face-editor__section">
            <select v-model="widget.kind" :aria-label="t('editorWidgets')">
              <option v-for="(_, key) in widgetTemplates" :key="key" :value="key">{{ valueLabel(key) }}</option>
            </select>
            <div class="face-editor__widget-options">
              <label>{{ t('faceEditorFontSize') }}
                <select v-model="widget.size"><option v-for="size in [8, 24, 32, 48]" :key="size" :value="size">{{ size }}</option></select>
              </label>
              <label>{{ t('faceEditorStroke') }}<input v-model="widget.color" type="color"></label>
            </div>
            <select v-model="widget.align" :aria-label="t('faceEditorAlignment')">
              <option v-for="align in alignments" :key="align" :value="align">{{ alignmentLabel(align) }}</option>
            </select>
            <button type="button" @click="addWidget">{{ t('faceEditorAddObject') }}</button>
          </div>
        </details>
        <LetteringTool :t="t" @insert="addLettering" />
        <details v-if="!isLoading">
          <summary>{{ local(['Tap action', 'Action au toucher', 'Acción al tocar', 'Tippaktion', 'Azione al tocco']) }}</summary>
          <div class="face-editor__section">
            <label v-if="object">{{ object.id }}
              <select :value="object.tap_action || ''" @change="setTapAction(object, $event.target.value)">
                <option value="">{{ t('faceEditorNone') }}</option>
                <option v-for="(labels, action) in tapActions" :key="action" :value="action">{{ local(labels) }}</option>
              </select>
            </label>
            <button type="button" @click="addTapZone">{{ local(['Add invisible zone', 'Ajouter une zone invisible', 'Añadir zona invisible', 'Unsichtbaren Bereich hinzufügen', 'Aggiungi zona invisibile']) }}</button>
            <p class="face-editor__hint">{{ local([
              'The blue area is only a preview. Where actions overlap, the top layer wins.',
              'La zone bleue sert à la prévisualisation. En cas de chevauchement, le calque supérieur est prioritaire.',
              'El área azul solo aparece en la vista previa. Si se superponen acciones, se usa la capa superior.',
              'Der blaue Bereich ist nur eine Vorschau. Bei überlappenden Aktionen gilt die oberste Ebene.',
              'L’area blu appare solo in anteprima. Se le azioni si sovrappongono, prevale il livello superiore.'
            ]) }}</p>
          </div>
        </details>
        <template v-if="object">
            <details><summary>{{ t('faceEditorObject') }} · {{ object.id }}</summary><div class="face-editor__section"><label>{{ t('faceEditorId') }} <input v-model="object.id"></label><label>{{ t('faceEditorType') }} <select v-model="object.type"><option v-for="type in objectTypes" :key="type">{{ objectTypeLabel(type) }}</option></select></label><label>{{ t('faceEditorX') }} <input v-model.number="object.x" type="number"></label><label>{{ t('faceEditorY') }} <input v-model.number="object.y" type="number"></label><label>{{ t('faceEditorWidth') }} <input v-model.number="object.width" :readonly="!!object.sprite" type="number" @change="resizeImage('width')"></label><label>{{ t('faceEditorHeight') }} <input v-model.number="object.height" :readonly="!!object.sprite" type="number" @change="resizeImage('height')"></label><template v-if="typeof object.id === 'string' && object.id.startsWith('module')"><p class="face-editor__hint">{{ t('faceEditorNextModuleHelp') }}</p><label>{{ t('faceEditorNextModuleX') }} <input v-model.number="object.next_module_x" type="number"></label><label>{{ t('faceEditorNextModuleY') }} <input v-model.number="object.next_module_y" type="number"></label></template><label v-if="object.type === 'line'">{{ t('faceEditorAngle') }} <input v-model="object.angle" placeholder="{hour}" @input="render"></label><label v-if="object.type === 'line'">{{ t('faceEditorMax') }} <input v-model.number="object.max" type="number" min="1" @input="render"></label><label v-if="object.type === 'colon'"><input v-model="object.blink" type="checkbox"> {{ t('faceEditorBlink') }}</label></div></details>
            <details><summary>{{ t('faceEditorAppearance') }}</summary><div class="face-editor__section"><label>{{ t('faceEditorStroke') }} <input v-model="object.stroke" placeholder="#000000"></label><label>{{ t('faceEditorFill') }} <select v-model="object.fill"><option value="transparent">{{ t('faceEditorTransparent') }}</option><option value="#ffffff">{{ t('faceEditorWhite') }}</option><option value="#000000">{{ t('faceEditorBlack') }}</option></select></label><label>{{ t('faceEditorStrokeWidth') }} <input v-model.number="object.stroke_width" type="number" min="0"></label><label v-if="!['line', 'text', 'image', 'colon'].includes(object.type)">{{ t('faceEditorBorderRadius') }} <input v-model.number="object.border_radius" type="number" min="0"></label></div></details>
          <details v-if="!isLoading">
            <summary>{{ t('editorAnimation') }}</summary>
            <div class="face-editor__section">
              <select :value="object.animation?.effect || ''" :aria-label="t('editorAnimation')" @change="setMotion($event.target.value)">
                <option value="">{{ t('editorStill') }}</option>
                <option value="slide">{{ t('editorSlide') }}</option>
                <option value="float">{{ t('editorFloat') }}</option>
                <option value="bounce">{{ t('editorBounce') }}</option>
              </select>
              <template v-if="object.animation">
                <label>{{ t('editorDistance') }} · {{ object.animation.distance }} px
                  <input type="range" min="-100" max="100" :value="object.animation.distance"
                    @input="object.animation.distance = Number($event.target.value) || 1">
                </label>
                <label>{{ t('editorPeriod') }} · {{ object.animation.period_ms / 1000 }} s
                  <input v-model.number="object.animation.period_ms" type="range" min="800" max="30000" step="100">
                </label>
              </template>
            </div>
          </details>
          <details><summary>{{ t('faceEditorVisibleWhen') }}</summary><div class="face-editor__section"><p class="face-editor__hint">{{ t('faceEditorVisibleWhenHelp') }}</p><div v-for="(rule, index) in visibleRules" :key="index" class="face-editor__rule"><select :value="rule.key" @change="updateVisibleRule(index, 'key', $event.target.value)"><option v-for="placeholder in visiblePlaceholders" :key="placeholder" :value="placeholder">{{ valueLabel(placeholder) }}</option></select><select :value="rule.operator" @change="updateVisibleRule(index, 'operator', $event.target.value)"><option value="==">{{ t('faceEditorIs') }}</option><option value="!=">{{ t('faceEditorIsNot') }}</option></select><select v-if="typeof values[rule.key] === 'boolean'" :value="rule.value" @change="updateVisibleRule(index, 'value', $event.target.value)"><option value="true">{{ t('faceEditorAvailable') }}</option><option value="false">{{ t('faceEditorUnavailable') }}</option></select><input v-else :value="rule.value" @input="updateVisibleRule(index, 'value', $event.target.value)" :placeholder="String(values[rule.key] ?? '')"><button type="button" :title="t('faceEditorRemoveCondition')" @click="removeVisibleRule(index)">−</button></div><button type="button" @click="addVisibleRule">{{ t('faceEditorAddCondition') }}</button></div></details>
          <details v-if="['text', 'flip', 'odometer'].includes(object.type)"><summary>{{ t('faceEditorText') }}</summary><div class="face-editor__section"><label>{{ t('faceEditorTemplate') }} <input v-model="object.template" placeholder="{time_min}"></label><div class="face-editor__placeholder"><select v-model="selectedPlaceholder"><option v-for="placeholder in placeholderOptions" :key="placeholder.key" :value="placeholder.key">{{ placeholder.label }}</option></select><button type="button" @click="insertPlaceholder">{{ t('faceEditorInsert') }}</button></div><label>{{ t('faceEditorPixelFont') }} <select v-model="object.font_family" @change="selectFont"><option v-for="font in lvglFonts" :key="font.id" :value="font.id">{{ font.id }} · {{ font.size }} px{{ font.digitsOnly ? ` · ${t('faceEditorDigits')}` : '' }}</option></select></label><label>{{ t('faceEditorFontSize') }} <input v-model.number="object.font_size" type="number" min="1" @change="render"></label><label>{{ t('faceEditorAlignment') }} <select v-model="object.align"><option v-for="alignment in alignments" :key="alignment">{{ alignmentLabel(alignment) }}</option></select></label><label v-if="object.type === 'text'">{{ t('faceEditorRandomText') }} <textarea v-model="randomLines" rows="5" spellcheck="false"></textarea></label></div></details>
          <template v-if="object.type === 'image'">
            <details><summary>{{ t('faceEditorImage') }}</summary><div class="face-editor__section"><label>{{ t('faceEditorPngTemplate') }} <input v-model="object.template" :placeholder="object.source || 'image.png'"></label><div class="face-editor__placeholder"><select v-model="selectedPlaceholder"><option v-for="placeholder in placeholderOptions" :key="placeholder.key" :value="placeholder.key">{{ placeholder.label }}</option></select><button type="button" @click="insertImagePlaceholder">{{ t('faceEditorInsert') }}</button></div><label>{{ t('faceEditorAssetFilename') }} <input v-model="object.assetName"></label><label><input v-model="object.keep_ratio" type="checkbox"> {{ t('faceEditorKeepImageRatio') }}</label></div></details>
          </template>
          <details><summary>{{ t('faceEditorAdvancedJson') }}</summary><div class="face-editor__section"><label>{{ t('faceEditorAdvancedObjectJson') }} <textarea v-model="objectText" rows="8" spellcheck="false"></textarea></label></div></details>
        </template>
      </aside>
    </div>
  </section>
</template>

<style scoped>
.face-editor__properties :deep(.face-editor__section) { display:grid; gap:7px; padding:7px; border-top:1px solid; }
.face-editor__properties :deep(.face-editor__hint) { margin:0; font-size:.9em; }
.face-editor__properties :deep(label) { display:grid; gap:2px; min-width:0; }
.face-editor__properties :deep(button) { font:inherit; cursor:pointer; }
.face-editor { width: 100%; font-family: monospace; }
.face-editor__layout { display: grid; grid-template-columns: max-content minmax(280px, 1fr); gap: 16px; align-items: start; }
.face-editor aside { display: grid; gap: 6px; }
.face-editor button, .face-editor input, .face-editor textarea { border: 1px solid #000; border-radius: 0; background: #fff; color: #000; font: inherit; }
.face-editor button { padding: 4px 6px; text-align: left; cursor: pointer; }.face-editor button:disabled { color: #777; cursor: default; }.face-editor__layer.selected { color: #fff; background: #000; }.face-editor__layer small { float: right; }
.face-editor__actions, .face-editor__layer-controls { display: grid; gap: 4px; margin: 8px 0; }.face-editor__preview { overflow: auto; padding: 0; border: 2px solid #000; background: #fff; width: fit-content; }.face-editor canvas { display: block; height: auto; flex: none; background: #fff; image-rendering: pixelated; image-rendering: crisp-edges; touch-action: none; }
.face-editor__properties label { display: grid; gap: 2px; }.face-editor textarea { width: 100%; resize: vertical; }.face-editor__menu-bar { position: relative; display: flex; flex-wrap: wrap; gap: 0; align-items: center; min-height: 0; margin: 0; border: 0; background: transparent; }.face-editor__menu { position: relative; }.face-editor__menu > button { border-width: 0 1px 0 0; padding: 6px 10px; }.face-editor__menu > button[aria-expanded="true"] { color: #fff; background: #000; }.face-editor__menu-popover { position: absolute; z-index: 2; top: 100%; left: -1px; display: grid; min-width: 190px; max-width: min(320px, calc(100vw - 24px)); gap: 4px; padding: 6px; border: 1px solid #000; background: #fff; box-shadow: 3px 3px 0 #000; }.face-editor__menu-popover button { width: 100%; }.face-editor__object-list { max-height: min(420px, calc(100vh - 48px)); overflow-y: auto; }.face-editor__object-list small { float: right; }.face-editor__object-list .selected { color: #fff; background: #000; }.face-editor__menu-popover hr { width: 100%; margin: 2px 0; border: 0; border-top: 1px solid #000; }.face-editor__menu-label { display: grid; gap: 3px; font-weight: bold; }.face-editor__menu-label select { min-width: 0; }.face-editor__status { align-self: center; min-width: 0; padding: 4px 8px; font-size: 0.9em; overflow-wrap: anywhere; }
.face-editor details { border: 1px solid #000; background: #fff; }.face-editor summary { padding: 5px 7px; cursor: pointer; font-weight: bold; }.face-editor__section { display: grid; gap: 6px; padding: 7px; border-top: 1px solid #000; }.face-editor__availability { display: grid; gap: 4px; margin: 0; padding: 7px; border: 0; }.face-editor__availability label { display: block; }.face-editor__availability input { margin: 0 4px 0 0; }
.face-editor__widget-options { display:grid; grid-template-columns:1fr 1fr; gap:8px; }
.face-editor__placeholder { display: grid; grid-template-columns: minmax(0, 1fr) auto; gap: 4px; }.face-editor__placeholder button { text-align: center; }
.face-editor__hint { margin: 0; font-size: 0.9em; }.face-editor__rule { display: grid; grid-template-columns: minmax(0, 1fr) auto minmax(0, 1fr) auto; gap: 4px; align-items: center; }
.face-editor__translation { display: grid; grid-template-columns: 1fr auto; gap: 5px; padding: 6px; border: 1px solid #000; }.face-editor__translation label { grid-column: span 2; grid-template-columns: max-content minmax(0, 1fr); align-items: center; }.face-editor__translation input { min-width: 0; width: 100%; }
@media (max-width: 900px) {
  .face-editor__layout { grid-template-columns: minmax(0, 1fr); }
  .face-editor__preview { order: -1; max-width: 100%; }
  .face-editor canvas { max-width: 100%; }
  .face-editor aside { min-width: 0; overflow-wrap: anywhere; }
}
@media (max-width: 480px) { .face-editor__menu-bar { margin-bottom: 12px; }.face-editor__menu > button { padding: 6px 8px; }.face-editor__menu-popover { position: fixed; top: 44px; left: 12px; right: 12px; max-width: none; }.face-editor__status { width: 100%; border-top: 1px solid #000; } }
</style>
