export const studioMode = 19;
export const maxLayers = 6;

export function defaultScene() {
  return {
    background: "#11142e",
    layers: [
      { kind: 2, motion: 1, x: 12, y: 8, speed: 24, size: 2, color: "#6554cd", text: "" },
      { kind: 3, motion: 2, x: 75, y: 72, speed: 32, size: 0, color: "#ff9080", text: "" },
      { kind: 0, motion: 1, x: 40, y: 50, speed: 14, size: 2, color: "#fff6cb", text: "" },
    ],
  };
}

// Match studio_axis in the LVGL renderer. Bounds exclude the layer's size.
export function layerPosition(layer, width, height, elapsed) {
  function reflect(available, percent, travel) {
    if (available <= 0) return 0;
    const phase = (Math.floor(available * percent / 100) + Math.floor(travel)) % (2 * available);
    return phase > available ? 2 * available - phase : phase;
  }
  const distance = layer.speed * elapsed;
  return [
    reflect(width, layer.x, [1, 2].includes(layer.motion) ? distance / 1000 : 0),
    reflect(height, layer.y, layer.motion === 1 ? distance * 7 / 10000 : layer.motion === 3 ? distance / 1000 : 0),
  ];
}

export function limitText(value) {
  const encoder = new TextEncoder();
  let text = "";
  for (const char of value) {
    if (char.codePointAt(0) < 32) continue;
    if (encoder.encode(text + char).length > 48) break;
    text += char;
  }
  return text;
}
