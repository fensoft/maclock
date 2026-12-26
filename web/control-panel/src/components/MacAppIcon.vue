<script setup>
defineProps({
  appId: { type: String, required: true },
  icon: { type: Number, required: true },
  title: { type: String, required: true },
  openLabel: { type: String, required: true },
  selected: Boolean,
});

const emit = defineEmits(["select", "open"]);

function handlePointerUp(event) {
  if (event.pointerType === "touch") {
    emit("open");
    return;
  }
  emit("select");
}
</script>

<template>
  <button class="desktop-app" :class="{ 'desktop-app--selected': selected }" type="button" :aria-label="openLabel" :aria-pressed="selected" :data-app="appId" @pointerup="handlePointerUp" @dblclick.prevent="$emit('open')" @keydown.enter.prevent="$emit('open')" @keydown.space.prevent="$emit('open')">
    <svg v-if="appId === 'plus'" viewBox="0 0 32 32" width="64" height="64"
         shape-rendering="crispEdges" aria-hidden="true">
      <path d="M5 6H29V29H5Z" fill="#121212"/>
      <path d="M3 3H27V26H3Z" fill="#fff" stroke="#111"/>
      <path d="M4 5H26M4 7H26M4 9H26" stroke="#111"/>
      <path d="M6 4H10V8H6Z" fill="white" stroke="#111"/>
      <path d="M13 11H17V16H22V20H17V25H13V20H8V16H13Z" fill="#121212"/>
      <path d="M13 11H16V16H21V19H16V24H13V19H8V16H13Z" fill="#5bb391"/>
    </svg>
    <span v-else class="pixel-icon desktop-app__icon" :style="{ '--icon-column': icon }" aria-hidden="true"></span>
    <span class="desktop-app__label">{{ title }}</span>
  </button>
</template>
