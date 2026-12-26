import { projectError } from "./projectContract.js";
import { planProjectCopy } from "./projectAssets.js";

export const maxArchive = 12 * 1024 * 1024;
const decoder = new TextDecoder("utf-8", { fatal: true });
function check(condition) {
  if (!condition) throw new Error("ZIP");
}
function crc32(bytes) {
  let crc = 0xFFFFFFFF;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) crc = (crc >>> 1) ^ (0xEDB88320 & -(crc & 1));
  }
  return (crc ^ 0xFFFFFFFF) >>> 0;
}

export function zipEntries(entries) {
  const encoder = new TextEncoder();
  const chunks = [], central = [];
  let offset = 0, centralSize = 0;
  const u16 = n => Uint8Array.of(n, n >>> 8);
  const u32 = n => Uint8Array.of(n, n >>> 8, n >>> 16, n >>> 24);
  for (const { name, data } of entries) {
    const bytes = encoder.encode(name);
    const fields = [u16(20), u16(0), u16(0), u16(0), u16(33), u32(crc32(data)),
      u32(data.length), u32(data.length), u16(bytes.length), u16(0)];
    chunks.push(u32(0x04034b50), ...fields, bytes, data);
    central.push(u32(0x02014b50), u16(20), ...fields, u16(0), u16(0), u16(0), u32(0), u32(offset), bytes);
    offset += 30 + bytes.length + data.length;
    centralSize += 46 + bytes.length;
  }
  return new Blob([...chunks, ...central, u32(0x06054b50), u16(0), u16(0),
    u16(entries.length), u16(entries.length), u32(centralSize), u32(offset), u16(0)], { type: "application/zip" });
}

async function inflate(bytes, size) {
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream("deflate-raw"));
  const reader = stream.getReader();
  const result = new Uint8Array(size);
  let offset = 0;
  try {
    for (;;) {
      const { done, value } = await reader.read();
      if (done) break;
      result.set(value, offset); // Reject as soon as the declared size is exceeded.
      offset += value.length;
    }
    check(offset === size);
    return result;
  } finally { await reader.cancel(); }
}

// A flat project only: no encryption, split volumes, paths, ZIP64 or aliases.
export async function unzipEntries(buffer, available = Infinity) {
  const view = new DataView(buffer);
  const bytes = new Uint8Array(buffer);
  const u16 = pos => view.getUint16(pos, true);
  const u32 = pos => view.getUint32(pos, true);
  check(bytes.length <= maxArchive);
  let end = bytes.length - 22;
  while (end >= 0 && end >= bytes.length - 65557 && u32(end) !== 0x06054b50) --end;
  check(end >= 0 && u32(end) === 0x06054b50 && end + 22 + u16(end + 20) === bytes.length && !u32(end + 4));
  const count = u16(end + 10), start = u32(end + 16);
  check(count > 0 && count <= 256 && u16(end + 8) === count && start + u32(end + 12) === end);
  const files = new Map(), names = new Set();
  let total = 0, p = start;
  for (let i = 0; i < count; ++i) {
    check(u32(p) === 0x02014b50 && !u16(p + 34));
    const flags = u16(p + 8), method = u16(p + 10), crc = u32(p + 16);
    const length = u32(p + 20), size = u32(p + 24), n = u16(p + 28), local = u32(p + 42);
    const name = decoder.decode(bytes.subarray(p + 46, p + 46 + n));
    check(n <= 64 && /^(clockface\.json|loading\.json|sound\.mp3|[a-z0-9._-]+\.png)$/i.test(name));
    check(!names.has(name.toLowerCase()) && !name.includes(".."));
    names.add(name.toLowerCase());
    total += size;
    check(size > 0 && total <= Math.min(available, maxArchive) && (!name.endsWith(".json") || size <= 32768));
    check(!(flags & ~0x80e) && (method === 0 || method === 8) && u32(local) === 0x04034b50);
    check(u16(local + 6) === flags && u16(local + 8) === method && u16(local + 26) === n);
    check(decoder.decode(bytes.subarray(local + 30, local + 30 + n)) === name);
    if (!(flags & 8)) check(u32(local + 14) === crc && u32(local + 18) === length && u32(local + 22) === size);
    const at = local + 30 + n + u16(local + 28);
    check(at + length <= start);
    const raw = bytes.subarray(at, at + length);
    const data = method ? await inflate(raw, size) : raw;
    check(data.length === size && crc32(data) === crc);
    files.set(name, data);
    p += 46 + n + u16(p + 30) + u16(p + 32);
  }
  check(p === end);
  return files;
}

export function checkLayerIds(project) {
  const ids = new Set();
  for (const layer of project.objects) {
    check(typeof layer.id === "string" && layer.id.trim() && !ids.has(layer.id));
    ids.add(layer.id);
  }
}

export function customSound(path) {
  return path && !/^\/(floppy|startup|quack)\.mp3$/.test(path);
}

export function checkSound(data) {
  check(data.length <= 6 * 1024 * 1024 && ((data[0] === 73 && data[1] === 68 && data[2] === 51) ||
    (data[0] === 255 && (data[1] & 224) === 224)));
}

export async function readProjectArchive(buffer, loading, available, installedSounds = []) {
  const entries = await unzipEntries(buffer, available);
  const manifest = loading ? "loading.json" : "clockface.json";
  check(entries.has(manifest));
  const project = JSON.parse(decoder.decode(entries.get(manifest)));
  check(!projectError(project, loading));
  checkLayerIds(project);
  if (loading && customSound(project.sound))
    check(entries.has("sound.mp3") || installedSounds.some(sound => sound.path === project.sound));
  for (const item of project.objects) if (item.type === "image") item.template ??= item.source;
  planProjectCopy(project, [...entries.keys()], new Map());
  for (const layer of project.objects) {
    if (!layer.sprite) continue;
    const data = entries.get(layer.template);
    const header = new DataView(data.buffer, data.byteOffset, data.byteLength);
    const { columns, delays_ms } = layer.sprite;
    check(header.getUint32(16) === columns * layer.width &&
      header.getUint32(20) === Math.ceil(delays_ms.length / columns) * layer.height);
  }
  for (const [name, data] of entries) {
    if (name === manifest) continue;
    if (name === "sound.mp3") {
      check(loading && customSound(project.sound));
      checkSound(data);
      continue;
    }
    check(/\.png$/i.test(name) && data.length >= 33 &&
      [137, 80, 78, 71, 13, 10, 26, 10].every((v, i) => data[i] === v));
  }
  return { entries, project };
}
