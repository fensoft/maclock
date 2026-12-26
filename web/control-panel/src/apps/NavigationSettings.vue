<script setup>
import { computed, nextTick } from "vue";
import PlusPane from "./PlusPane.vue";

const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const names = computed(() => ({
  timer: l("Timer", "Minuteur", "Temporizador", "Timer", "Timer"),
  pomodoro: "Pomodoro",
  agenda: l("Agenda", "Agenda", "Agenda", "Termine", "Agenda"),
  month: l("Month", "Mois", "Mes", "Monat", "Mese"),
  forecast: l("Forecast", "Prévisions", "Pronóstico", "Vorhersage", "Previsioni"),
  history: l("Weather history", "Historique météo", "Historial del tiempo", "Wetterverlauf", "Storico meteo"),
  world: l("World clock", "Horloge mondiale", "Reloj mundial", "Weltuhr", "Orologio mondiale"),
  countdown: l("Countdown", "Compte à rebours", "Cuenta atrás", "Countdown", "Conto alla rovescia"),
  inbox: l("Inbox", "Réception", "Bandeja de entrada", "Posteingang", "Posta in arrivo"),
  home: l("Home", "Maison", "Casa", "Zuhause", "Casa"),
  rss: "RSS", jukebox: "Jukebox", arcade: "Arcade", pixel: "Pixel",
  terminal: l("Terminal", "Terminal", "Terminal", "Terminal", "Terminale"),
  parody: l("Parody", "Parodie", "Parodia", "Parodie", "Parodia"),
  diagnostic: l("Diagnostics", "Diagnostic", "Diagnóstico", "Diagnose", "Diagnostica"),
}));

async function move(order, index, step, event) {
  const row = event.currentTarget.closest("li");
  order.splice(index + step, 0, order.splice(index, 1)[0]);
  await nextTick();
  row.scrollIntoView({ block: "nearest" });
}
</script>

<template>
  <div class="plus-app navigation-settings">
    <PlusPane section="navigation" :language="language"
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
          <li v-for="(key, index) in data.order" :key="key" :data-page="key">
            <label class="choice">
              <input v-model="data.favorites" type="checkbox" :value="key">
              <span>{{ names[key] || key }}
                <small v-if="!data.available.includes(key)">{{ l("Unavailable", "Indisponible", "No disponible", "Nicht verfügbar", "Non disponibile") }}</small>
              </span>
            </label>
            <button type="button" :disabled="!index"
              :aria-label="l('Move up', 'Monter', 'Subir', 'Nach oben', 'Sposta su') + ': ' + names[key]"
              @click="move(data.order, index, -1, $event)">↑</button>
            <button type="button" :disabled="index === data.order.length - 1"
              :aria-label="l('Move down', 'Descendre', 'Bajar', 'Nach unten', 'Sposta giù') + ': ' + names[key]"
              @click="move(data.order, index, 1, $event)">↓</button>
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
.choice small { display: block; font-style: italic; color: #555; }
</style>
