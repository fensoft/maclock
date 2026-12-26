<script setup>
import { ref, watch } from "vue";
import { postForm } from "../api";
const props = defineProps({ section: String, language: Number, title: String, readonly: Boolean, live: Array, refresh: Boolean, restricted: Boolean });
const data = ref(null), busy = ref(false), status = ref(""), open = ref(false);
const text = (...words) => words[props.language] || words[0];
const endpoint = () => "/api/plus/" + props.section;
function locked(response) {
  if (!props.restricted || response.status !== 403) return false;
  data.value = null;
  status.value = text("Unlock Web access on Maclock", "Déverrouillez l’accès Web sur Maclock",
    "Desbloquea el acceso web en Maclock", "Webzugriff auf Maclock freigeben", "Sblocca l’accesso Web su Maclock");
  return true;
}
async function request(action, payload = {}) {
  if (busy.value) return;
  busy.value = true; status.value = "";
  try {
    if (action) {
      if (action === "save" && props.refresh && props.live) {
        payload = { ...payload };
        for (const key of props.live) delete payload[key];
      }
      const result = await postForm(endpoint() + (action === "save" ? "" : "/" + action), { json: JSON.stringify(payload) });
      if (!result.ok) throw new Error(result.message);
      status.value = text("Done","Terminé","Listo","Erledigt","Fatto");
    }
    if (action !== "save" || props.refresh) {
      const response = await fetch(endpoint(), { cache: "no-store" });
      if (locked(response)) return;
      if (!response.ok) throw new Error(response.statusText);
      const snapshot = await response.json();
      if (open.value || !props.restricted) data.value = snapshot;
    }
  } catch (error) {
    status.value = text("Error","Erreur","Error","Fehler","Errore") + ": " + error.message;
  } finally { busy.value = false; }
}
watch(open, (visible, _, cleanup) => {
  if (!visible || !props.live) return;
  const controller = new AbortController();
  let pending = false;
  const timer = setInterval(async () => {
    if (busy.value || !data.value || pending) return;
    pending = true;
    try {
      const response = await fetch(endpoint(), { cache: "no-store", signal: controller.signal });
      if (controller.signal.aborted || locked(response) || !response.ok) return;
      const snapshot = await response.json();
      if (!busy.value && !controller.signal.aborted)
        for (const key of props.live) data.value[key] = snapshot[key];
    } catch { /* Keep the editable draft during temporary disconnects. */ }
    finally { pending = false; }
  }, 1000);
  cleanup(() => { controller.abort(); clearInterval(timer); });
});
function toggle(event) {
  open.value = event.target.open;
  if (!open.value && props.restricted) data.value = null;
  if (open.value && !data.value) request();
}
</script>
<template>
  <details :data-section="section" @toggle="toggle">
    <summary>{{ title }}</summary>
    <form v-if="open" @submit.prevent="request('save', data)">
      <slot v-if="data" :data="data" :request="request" :busy="busy" />
      <footer>
        <button v-if="!readonly && data" :disabled="busy">{{ text("Save","Enregistrer","Guardar","Speichern","Salva") }}</button>
        <button type="button" :disabled="busy" @click="request()">{{ text("Reload","Recharger","Recargar","Neu laden","Ricarica") }}</button>
        <output>{{ busy ? "…" : status }}</output>
      </footer>
    </form>
  </details>
</template>
