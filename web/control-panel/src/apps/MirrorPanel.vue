<script setup>
import { ref, onMounted, onBeforeUnmount } from "vue";
const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const canvas = ref(null), enabled = ref(false), error = ref(""), ready = ref(false);
const zoom = ref(0); // Auto uses the largest whole multiple that fits.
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
async function tap(event) {
  if (!ready.value || !enabled.value || tapped) return;
  const box = canvas.value.getBoundingClientRect();
  // Centering in an odd-width window can leave the CSS origin on a half pixel.
  const scale = box.width / 304;
  const x = Math.floor((event.clientX - Math.round(box.left)) / scale);
  const y = Math.floor((event.clientY - Math.round(box.top)) / scale);
  if (x < 0 || y < 0 || x >= 304 || y >= 224) return;
  tapped = true;
  try {
    const r = await fetch("/api/plus/tap", {method:"POST", headers:{"X-Maclock-Remote":"1"},
      signal:controller.signal, body:new URLSearchParams({x,y})});
    if (!r.ok) error.value = r.status === 403 ? locked() : r.statusText;
    else error.value = "";
  } catch(e) { if (e.name !== "AbortError") error.value=e.message; }
  finally { tapped=false; }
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
        {{ l("Send taps","Envoyer les clics","Enviar toques","Klicks senden","Invia tocchi") }}
      </label>
    </div>
    <div class="mirror-viewport">
      <canvas ref="canvas" width="304" height="224" :class="{ interactive: enabled }"
              :style="zoom ? { width: 304 * zoom + 'px' } : null" @click="tap"></canvas>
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
