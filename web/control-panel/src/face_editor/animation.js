export function motionOffset(animation, elapsed) {
  if (!animation?.period_ms || !animation.distance) return { x: 0, y: 0 };
  const t = (elapsed % animation.period_ms) / animation.period_ms;
  const progress = animation.effect === "bounce" ? 4 * t * (1 - t) : 2 * Math.min(t, 1 - t);
  const offset = Math.sign(animation.distance) * Math.round(progress * Math.abs(animation.distance)) || 0;
  return animation.effect === "slide" ? { x: offset, y: 0 } : { x: 0, y: offset };
}
