<script setup>
import PlusPane from "./PlusPane.vue";
const props = defineProps({ language: Number });
const l = (...words) => words[props.language] || words[0];
const clear = () => l('Clear saved URL','Effacer l’URL enregistrée','Borrar URL guardada','Gespeicherte URL löschen','Cancella URL salvato');
const urlHint = () => l('Blank keeps the saved URL. Prefer HTTPS.','Vide : conserve l’URL. Préférez HTTPS.','Vacío: conserva la URL. Usa HTTPS.','Leer behält URL. HTTPS bevorzugen.','Vuoto: conserva URL. Preferisci HTTPS.');
const status = code => code > 0 ? 'HTTP ' + code : code < 0 ? l('Failed','Échec','Error','Fehler','Errore') : '—';
</script>

<template>
  <PlusPane restricted v-for="(section,i) of ['rss','rss2']" :key="section" :section="section" refresh
    :language="language" :live="['items','status']"
    :title="l('Headlines','Titres','Titulares','Schlagzeilen','Titoli') + ' · RSS ' + (i+1)" v-slot="{ data }">
    <small>{{ urlHint() }} · 48 KiB · 30 min</small>
    <label>URL · RSS / Atom
      <input v-model.trim="data.url" type="password" maxlength="384" autocomplete="off"
        :placeholder="data.configured ? '••••••' : 'https://'">
    </label>
    <label v-if="data.configured"><input type="checkbox" v-model="data.clear">{{ clear() }}</label>
    <output>{{ status(data.status) }}</output>
    <article v-for="(row,j) in data.items" :key="j" class="network-message">
      <strong>{{ row.title }}</strong>
      <p v-if="row.detail">{{ row.detail }}</p>
    </article>
  </PlusPane>
  <PlusPane restricted section="calendar" refresh :language="language" :live="['items','status']"
    :title="l('Calendar · iCal','Agenda · iCal','Calendario · iCal','Kalender · iCal','Calendario · iCal')" v-slot="{ data }">
    <small>{{ urlHint() }} · 48 KiB · 30 min</small>
    <label>URL · .ics
      <input v-model.trim="data.url" type="password" maxlength="384" autocomplete="off"
        :placeholder="data.configured ? '••••••' : 'https://'">
    </label>
    <label v-if="data.configured"><input type="checkbox" v-model="data.clear">{{ clear() }}</label>
    <label>{{ l('UTC offset (minutes)','Décalage UTC (minutes)','Desfase UTC (minutos)','UTC-Versatz (Minuten)','Offset UTC (minuti)') }}
      <input type="number" v-model.number="data.offset" min="-720" max="840" required>
    </label>
    <small>{{ l(
      'Z times use this offset. Other times are local. Use expanded events, not recurrence rules.',
      'Heures Z : ce décalage. Autres : heure locale. Utilisez des événements sans règles de récurrence.',
      'Horas Z: usa este desfase. Otras: hora local. Usa eventos sin reglas de repetición.',
      'Z-Zeiten nutzen den Versatz. Sonst Ortszeit. Einzeltermine statt Serienregeln verwenden.',
      'Orari Z con questo offset, altri locali. Usa eventi singoli, non regole di ricorrenza.') }}</small>
    <output>{{ data.status === -3 ? l('Set the clock','Réglez l’heure','Ajusta el reloj','Uhr stellen','Imposta orologio') : status(data.status) }}</output>
    <article v-for="(row,i) in data.items" :key="i" class="network-message">
      <strong>{{ row.detail }}</strong>
      <p>{{ row.title }}</p>
    </article>
  </PlusPane>
  <PlusPane restricted section="webhooks" refresh :language="language" :live="['insertStatus','removeStatus']"
    :title="l('Floppy webhooks','Webhooks de disquette','Webhooks de disquete','Disketten-Webhooks','Webhook dischetto')" v-slot="{ data, request, busy }">
    <small>{{ urlHint() }} · POST JSON</small>
    <article v-for="(key,i) in ['insert','remove']" :key="key" class="network-message">
      <label>
        {{ i ? l('Remove','Retrait','Retirar','Auswerfen','Rimozione') : l('Insert','Insertion','Insertar','Einlegen','Inserimento') }}
        <input v-model.trim="data[key]" type="password" maxlength="384" autocomplete="off"
          :placeholder="data[key+'Set'] ? '••••••' : 'https://'">
      </label>
      <footer v-if="data[key+'Set']">
        <label><input type="checkbox" v-model="data[i ? 'clearRemove' : 'clearInsert']">{{ clear() }}</label>
        <button type="button" :disabled="busy || data.insert || data.remove || data.clearInsert || data.clearRemove"
          @click="request(key)">{{ l('Send test','Envoyer un test','Enviar prueba','Test senden','Invia test') }}</button>
        <output>{{ status(data[key+'Status']) }}</output>
      </footer>
    </article>
  </PlusPane>
  <PlusPane restricted section="dashboard" :language="language" :live="['values', 'online', 'saved']"
    title="Home Assistant · MQTT" v-slot="{ data, request, busy }">
    <small>{{ l(
      'Use MQTT face slots for state. Save before switching. Leave the command topic blank for read-only access.',
      'Utilisez les variables MQTT du cadran pour l’état. Enregistrez avant de commander. Sujet vide = lecture seule.',
      'Usa variables MQTT de la esfera para el estado. Guarda antes de enviar. Tema vacío = solo lectura.',
      'MQTT-Zifferblattvariablen zeigen den Zustand. Vor dem Schalten speichern. Leeres Befehls-Topic = nur lesen.',
      'Usa le variabili MQTT del quadrante per lo stato. Salva prima di inviare. Topic vuoto = sola lettura.') }}</small>
    <article v-for="(tile, i) of data.tiles" :key="i" class="network-message">
      <label>{{ l("Name","Nom","Nombre","Name","Nome") }}
        <input v-model.trim="tile.name" required maxlength="24">
      </label>
      <label>{{ l("State","État","Estado","Zustand","Stato") }} · {{ data.values[tile.slot-1] }}
        <select v-model.number="tile.slot">
          <option v-for="slot in 6" :key="slot" :value="slot">{{ '{mqtt.' + slot + '}' }}</option>
        </select>
      </label>
      <label>{{ l("Command topic","Sujet de commande","Tema de mando","Befehls-Topic","Topic comando") }}
        <input v-model.trim="tile.command" maxlength="79" placeholder="home/office/lamp/set">
      </label>
      <footer>
        <button type="button" @click="data.tiles.splice(i, 1)">−</button>
        <template v-if="tile.command">
          <button v-for="on in [true, false]" :key="String(on)" type="button"
            :disabled="busy || !data.online || JSON.stringify(data.tiles) !== JSON.stringify(data.saved)"
            @click="request('switch', { ...tile, on })">{{ on ? 'ON' : 'OFF' }}</button>
        </template>
        <small v-if="!data.online">MQTT —</small>
      </footer>
    </article>
    <button type="button" :disabled="data.tiles.length >= 4"
      @click="data.tiles.push({ name: '', slot: 1, command: '' })">+ {{ l('Tile','Tuile','Tarjeta','Kachel','Riquadro') }}</button>
  </PlusPane>
  <PlusPane restricted section="notifications" readonly :language="language" :live="['items','unread']"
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
  <PlusPane restricted section="variables" :language="language" :live="['values']"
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
.network-message label { margin-bottom: 8px; }
</style>
