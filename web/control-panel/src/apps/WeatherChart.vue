<script setup>
import { computed, ref } from "vue";
const props = defineProps({ data: Object, language: Number });
const l = (...rows) => rows[props.language] || rows[0];
const hours = ref(24);
const series = computed(() => {
  const count = hours.value * 6;
  const rows = props.data.points.slice(-count);
  return [props.data.fahrenheit ? "°F" : "°C", props.data.pressure ? "hPa" : "%"].map((unit, index) => {
    const values = rows.map(row => {
      if (!row) return null;
      const reading = row[index] / 10;
      return !index && props.data.fahrenheit ? reading * 1.8 + 32 : reading;
    });
    const good = values.filter(v => v !== null);
    if (!good.length) return { unit };
    const min = Math.min(...good), max = Math.max(...good);
    let path = "", last = false;
    const dots = [];
    values.forEach((v, i) => {
      if (v === null) { last = false; return; }
      const x = 4 + 312 * (count - values.length + i) / (count-1);
      const y = min === max ? 48 : 90 - 84 * (v-min)/(max-min);
      path += (last ? "L" : "M") + x + " " + y;
      last = true;
      dots.push({x, y, value:v.toFixed(1), minutes:(values.length-i-1)*10});
    });
    return { unit, min, max, path, dots, latest: values.at(-1) };
  });
});
</script>

<template>
  <aside v-if="data.trend" aria-live="polite">
    <strong>{{ l("Barometer","Baromètre","Barómetro","Barometer","Barometro") }}</strong>
    <p>{{ {
      unavailable: l("No barometer","Baromètre absent","Sin barómetro","Kein Barometer","Barometro assente"),
      learning: l("Collecting 3 h of data","Mesures en cours sur 3 h","Midiendo durante 3 h","3 h Messdaten nötig","Raccolta dati per 3 h"),
      rising: l("Possible improvement","Amélioration probable","Posible mejora","Besserung möglich","Possibile miglioramento"),
      falling: l("Possible deterioration","Dégradation possible","Posible empeoramiento","Wetterumschwung möglich","Possibile peggioramento"),
      stable: l("Steady pressure","Pression stable","Presión estable","Stabiler Druck","Pressione stabile")
    }[data.trend] }}
    <span v-if="data.change != null"> · {{ data.change > 0 ? "+" : "" }}{{ (data.change/10).toFixed(1) }} hPa / 3 h</span></p>
  </aside>
  <div class="history-range">
    <button v-for="n in [6,12,24]" :key="n" type="button" :aria-pressed="hours===n" @click="hours=n">{{ n }} h</button>
  </div>
  <article v-for="(row,i) in series" :key="row.unit">
    <b>{{ !i ? l("Temperature","Température","Temperatura","Temperatur","Temperatura") :
      data.pressure ? l("Pressure","Pression","Presión","Luftdruck","Pressione") :
      l("Humidity","Humidité","Humedad","Feuchte","Umidità") }} · {{ row.latest?.toFixed(1) ?? "—" }} {{ row.unit }}</b>
    <template v-if="row.dots">
      <svg viewBox="0 0 320 96" role="img" :aria-label="row.unit" style="width:100%;border:1px solid;display:block;margin:6px 0">
        <path stroke="#bdbdbd" d="M0 24H320M0 48H320M0 72H320M80 0V96M160 0V96M240 0V96" />
        <path :d="row.path" stroke="black" stroke-width="1.5" fill="none" />
        <circle v-for="dot in row.dots" :key="dot.x" :cx="dot.x" :cy="dot.y" r="1.8">
          <title>−{{dot.minutes}} min: {{dot.value}} {{row.unit}}</title>
        </circle>
      </svg>
      <small>−{{hours}} h → 0 h · Min. {{row.min.toFixed(1)}} · Max. {{row.max.toFixed(1)}} {{row.unit}}</small>
    </template>
    <p v-else>{{ l("No samples","Aucune mesure","Sin datos","Keine Daten","Nessun dato") }}</p>
  </article>
  <small>{{ l("Every 10 min · since restart","Toutes les 10 min · depuis le démarrage","Cada 10 min · desde el inicio","Alle 10 Min. · seit Neustart","Ogni 10 min · dall’avvio") }}</small>
</template>

<style scoped>
.history-range {display:flex;gap:8px}
.history-range button[aria-pressed=true] {background:#111;color:#fff}
</style>
