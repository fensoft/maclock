<script setup>
import { computed } from "vue";
import WeatherChart from "./WeatherChart.vue";
import PlusNetwork from "./PlusNetwork.vue";
import PlusPane from "./PlusPane.vue";
const props = defineProps({ language: Number, faces: Array, sounds: Array });
const tracks = computed(() => (props.sounds || []).filter(sound => sound.jukebox));
const l = (...values) => values[props.language] || values[0];
import LivePanel from "./LivePanel.vue";
</script>
<template>
  <div class="plus-app">
    <h3>{{ l("On the clock","Sur le Maclock","En el reloj","Auf der Uhr","Sull’orologio") }}</h3>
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
    <PlusPane section="rotation" :language="language" :title="l('Face rotation','Rotation des cadrans','Rotación de esferas','Zifferblattwechsel','Rotazione quadranti')" v-slot="{ data }">
      <select v-model="data.mode" aria-label="Mode">
        <option value="off">{{ l("Off","Désactivée","Desactivada","Aus","Disattivata") }}</option>
        <option value="interval">{{ l("Every N minutes","Toutes les N minutes","Cada N minutos","Alle N Minuten","Ogni N minuti") }}</option>
        <option value="weekday">{{ l("Weekdays from Monday","Jours à partir du lundi","Desde el lunes","Ab Montag","Dal lunedì") }}</option>
        <option value="weather">{{ l("Sun / clouds / rain","Soleil / nuages / pluie","Sol / nubes / lluvia","Sonne / Wolken / Regen","Sole / nubi / pioggia") }}</option>
      </select>
      <label v-if="data.mode === 'interval'">Min.<input type="number" min="1" max="1440" v-model.number="data.minutes" required></label>
      <div v-for="(id, i) of data.faces" :key="i">
        <select v-model="data.faces[i]" :aria-label="'#'+(i+1)"><option v-for="face in faces" :key="face.id" :value="face.id">{{ face.name }}</option></select>
        <button type="button" @click="data.faces.splice(i,1)">−</button>
      </div>
      <button type="button" :disabled="!faces.length || data.faces.length >= 16" @click="data.faces.push(faces[0].id)">+ {{ l('Face','Cadran','Esfera','Zifferblatt','Quadrante') }}</button>
    </PlusPane>
    <PlusPane section="pomodoro" :live="['remaining','completed','onBreak','running']" :language="language" title="Pomodoro" v-slot="{ data, request }">
      <strong>{{ data.onBreak ? l('Break','Pause','Pausa','Pause','Pausa') : 'Pomodoro' }} · {{ data.remaining }} s · {{ data.completed }}/{{ data.goal }}</strong>
      <footer>
        <button type="button" @click="request(data.running ? 'pause' : 'start')">{{ data.running ? 'Ⅱ' : '▶' }}</button>
        <button type="button" @click="request('reset')">{{ l('Reset','Réinitialiser','Reiniciar','Zurücksetzen','Ripristina') }}</button>
      </footer>
      <label v-for="(label,key) in { focus: l('Focus (min)','Travail (min)','Trabajo (min)','Arbeit (min)','Lavoro (min)'), rest: l('Break (min)','Pause (min)','Pausa (min)','Pause (min)','Pausa (min)'), goal: l('Sessions','Sessions','Sesiones','Runden','Sessioni') }" :key="key">
        {{ label }}<input type="number" v-model.number="data[key]" min="1" max="120" required>
      </label>
      <small>{{ l("Saving resets the cycle.","Enregistrer réinitialise le cycle.","Guardar reinicia el ciclo.","Speichern setzt zurück.","Salvare riavvia il ciclo.") }}</small>
    </PlusPane>
    <PlusPane readonly section="history" :language="language"
        :title="l('Weather history','Historique météo','Historial meteorológico','Wetterverlauf','Storico meteo')" v-slot="{ data }">
      <WeatherChart :data="data" :language="language" />
    </PlusPane>
    <PlusPane section="world" :language="language" :title="l('World clock','Horloge mondiale','Reloj mundial','Weltuhr','Orologio mondiale')" v-slot="{ data }">
      <small>{{ l("Minutes relative to Maclock time. Update offsets for daylight saving.","Décalage en minutes par rapport à Maclock. Ajuster au changement d’heure.","Minutos respecto a Maclock. Ajustar en verano.","Minuten relativ zu Maclock. Sommerzeit anpassen.","Minuti rispetto a Maclock. Aggiorna per l’ora legale.") }}</small>
      <div v-for="(city,i) of data.cities" :key="i" class="stack">
        <input required maxlength="20" v-model.trim="city.name" :aria-label="l('City','Ville','Ciudad','Stadt','Città')">
        <input required type="number" min="-1560" max="1560" v-model.number="city.offset" aria-label="± min">
        <button type="button" @click="data.cities.splice(i,1)">− {{city.name}}</button>
      </div>
      <button type="button" :disabled="data.cities.length >= 4" @click="data.cities.push({ name:'', offset:0 })">+ {{l('City','Ville','Ciudad','Stadt','Città')}}</button>
    </PlusPane>
    <PlusPane section="countdown" :language="language" :title="l('Countdown','Compte à rebours','Cuenta atrás','Countdown','Conto alla rovescia')" v-slot="{ data }">
      <label>{{ l("Event","Événement","Evento","Ereignis","Evento") }}<input :required="!!data.target" maxlength="32" v-model.trim="data.title"></label>
      <label>{{ l("Maclock local time","Heure locale du Maclock","Hora local de Maclock","Maclock-Ortszeit","Ora locale di Maclock") }}
        <input type="datetime-local" :required="!!data.title" min="2000-01-01T00:00" max="2099-12-31T23:59" v-model="data.target">
      </label>
      <button type="button" @click="data.title = data.target = ''">{{ l("Clear","Effacer","Borrar","Leeren","Cancella") }}</button>
    </PlusPane>
    <PlusPane section="theme" :language="language" :title="l('Display theme','Thème système','Tema de pantalla','Bildschirmthema','Tema schermo')" v-slot="{ data }">
      <label v-for="(label, name) in {classic:l('Classic','Classique','Clásico','Klassisch','Classico'), dark:l('Negative','Négatif','Negativo','Negativ','Negativo'), amber:l('Amber','Ambre','Ámbar','Bernstein','Ambra'), green:l('Phosphor','Phosphore','Fósforo','Phosphor','Fosforo'), paper:l('Paper','Papier','Papel','Papier','Carta')}" :key="name" style="display:flex;align-items:center">
        <input type="radio" v-model="data.mode" :value="name">
        <span :style="{background:['dark','green','amber'].includes(name)?'#111':'#fff',color:({green:'#6f9',amber:'#fb3',dark:'#fff',classic:'#2255bb'})[name]||'#111',padding:'4px 12px',border:'1px solid #111'}">12:34</span>{{label}}
      </label>
    </PlusPane>
    <PlusPane section="jukebox" :language="language" title="Jukebox" v-slot="{ data }">
      <label>Volume · {{data.volume}} %<input type="range" v-model.number="data.volume" min="1" max="100"></label>
      <small>{{ tracks.length
        ? l("Empty playlist: all MP3s in /jukebox", "Liste vide : tous les MP3 de /jukebox", "Lista vacía: todos los MP3 de /jukebox", "Leere Liste: alle MP3s in /jukebox", "Lista vuota: tutti gli MP3 in /jukebox")
        : l("No playable MP3s in /jukebox", "Aucun MP3 lisible dans /jukebox", "No hay MP3 válidos en /jukebox", "Keine abspielbaren MP3s in /jukebox", "Nessun MP3 riproducibile in /jukebox") }}</small>
      <div v-for="(track,i) in data.tracks" :key="i">
        <select :aria-label="'MP3 '+(i+1)" v-model="data.tracks[i]"><option v-for="s in tracks" :key="s.path" :value="s.path">{{s.path.slice('/jukebox/'.length)}}</option></select>
        <button type="button" @click="data.tracks.splice(i,1)">−</button>
      </div>
      <button type="button" :disabled="!tracks.length || data.tracks.length >= 12" @click="data.tracks.push(tracks[0].path)">+ MP3</button>
    </PlusPane>
    <h3>{{ l("Local control","Contrôle local","Control local","Lokale Steuerung","Controllo locale") }}</h3>
    <LivePanel :language="language" />
    <h3>{{ l("Connected services","Services connectés","Servicios conectados","Netzwerkdienste","Servizi connessi") }}</h3>
    <PlusNetwork :language="language" />
  </div>
</template>
<style>
.plus-app{display:grid;gap:10px;min-width:0}
.plus-app h3{margin:8px 0 0;font:inherit;font-weight:bold;display:flex;align-items:center;gap:8px}
.plus-app h3::after{content:"";height:7px;flex:1;background:repeating-linear-gradient(#111 0 1px,transparent 1px 3px)}
.plus-app details[open] summary{background:#111;color:white}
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
