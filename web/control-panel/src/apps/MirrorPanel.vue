<script setup>
import { ref, onMounted, onBeforeUnmount } from "vue";
const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const canvas = ref(null), enabled = ref(false), error = ref(""), ready = ref(false);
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
  const x = Math.floor((event.clientX - box.left)*304/box.width);
  const y = Math.floor((event.clientY - box.top)*224/box.height);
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
    <canvas ref="canvas" width="304" height="224" :class="{ interactive: enabled }" @click="tap"></canvas>
    <label class="switch-label">
      <input type="checkbox" v-model="enabled" :disabled="!ready">
      {{ l("Send taps","Envoyer les clics","Enviar toques","Klicks senden","Invia tocchi") }}
    </label>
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
canvas {
  width: min(100%, 608px);
  height: auto;
  background: black;
  image-rendering: pixelated;
}
.interactive { cursor: crosshair; }
</style>
