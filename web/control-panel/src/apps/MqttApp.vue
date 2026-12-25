<script setup>
import MacButton from "../components/MacButton.vue";

defineProps({
  t: Function,
  panelState: Object,
  saveMqtt: Function,
  busy: String,
});
</script>

<template>
  <form class="panel-form" @submit.prevent="saveMqtt">
    <label class="check-line">
      <input
        v-model="panelState.mqtt.enabled"
        type="checkbox"
      />
      <span>{{ t("mqttEnabled") }}</span>
    </label>

    <label class="field">
      <span>{{ t("mqttBroker") }}</span>
      <input
        v-model.trim="panelState.mqtt.host"
        type="text"
        maxlength="64"
        placeholder="192.168.1.10"
        :required="panelState.mqtt.enabled"
      />
    </label>

    <div class="two-column">
      <label class="field">
        <span>{{ t("mqttPort") }}</span>
        <input
          v-model.number="panelState.mqtt.port"
          type="number"
          min="1"
          max="65535"
          required
        />
      </label>
      <label class="field">
        <span>{{ t("mqttUsername") }}</span>
        <input
          v-model.trim="panelState.mqtt.username"
          type="text"
          maxlength="64"
          autocomplete="username"
        />
      </label>
    </div>

    <label class="field">
      <span>{{ t("mqttPassword") }}</span>
      <input
        v-model="panelState.mqtt.password"
        type="password"
        maxlength="64"
        autocomplete="new-password"
      />
      <small class="help-text">
        {{ t("mqttPasswordHelp") }}
      </small>
    </label>

    <label class="check-line">
      <input
        v-model="panelState.mqtt.clearPassword"
        type="checkbox"
      />
      <span>{{ t("mqttClearPassword") }}</span>
    </label>

    <dl class="location-summary">
      <div>
        <dt>{{ t("mqttConnection") }}</dt>
        <dd>{{ panelState.mqtt.status }}</dd>
      </div>
      <div>
        <dt>{{ t("mqttTopicBase") }}</dt>
        <dd>{{ panelState.mqtt.topicBase }}</dd>
      </div>
      <div>
        <dt>{{ t("mqttDisplayState") }}</dt>
        <dd>{{ panelState.mqtt.displayState }}</dd>
      </div>
    </dl>

    <div class="button-row">
      <MacButton
        default-action
        type="submit"
        :disabled="!!busy"
      >
        {{ t("saveMqtt") }}
      </MacButton>
    </div>
  </form>
</template>
