<script setup>
import { computed, ref, watch, onMounted, onBeforeUnmount } from "vue";
const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const canvas = ref(null), enabled = ref(false), error = ref(""), ready = ref(false);
const zoom = ref(0); // Auto uses the largest whole multiple that fits.
const controls = computed(() => enabled.value && ready.value);
const wheelAngle = ref(0);
const wheelLabel = () => l("Wheel", "Molette", "Rueda", "Drehregler", "Rotella");
let drag, pendingSteps = 0, turning = false;
let lastWheel = -Infinity, wheelDelta = 0;
watch(controls, active => {
  if (!active) {
    pendingSteps = 0;
    lastWheel = -Infinity;
    drag = null;
  }
});
let controller, timer, tapped = false;
const locked = () => l("Enable Web access on Maclock first.", "Activez d’abord l’accès Web sur le Maclock.", "Activa el acceso web.", "Webzugriff aktivieren.", "Attiva l’accesso web.");
function stop() {
  clearTimeout(timer);
  controller?.abort();
  ready.value = enabled.value = false;
  canvas.value?.getContext("2d").clearRect(0,0,304,224);
}
async function refresh(signal) {
  try {
    const response = await fetch("/api/plus/mirror", {signal,cache:"no-store"});
    if (response.status === 403) throw new Error(locked());
    if (response.status === 200) {
      const bytes = new DataView(await response.arrayBuffer());
      if (signal.aborted) return;
      if (bytes.byteLength !== 304*224*2) throw new Error("RGB565");
      const ctx = canvas.value.getContext("2d");
      const frame = ctx.createImageData(304,224);
      for (let i=0; i<bytes.byteLength; i+=2) {
        const word = bytes.getUint16(i,true);
        const p = i*2;
        frame.data[p] = (word >> 11)*255/31;
        frame.data[p+1] = ((word >> 5) & 63)*255/63;
        frame.data[p+2] = (word & 31)*255/31;
        frame.data[p+3] = 255;
      }
      ctx.putImageData(frame,0,0);
      ready.value = true;
    } else if (response.status !== 202) throw new Error(response.statusText);
    if (!signal.aborted) timer = setTimeout(()=>refresh(signal), 500);
  } catch (e) { if (!signal.aborted) { error.value=e.message; stop(); } }
}
function connect() {
  stop();
  error.value = "";
  controller = new AbortController();
  refresh(controller.signal);
}
async function sendInput(endpoint, fields) {
  if (!controls.value) return false;
  const { signal } = controller;
  try {
    const r = await fetch("/api/plus/" + endpoint, { method: "POST",
      headers: { "X-Maclock-Remote": "1" }, signal, body: new URLSearchParams(fields) });
    if (signal.aborted) return false;
    if (r.status === 403) {
      error.value = locked();
      stop();
    } else if (r.status === 409) {
      error.value = l("Control unavailable on this screen.",
        "Commande indisponible sur cet écran.", "Control no disponible.",
        "Steuerung nicht verfügbar.", "Comando non disponibile.");
    } else error.value = r.ok ? "" : r.statusText;
    return r.ok;
  } catch (e) {
    if (!signal.aborted) error.value = e.message;
    return false;
  }
}
async function tap(event) {
  if (!controls.value || tapped) return;
  const box = canvas.value.getBoundingClientRect();
  // Centering in an odd-width window can leave the CSS origin on a half pixel.
  const scale = box.width / 304;
  const x = Math.floor((event.clientX - Math.round(box.left)) / scale);
  const y = Math.floor((event.clientY - Math.round(box.top)) / scale);
  if (x < 0 || y < 0 || x >= 304 || y >= 224) return;
  tapped = true;
  try { await sendInput("tap", { x, y }); }
  finally { tapped=false; }
}
function press(command) {
  return sendInput("control", { command });
}
async function turn(steps) {
  if (!controls.value) return;
  // Serialize detents so a drag cannot flood the device with parallel requests.
  pendingSteps = Math.max(-12, Math.min(12, pendingSteps + steps));
  if (turning) return;
  turning = true;
  try {
    while (controls.value && pendingSteps) {
      const direction = Math.sign(pendingSteps);
      pendingSteps -= direction;
      if (!await press(direction > 0 ? "right" : "left")) break;
      wheelAngle.value += direction * 24;
    }
  } finally {
    pendingSteps = 0;
    turning = false;
  }
}
function wheel(event) {
  if (!controls.value || event.ctrlKey || !event.deltaY) return;
  event.preventDefault();
  // Trackpads emit many small pixel deltas for a single gesture.
  if (event.deltaMode === 0) {
    const first = event.timeStamp - lastWheel > 180;
    lastWheel = event.timeStamp;
    wheelDelta += event.deltaY;
    if (!first && Math.abs(wheelDelta) < 24) return;
    wheelDelta = 0;
  }
  turn(-Math.sign(event.deltaY));
}
function startDrag(event) {
  if (!controls.value || !event.isPrimary || event.button !== 0) return;
  event.currentTarget.setPointerCapture(event.pointerId);
  drag = { id: event.pointerId, x: event.clientX, y: event.clientY };
}
function moveDrag(event) {
  if (event.pointerId !== drag?.id) return;
  const dx = event.clientX - drag.x, dy = drag.y - event.clientY;
  const steps = Math.trunc((Math.abs(dx) > Math.abs(dy) ? dx : dy) / 12);
  if (!steps) return;
  drag.x = event.clientX;
  drag.y = event.clientY;
  turn(steps);
}
onMounted(connect);
onBeforeUnmount(stop);
</script>
<template>
  <div class="mirror" data-section="mirror">
    <div class="mirror-tools">
      <div class="zoom" role="group" aria-label="Zoom">
        <button v-for="size in [0, 1, 2, 3]" :key="size" type="button"
                :aria-pressed="zoom === size" @click="zoom = size">
          {{ size ? size + "×" : "Auto" }}
        </button>
      </div>
      <label class="switch-label">
        <input type="checkbox" v-model="enabled" :disabled="!ready">
        {{ l("Enable controls","Activer les commandes","Activar controles","Steuerung aktivieren","Attiva comandi") }}
      </label>
    </div>
    <button class="hardware-key touch-key" type="button" data-control="touch"
            :disabled="!controls" @click="press('touch')">Touch</button>
    <div class="mirror-viewport">
      <canvas ref="canvas" width="304" height="224" :class="{ interactive: enabled }"
              :style="zoom ? { width: 304 * zoom + 'px' } : null" @click="tap"></canvas>
    </div>
    <div class="hardware-row">
      <button class="hardware-key" type="button" data-control="alarm"
              :disabled="!controls" @click="press('alarm')">Alarm</button>
      <div class="mirror-wheel" :class="{ active: controls }" role="group"
           :aria-label="wheelLabel()" @wheel="wheel">
        <button class="hardware-key" type="button" data-control="left" :aria-label="wheelLabel() + ' −'"
                :disabled="!controls" @click="turn(-1)">−</button>
        <span class="dial" aria-hidden="true" :style="{ '--angle': wheelAngle + 'deg' }"
              @pointerdown="startDrag" @pointermove="moveDrag" @lostpointercapture="drag = null"></span>
        <button class="hardware-key" type="button" data-control="right" :aria-label="wheelLabel() + ' +'"
                :disabled="!controls" @click="turn(1)">+</button>
      </div>
      <button class="hardware-key" type="button" data-control="clock"
              :disabled="!controls" @click="press('clock')">Clock</button>
    </div>
    <output v-if="error">{{ error }}</output>
    <button v-if="error" class="mac-button" type="button" @click="connect">{{ l("Retry","Réessayer","Reintentar","Erneut","Riprova") }}</button>
  </div>
</template>

<style scoped>
.mirror {
  display: grid;
  grid-template-columns: minmax(0, 1fr);
  justify-items: center;
  gap: 12px;
  overflow-wrap: anywhere;
}
.mirror-tools {
  display: flex;
  align-items: center;
  justify-content: center;
  flex-wrap: wrap;
  gap: 12px 24px;
}
.zoom {
  display: flex;
  border: 2px solid;
  border-radius: 5px;
}
.zoom button {
  min-width: 46px;
  min-height: 34px;
  padding: 2px 10px;
  border: none;
  background: white;
}
.zoom button + button { border-left: 1px solid black; }
.zoom button[aria-pressed="true"] { color: white; background: black; }
.hardware-row, .mirror-wheel {
  display: flex;
  justify-content: center;
  align-items: center;
  gap: clamp(5px, 2vw, 18px);
}
.hardware-key {
  min-width: 62px;
  min-height: 38px;
  padding: 3px 8px;
  font-weight: bold;
  border: 2px solid;
  border-radius: 6px;
  background: white;
  box-shadow: 1px 2px currentColor;
}
.hardware-key:disabled { color: #777; cursor: default; }
.hardware-key:not(:disabled):active {
  color: white;
  background: black;
  box-shadow: none;
  transform: translate(1px, 2px);
}
.touch-key { width: 124px; border-radius: 24px; }
.mirror-wheel { gap: 5px; }
.mirror-wheel .hardware-key { min-width: 36px; font-size: 19px; }
.dial {
  display: grid;
  place-items: center;
  width: 50px;
  height: 50px;
  border: 2px solid;
  border-radius: 50%;
  background: repeating-conic-gradient(black 0 4deg, white 4deg 12deg);
  opacity: .5;
}
.active .dial { touch-action: none; cursor: grab; opacity: 1; }
.active .dial:active { cursor: grabbing; }
.dial::before {
  content: "";
  width: 36px;
  height: 36px;
  border: 2px solid;
  border-radius: 50%;
  background: linear-gradient(black, black) center top / 3px 13px no-repeat, #eee;
  transform: rotate(var(--angle));
}
.mirror-viewport {
  container-type: inline-size;
  width: 100%;
  overflow: auto;
}
canvas {
  display: block;
  margin-inline: auto;
  width: 304px;
  height: auto;
  transition-property: none;
  background: black;
  image-rendering: pixelated;
}
@container (min-width: 608px) {
  canvas { width: 608px; }
}
@container (min-width: 912px) {
  canvas { width: 912px; }
}
.interactive { cursor: crosshair; }
</style>
