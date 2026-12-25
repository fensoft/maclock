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
    <span class="pixel-icon desktop-app__icon" :style="{ '--icon-column': icon }" aria-hidden="true"></span>
    <span class="desktop-app__label">{{ title }}</span>
  </button>
</template>
