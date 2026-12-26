let fontId = 0;
export async function readFont(file) {
  if (!/\.(ttf|otf)$/i.test(file.name) || file.size > 8 * 1024 * 1024 || file.size < 12)
    throw new Error("font");
  const buffer = await file.arrayBuffer();
  const signature = new DataView(buffer).getUint32(0);
  if (![0x00010000, 0x4f54544f, 0x74727565].includes(signature)) throw new Error("sfnt");
  return new FontFace("MaclockLettering" + ++fontId, buffer).load();
}

export function drawLettering(canvas, family, text, size, color) {
  if (!text.trim() || !Number.isInteger(size) || size < 6 || size > 224) throw new Error();
  const ctx = canvas.getContext("2d");
  const font = size + "px " + family;
  ctx.font = font;
  const metrics = ctx.measureText(text);
  const x = Math.ceil(metrics.actualBoundingBoxLeft);
  const y = Math.ceil(metrics.actualBoundingBoxAscent);
  const width = x + Math.ceil(metrics.actualBoundingBoxRight);
  const height = y + Math.ceil(metrics.actualBoundingBoxDescent);
  if (!(width > 0 && height > 0)) throw new Error();
  const scale = Math.min(1, 304 / width, 224 / height);
  canvas.width = Math.min(304, Math.ceil(width * scale));
  canvas.height = Math.min(224, Math.ceil(height * scale));
  ctx.scale(scale, scale);
  ctx.font = font;
  ctx.fillStyle = color;
  ctx.fillText(text, x, y);
}
