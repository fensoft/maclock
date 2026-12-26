<script setup>
import { computed, nextTick } from "vue";
import { tapActions } from "../face_editor/tapActions.js";
import PlusPane from "./PlusPane.vue";

const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const names = computed(() => Object.fromEntries(
  Object.entries(tapActions).map(([id, labels]) => [id, l(...labels)]),
));

const visible = data => data.order.filter(key => data.available.includes(key));

async function move(data, index, step, event) {
  const row = event.currentTarget.closest("li");
  // Only swap the two visible slots. Keep every absent app's position.
  const keys = visible(data);
  const a = data.order.indexOf(keys[index]);
  const b = data.order.indexOf(keys[index + step]);
  if (a < 0 || b < 0) return;
  [data.order[a], data.order[b]] = [data.order[b], data.order[a]];
  await nextTick();
  row.scrollIntoView({ block: "nearest" });
}
</script>

<template>
  <div class="plus-app navigation-settings">
    <PlusPane section="navigation" :live="['available']" refresh :language="language"
      :title="l('App order and favorites', 'Ordre des apps et favoris', 'Orden de apps y favoritos', 'App-Reihenfolge und Favoriten', 'Ordine app e preferiti')"
      v-slot="{ data, busy }">
      <fieldset :disabled="busy">
        <legend>{{ l("Navigation", "Navigation", "Navegación", "Navigation", "Navigazione") }}</legend>
        <label>
          {{ l("Return to clock after inactivity (s, 0 = never)", "Retour à l’horloge après inactivité (s, 0 = jamais)", "Volver al reloj tras inactividad (s, 0 = nunca)", "Bei Inaktivität zurück zur Uhr (s, 0 = nie)", "Torna all’orologio dopo inattività (s, 0 = mai)") }}
          <input v-model.number="data.timeout" name="timeout" type="number" min="0" max="3600" required>
        </label>
        <label>
          {{ l("Show clock buttons for (s)", "Affichage des boutons du cadran (s)", "Mostrar botones del reloj (s)", "Uhrtasten einblenden (s)", "Mostra pulsanti sul quadrante (s)") }}
          <input v-model.number="data.overlay" name="overlay" type="number" min="1" max="30" required>
        </label>
        <label class="choice">
          <input v-model="data.rotary" name="rotary" type="checkbox">
          {{ l("Use the wheel to change pages in apps", "Changer de page avec la molette dans les apps", "Cambiar de página con la rueda en las apps", "In Apps mit dem Drehrad blättern", "Cambia pagina nelle app con la rotella") }}
        </label>
        <strong>{{ l("Check favorites for Previous and Next", "Cochez les favoris pour Précédent et Suivant", "Marca favoritos para Anterior y Siguiente", "Favoriten für Zurück und Weiter wählen", "Seleziona i preferiti per Indietro e Avanti") }}</strong>
        <ol>
          <li v-for="(key, index) in visible(data)" :key="key" :data-page="key">
            <label class="choice">
              <input v-model="data.favorites" type="checkbox" :value="key">
              <span>{{ names[key] || key }}</span>
            </label>
            <button type="button" :disabled="!index"
              :aria-label="l('Move up', 'Monter', 'Subir', 'Nach oben', 'Sposta su') + ': ' + names[key]"
              @click="move(data, index, -1, $event)">↑</button>
            <button type="button" :disabled="index === visible(data).length - 1"
              :aria-label="l('Move down', 'Descendre', 'Bajar', 'Nach unten', 'Sposta giù') + ': ' + names[key]"
              @click="move(data, index, 1, $event)">↓</button>
          </li>
        </ol>
      </fieldset>
    </PlusPane>
  </div>
</template>

<style scoped>
.navigation-settings { margin-top: 18px; }
fieldset { display: grid; gap: 12px; margin: 0; min-width: 0; padding: 0; border: 0; overflow-wrap: anywhere; }
legend { padding: 0 0 8px; font-weight: bold; }
ol { list-style: none; margin: 0; padding: 0; border: 1px solid; max-height: 38vh; overflow-y: auto; }
li { display: flex; align-items: center; padding: 5px 6px; gap: 6px; }
li:nth-child(even) { background: #eee; }
li button { min-width: 34px; min-height: 34px; }
.navigation-settings .choice { display: flex; flex: 1; align-items: center; gap: 8px; cursor: pointer; }
</style>
