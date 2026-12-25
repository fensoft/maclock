<script setup>
import PlusPane from "./PlusPane.vue";
const props = defineProps({ language: Number, faces: Array, sounds: Array });
const l = (...values) => values[props.language] || values[0];
</script>
<template>
  <div class="plus-app">
    <PlusPane section="floppy" :language="language" :title="l('Smart floppy','Disquette intelligente','Disquete inteligente','Intelligente Diskette','Dischetto intelligente')" v-slot="{ data }">
      <label v-for="key in ['insert','remove']" :key="key">
        {{ key === 'insert' ? l('Insert','Insertion','Insertar','Einlegen','Inserimento') : l('Remove','Retrait','Retirar','Auswerfen','Rimozione') }}
        <select v-model="data[key]">
          <option value="none">{{ l('Nothing','Aucune action','Nada','Nichts','Nessuna') }}</option>
          <option value="sound">{{ l('Floppy sound','Son de disquette','Sonido de disco','Diskettenton','Suono disco') }}</option>
          <option value="timer">{{ l('Start idle timer','Démarrer le minuteur libre','Iniciar temporizador libre','Freien Timer starten','Avvia timer libero') }}</option>
          <option value="saver">{{ l('Screensaver','Économiseur','Salvapantallas','Bildschirmschoner','Salvaschermo') }}</option>
        </select>
      </label>
      <label v-if="data.insert === 'timer' || data.remove === 'timer'">Min.
        <input v-model.number="data.minutes" type="number" min="1" max="1440" required>
      </label>
    </PlusPane>
  </div>
</template>
<style>
.plus-app{display:grid;gap:10px;min-width:0}
.plus-app details{border:1px solid #111;background:#fff;min-width:0}
.plus-app summary{background:#eee;cursor:pointer;padding:9px;font-weight:bold;overflow-wrap:anywhere}
.plus-app form,.plus-app .stack{display:grid;gap:10px;padding:12px;min-width:0}
.plus-app label{display:grid;gap:5px;min-width:0}
.plus-app input,.plus-app select,.plus-app textarea{max-width:100%;min-width:0;font:inherit;padding:5px;border:1px solid #111}
.plus-app button{font:inherit;background:white;border:1px solid;border-radius:4px;padding:5px 10px;box-shadow:1px 1px #111;cursor:pointer}
.plus-app button:active{color:white;background:black}
.plus-app footer{display:flex;align-items:center;flex-wrap:wrap;gap:8px}
.plus-app output{overflow-wrap:anywhere}
</style>
