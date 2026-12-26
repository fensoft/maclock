<script setup>
import PlusPane from "./PlusPane.vue";
const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
</script>

<template>
  <PlusPane section="notifications" readonly :language="language" :live="['items','unread']"
    :title="l('Notification center','Centre de notifications','Centro de notificaciones','Mitteilungen','Centro notifiche')" v-slot="{ data, request, busy }">
    <strong>{{ l("Unread","Non lus","Sin leer","Ungelesen","Non letti") }}: {{ data.unread }}</strong>
    <article v-for="item in data.items" :key="item.serial" class="network-message">
      <strong>{{ item.high ? '! ' : '' }}{{ item.read ? '' : '* ' }}{{ item.title }}</strong>
      <p>{{ item.message }}</p>
      <button v-if="!item.read" type="button" :disabled="busy" @click="request('read', { serial: item.serial })">
        {{ l("Mark read","Marquer comme lu","Marcar como leído","Als gelesen markieren","Segna come letto") }}
      </button>
    </article>
  </PlusPane>
  <PlusPane section="variables" :language="language" :live="['values']"
    :title="l('MQTT face variables','Variables MQTT des cadrans','Variables MQTT de esferas','MQTT-Zifferblattvariablen','Variabili MQTT dei quadranti')" v-slot="{ data }">
    <small>{{ l(
      'Enable MQTT first. Enter exact topics; insert the matching code in face text. Blank disables a slot. Values: 48 printable ASCII characters.',
      'Activez MQTT. Indiquez les sujets exacts et insérez le code dans le texte du cadran. Vide = désactivé. Valeurs : 48 caractères ASCII imprimables.',
      'Activa MQTT. Escribe temas exactos e inserta el código en la esfera. Vacío = desactivado. Valores: 48 caracteres ASCII imprimibles.',
      'MQTT aktivieren, genaue Topics angeben und Code im Zifferblatttext einsetzen. Leer = aus. Werte: 48 druckbare ASCII-Zeichen.',
      'Attiva MQTT. Inserisci i topic esatti e il codice nel testo del quadrante. Vuoto = disattivato. Valori: 48 caratteri ASCII stampabili.') }}</small>
    <label v-for="(_, i) in data.topics" :key="i">
      <output>{{ '{mqtt.' + (i + 1) + '}' }} · {{ data.values[i] }}</output>
      <input v-model="data.topics[i]" maxlength="79" placeholder="home/office/temperature">
    </label>
  </PlusPane>
</template>
<style scoped>
.network-message { overflow-wrap: anywhere; border-top: 1px dotted; padding-top: 8px; }
.network-message p { white-space: pre-wrap; margin: 6px 0; }
</style>
