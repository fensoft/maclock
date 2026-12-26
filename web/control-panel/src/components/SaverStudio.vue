<script setup>
import { computed, onBeforeUnmount, onMounted, ref, watch } from "vue";
import MacButton from "./MacButton.vue";
import { layerPosition, limitText, maxLayers } from "../saverStudio.js";

const props = defineProps({ t: Function, scene: Object, hourFormat: Number, busy: String });
defineEmits(["launch"]);
const kinds = computed(() => [
  props.t("studioTime"), props.t("faceEditorType_text"),
  props.t("faceEditorType_circle"), props.t("studioSquare"),
]);
const motions = computed(() => [
  props.t("studioStill"), props.t("studioBounce"), props.t("studioHorizontal"), props.t("studioVertical"),
]);
const index = ref(0);
const selected = computed(() => props.scene.layers[index.value] || props.scene.layers[0]);
const canvas = ref(null);
const playing = ref(true);
let animation, start = 0, last = 0;

function add() {
  const layers = props.scene.layers;
  if (layers.length >= maxLayers) return;
  layers.push({ kind: 1, motion: 2, x: 15, y: 30, speed: 20, size: 0, color: "#ffffff", text: "Maclock" });
  index.value = layers.length - 1;
}

function remove() {
  const layers = props.scene.layers;
  if (layers.length <= 1) return;
  layers.splice(index.value, 1);
  index.value = Math.min(index.value, layers.length - 1);
}

function move(delta) {
  const layers = [...props.scene.layers];
  const destination = index.value + delta;
  layers.splice(destination, 0, layers.splice(index.value, 1)[0]);
  props.scene.layers = layers;
  index.value = destination;
}

function editText(event) {
  event.target.value = limitText(event.target.value);
  selected.value.text = event.target.value;
}

function changeKind(event) {
  const layer = selected.value;
  layer.kind = Number(event.target.value);
  if (layer.kind === 1 && !layer.text) layer.text = "Maclock";
}

function draw(elapsed) {
  const ctx = canvas.value?.getContext("2d");
  if (!ctx) return;
  ctx.fillStyle = props.scene.background;
  ctx.fillRect(0, 0, 304, 224);
  const now = new Date();
  const hour = props.hourFormat === 1 ? now.getHours() % 12 || 12 : now.getHours();
  const time = [hour, now.getMinutes()].map(n => String(n).padStart(2, "0")).join(":");
  for (const layer of props.scene.layers) {
    ctx.fillStyle = layer.color;
    if (layer.kind < 2) {
      const size = [24, 32, 48][layer.size];
      ctx.font = 'bold ' + size + 'px Chicago, Geneva, sans-serif';
      ctx.textBaseline = "middle";
      ctx.textAlign = "center";
      const lines = [""];
      for (const char of layer.kind === 0 ? time : layer.text) {
        const n = lines.length - 1;
        if (ctx.measureText(lines[n] + char).width > 304) lines.push(char);
        else lines[n] += char;
      }
      const width = Math.ceil(Math.max(...lines.map(line => ctx.measureText(line).width)));
      const [x, y] = layerPosition(layer, 304 - width, 224 - size * lines.length, elapsed);
      lines.forEach((line, i) => ctx.fillText(line, x + width / 2, y + size * (i + 0.5)));
    } else {
      const size = [18, 36, 64][layer.size];
      const [x, y] = layerPosition(layer, 304 - size, 224 - size, elapsed);
      if (layer.kind === 2) {
        ctx.beginPath();
        ctx.arc(x + size / 2, y + size / 2, size / 2, 0, Math.PI * 2);
        ctx.fill();
      } else ctx.fillRect(x, y, size, size);
    }
  }
}

function frame(now) {
  if (now - last >= 60) {
    draw(now - start);
    last = now;
  }
  animation = requestAnimationFrame(frame);
}

function restart() {
  cancelAnimationFrame(animation);
  start = performance.now();
  draw(0);
  if (playing.value) animation = requestAnimationFrame(frame);
}

watch(() => props.scene, () => {
  if (index.value >= props.scene.layers.length) index.value = 0;
  restart();
}, { deep: true });
watch(playing, restart);
onMounted(() => {
  playing.value = !window.matchMedia?.("(prefers-reduced-motion: reduce)")?.matches;
  restart();
});
onBeforeUnmount(() => cancelAnimationFrame(animation));
</script>

<template>
  <fieldset class="photo-manager studio">
    <legend>{{ t("studioEditor") }}</legend>
    <canvas ref="canvas" width="304" height="224" :aria-label="t('studioEditor')"></canvas>
    <div class="tools">
      <MacButton @click="playing = !playing">{{ playing ? t("studioStart") : t("studioPlay") }}</MacButton>
      <MacButton :disabled="!!busy" @click="$emit('launch')">{{ t("launchNow") }}</MacButton>
    </div>
    <div class="tools">
      <label>{{ t("faceEditorBackground") }} <input v-model="scene.background" type="color" /></label>
      <span>{{ t("studioLayers") }} · {{ scene.layers.length }}/{{ maxLayers }}</span>
    </div>
    <div class="tools">
      <button v-for="(layer, i) in scene.layers" :key="i" type="button" class="layer"
        :aria-pressed="index === i" @click="index = i">
        <span :style="{ backgroundColor: layer.color }"></span>{{ i + 1 }} · {{ kinds[layer.kind] }}
      </button>
    </div>
    <div class="tools">
      <MacButton :disabled="scene.layers.length >= maxLayers" @click="add">{{ t("faceEditorAddObject") }}</MacButton>
      <MacButton :disabled="scene.layers.length === 1" @click="remove">{{ t("remove") }}</MacButton>
      <MacButton :disabled="index === 0" @click="move(-1)">{{ t("studioBack") }}</MacButton>
      <MacButton :disabled="index === scene.layers.length - 1" @click="move(1)">{{ t("studioFront") }}</MacButton>
    </div>
    <div class="settings">
      <label class="field"><span>{{ t("faceEditorType") }}</span>
        <select :value="selected.kind" @change="changeKind">
          <option v-for="(name, i) in kinds" :key="i" :value="i">{{ name }}</option>
        </select>
      </label>
      <label class="field"><span>{{ t("studioMotion") }}</span>
        <select v-model.number="selected.motion">
          <option v-for="(name, i) in motions" :key="i" :value="i">{{ name }}</option>
        </select>
      </label>
      <label v-if="selected.kind === 1" class="field full"><span>{{ t("faceEditorType_text") }}</span>
        <input type="text" :value="selected.text" maxlength="48" @input="editText" />
      </label>
      <label class="field"><span>{{ t("studioColor") }}</span>
        <input type="color" v-model="selected.color" />
      </label>
      <label class="field"><span>{{ t("studioSize") }}</span>
        <select v-model.number="selected.size">
          <option v-for="(size, i) in (selected.kind < 2 ? [24, 32, 48] : [18, 36, 64])" :key="i" :value="i">{{ size }} px</option>
        </select>
      </label>
      <label class="field"><span>X · {{ selected.x }}%</span>
        <input type="range" min="0" max="100" v-model.number="selected.x" />
      </label>
      <label class="field"><span>Y · {{ selected.y }}%</span>
        <input type="range" min="0" max="100" v-model.number="selected.y" />
      </label>
      <label v-if="selected.motion" class="field full"><span>{{ t("studioSpeed") }} · {{ selected.speed }} px/s</span>
        <input type="range" min="1" max="100" v-model.number="selected.speed" />
      </label>
    </div>
    <p class="help-text">{{ t("studioHelp") }}</p>
  </fieldset>
</template>

<style scoped>
.studio { display: grid; gap: 12px; }
canvas { width: min(100%, 304px); height: auto; margin: auto; outline: 2px solid #000; }
.tools, .tools label, .layer { display: flex; flex-wrap: wrap; align-items: center; gap: 7px; }
.tools { justify-content: center; }
.layer { border: 1px solid #000; padding: 6px; background: white; cursor: pointer; }
.layer[aria-pressed="true"] { color: white; background: black; }
.layer span { width: 12px; height: 12px; border: 1px solid currentColor; }
.settings { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 12px; }
.full { grid-column: 1 / -1; }
input[type="color"] { height: 36px; width: 64px; border: 2px solid black; background: white; }
</style>
