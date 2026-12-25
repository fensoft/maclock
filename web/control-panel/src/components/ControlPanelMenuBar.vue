<script setup>
defineProps({ activeApp: String, t: Function });
defineEmits(["home", "open"]);
</script>

<template>
  <nav class="menu-bar" :class="{ 'menu-bar--face-editor': activeApp === 'faceEditor' || activeApp === 'loadingEditor' }" :aria-label="t('menuSections')">
    <button class="home-button" type="button" :aria-label="t('home')" @click="$emit('home')">
      <span class="pixel-icon" data-icon="home" aria-hidden="true"></span>
    </button>
    <div v-if="activeApp === 'faceEditor' || activeApp === 'loadingEditor'" id="face-editor-menu-host"></div>
    <template v-else>
      <button type="button" @click="$emit('open', 'appearance')">{{ t('file') }}</button>
      <button type="button" @click="$emit('open', 'alarms')">{{ t('edit') }}</button>
      <button type="button" @click="$emit('open', 'screensaver')">{{ t('view') }}</button>
      <button type="button" @click="$emit('open', 'sounds')">{{ t('special') }}</button>
      <span>{{ t('control') }}</span>
    </template>
  </nav>
</template>
