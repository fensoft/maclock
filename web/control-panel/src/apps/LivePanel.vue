<script setup>
import { ref, onBeforeUnmount } from "vue";
const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const snapshot = ref(null), state = ref(""), opened = ref(false);
let socket, pending;
function disconnect() {
  pending?.abort();
  pending = null;
  socket?.close();
  socket = null;
  snapshot.value = null;
}
async function connect() {
  disconnect();
  const controller = pending = new AbortController();
  state.value = "…";
  try {
    const response = await fetch("/api/plus/live", { signal: controller.signal, cache: "no-store" });
    if (!response.ok) throw new Error(response.statusText);
    const { port } = await response.json();
    if (controller.signal.aborted) return;
    if (!port) throw new Error("No port");
    const client = socket = new WebSocket("ws://" + location.hostname + ":" + port + "/live");
    client.onmessage = event => {
      if (client !== socket) return;
      snapshot.value = JSON.parse(event.data);
      state.value = "● LIVE";
    };
    client.onclose = () => {
      if (client !== socket) return;
      snapshot.value = null;
      state.value = "○ OFFLINE";
    };
  } catch { if (!controller.signal.aborted) state.value = "○ OFFLINE"; }
}
function toggle(event) {
  opened.value = event.target.open;
  if (opened.value) connect(); else disconnect();
}
onBeforeUnmount(disconnect);
</script>
<template>
  <details @toggle="toggle" data-section="live">
    <summary>{{ l("Live status","État en direct","Estado en vivo","Live-Status","Stato in diretta") }} · WebSocket</summary>
    <div v-if="opened" class="stack">
      <strong>{{ state }} · {{ snapshot?.valid ? snapshot.time : "--:--:--" }}</strong>
      <template v-if="snapshot">
        <span>{{ l("Timer","Minuteur","Temporizador","Timer","Timer") }} · {{ snapshot.timer }} s</span>
        <span>{{ l("Disk","Disquette","Disco","Diskette","Disco") }} · {{ snapshot.floppy ? "IN" : "OUT" }}</span>
        <span>Wi-Fi · {{ snapshot.rssi }} dBm / UP · {{ Math.floor(snapshot.uptime / 1000) }} s</span>
      </template>
      <button type="button" @click="connect">{{l("Reconnect","Reconnecter","Reconectar","Neu verbinden","Riconnetti")}}</button>
    </div>
  </details>
</template>
