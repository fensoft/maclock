<script setup>

defineProps({
  t: Function,
  panelState: Object,
});
</script>

<template>
  <form class="panel-form" @submit.prevent>
    <div class="two-column location-fields">
      <label class="field">
        <span>{{ t("city") }}</span>
        <input
          v-model.trim="panelState.location.city"
          type="text"
          maxlength="48"
          autocomplete="address-level2"
          required
        />
      </label>

      <label class="field">
        <span>{{ t("countryCode") }}</span>
        <input
          v-model.trim="panelState.location.country"
          type="text"
          maxlength="2"
          pattern="[A-Za-z]{2}"
          autocomplete="country"
          placeholder="FR"
        />
      </label>
    </div>

    <p class="help-text">{{ t("countryHelp") }}</p>

    <dl class="location-summary">
      <div>
        <dt>{{ t("resolvedLocation") }}</dt>
        <dd>
          {{
            panelState.location.resolved ||
            panelState.location.city
          }}
        </dd>
      </div>
      <div>
        <dt>{{ t("timezone") }}</dt>
        <dd>
          {{ panelState.location.timezone || t("updating") }}
        </dd>
      </div>
    </dl>

  </form>
</template>
