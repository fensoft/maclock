// The panel is normally served over LAN HTTP, where WebCodecs ImageDecoder
// is unavailable. Split frames into standalone GIFs so the browser's native
// decoder handles LZW/interlace; composite offsets and disposal on a canvas.
export const maxGifBytes = 4 * 1024 * 1024;
function check(condition) { if (!condition) throw new Error("GIF"); }
export function parseGif(bytes) {
  check(bytes.length <= maxGifBytes && /^GIF8[79]a$/.test(String.fromCharCode(...bytes.subarray(0, 6))));
  const u16 = at => bytes[at] | (bytes[at + 1] << 8);
  const palette = flags => flags & 128 ? 6 << (flags & 7) : 0;
  const width = u16(6), height = u16(8);
  check(width && height && width <= 2048 && height <= 2048);
  let p = 13 + palette(bytes[10]);
  const header = bytes.subarray(0, p);
  const frames = [];
  let control, pixels = 0;
  function blocks() {
    while (p < bytes.length) {
      const n = bytes[p++];
      if (!n) return;
      p += n;
    }
    throw new Error("GIF blocks");
  }
  while (p < bytes.length) {
    const start = p, marker = bytes[p++];
    if (marker === 59) {
      check(frames.length >= 2);
      return { width, height, frames };
    }
    if (marker === 33) {
      const label = bytes[p++];
      if (label === 249) {
        check(bytes[p] === 4 && bytes[p + 5] === 0);
        control = bytes.subarray(start, start + 8);
      }
      blocks();
      continue;
    }
    check(marker === 44 && frames.length < 256);
    const x = u16(p), y = u16(p + 2), w = u16(p + 4), h = u16(p + 6);
    check(w && h && x + w <= width && y + h <= height && (pixels += w * h) <= 24 * 1024 * 1024);
    check(header.length > 13 || (bytes[p + 8] & 128));
    p += 9 + palette(bytes[p + 8]);
    const codeSize = bytes[p++];
    check(codeSize >= 2 && codeSize <= 8);
    blocks();
    const gce = control || Uint8Array.of(33, 249, 4, 0, 0, 0, 0, 0);
    const standalone = new Uint8Array(header.length + 8 + p - start + 1);
    standalone.set(header);
    standalone.set([w, w >>> 8, h, h >>> 8], 6);
    standalone.set(gce, header.length);
    standalone[header.length + 3] &= 1; // Preserve transparency; disposal is ours.
    standalone.set(bytes.subarray(start, p), header.length + 8);
    standalone.fill(0, header.length + 9, header.length + 13);
    standalone[standalone.length - 1] = 59;
    const delay = (gce[4] | (gce[5] << 8)) * 10;
    frames.push({ x, y, w, h, bytes: standalone, disposal: (gce[3] >> 2) & 7,
      delay: Math.min(10000, delay < 20 ? 100 : delay) });
    control = null;
  }
  throw new Error("GIF trailer");
}

export function scheduleFrames(frames) {
  if (frames.length <= 32 && frames.every(frame => frame.delay >= 100))
    return frames.map(({ delay }, index) => ({ index, delay }));
  const total = frames.reduce((sum, frame) => sum + frame.delay, 0);
  const count = Math.max(2, Math.min(32, Math.floor(total / 100)));
  const duration = Math.max(200, Math.min(total, count * 10000));
  let index = 0, end = frames[0].delay;
  return Array.from({ length: count }, (_, n) => {
    while (index < frames.length - 1 && end <= n * total / count) end += frames[++index].delay;
    const delay = Math.round((n + 1) * duration / count) - Math.round(n * duration / count);
    // Preserve the last pose even if its source delay is shorter than one tick.
    return { index: n === count - 1 ? frames.length - 1 : index, delay };
  });
}

// Keep two decoded atlases together below the 1 MiB image-cache budget.
export function atlasLayout(w, h, count) {
  let best;
  for (let columns = 1; columns <= count; ++columns) {
    const rows = Math.ceil(count / columns);
    const scale = Math.min(1, 304 / w, 224 / h, 2048 / (columns * w), 2048 / (rows * h),
      Math.sqrt(120000 / (w * h * columns * rows)));
    const width = Math.max(1, Math.floor(w * scale)), height = Math.max(1, Math.floor(h * scale));
    if (width * height * columns * rows > 120000) continue;
    if (!best || width * height > best.width * best.height) best = { width, height, columns, rows };
  }
  check(best);
  return best;
}

export function frameAt(sprite, elapsed) {
  const delays = sprite.delays_ms;
  let time = elapsed % delays.reduce((a, b) => a + b, 0);
  for (let i = 0; i < delays.length; ++i) {
    if (time < delays[i]) return i;
    time -= delays[i];
  }
  return 0;
}

export async function makeAtlas(file, load, signal) {
  check(file.size <= maxGifBytes);
  const gif = parseGif(new Uint8Array(await file.arrayBuffer()));
  const schedule = scheduleFrames(gif.frames);
  const { width, height, columns, rows } = atlasLayout(gif.width, gif.height, schedule.length);
  const stage = document.createElement("canvas"), atlas = document.createElement("canvas");
  stage.width = gif.width;
  stage.height = gif.height;
  atlas.width = width * columns;
  atlas.height = height * rows;
  const ctx = stage.getContext("2d", { willReadFrequently: true }), out = atlas.getContext("2d");
  let next = 0;
  for (const [index, frame] of gif.frames.entries()) {
    if (next === schedule.length) break;
    const { x, y, w, h, disposal } = frame;
    const saved = disposal === 3 ? ctx.getImageData(x, y, w, h) : null;
    const url = URL.createObjectURL(new Blob([frame.bytes], { type: "image/gif" }));
    try {
      const image = await load(url);
      if (signal.aborted) throw new Error();
      ctx.drawImage(image, x, y);
    } finally { URL.revokeObjectURL(url); }
    while (schedule[next]?.index === index) {
      out.drawImage(stage, next % columns * width, Math.floor(next / columns) * height, width, height);
      ++next;
    }
    if (disposal === 2) ctx.clearRect(x, y, w, h);
    if (saved) ctx.putImageData(saved, x, y);
  }
  const image = await load(atlas.toDataURL("image/png"));
  return { image, width, height, sprite: { columns, delays_ms: schedule.map(frame => frame.delay) } };
}
