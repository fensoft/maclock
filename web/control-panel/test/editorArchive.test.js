import test from "node:test";
import assert from "node:assert/strict";
import { deflateRawSync } from "node:zlib";
import { zipEntries, unzipEntries, readProjectArchive } from "../src/face_editor/archive.js";

const encode = value => new TextEncoder().encode(value);
const face = { format: "maclock-clock-face", version: 1, width: 304, height: 224, objects: [] };
const manifest = { name: "clockface.json", data: encode(JSON.stringify(face)) };
const archive = entries => zipEntries(entries).arrayBuffer();

test("ZIP validates central records, integrity, filenames and expanded size", async () => {
  const valid = await archive([manifest]);
  assert.deepEqual((await readProjectArchive(valid, false)).project, face);
  await assert.rejects(readProjectArchive(valid, true));
  await assert.rejects(readProjectArchive(valid, false, 5));
  const corrupted = valid.slice(0);
  new Uint8Array(corrupted)[50] ^= 1;
  await assert.rejects(unzipEntries(corrupted));
  await assert.rejects(unzipEntries(valid.slice(0, -1)));
  for (const name of ["../evil.png", "sub/file.png", "CLOCKFACE.JSON", "evil.html"])
    await assert.rejects(unzipEntries(await archive([manifest, { ...manifest, name }])));
});

test("ZIP imports standard deflate data", async () => {
  const data = deflateRawSync(manifest.data);
  const buffer = await archive([{ name: manifest.name, data }]);
  const view = new DataView(buffer);
  const original = new DataView(await archive([manifest]));
  const central = 30 + manifest.name.length + data.length;
  for (const [pos, offset] of [[8, 14], [central + 10, central + 16]]) {
    view.setUint16(pos, 8, true);
    view.setUint32(offset, original.getUint32(14, true), true);
    view.setUint32(offset + 8, manifest.data.length, true);
  }
  assert.deepEqual((await readProjectArchive(buffer, false)).project, face);
});

test("ZIP preflight requires all dynamic assets before writing to device", async () => {
  const layer = { type: "image", id: "weather", template: "{weather_asset}.png", x: 0, y: 0, width: 30, height: 30 };
  const entry = { ...manifest, data: encode(JSON.stringify({ ...face, objects: [layer] })) };
  await assert.rejects(readProjectArchive(await archive([entry]), false), /sunny.png/);
});

test("loading ZIP accepts a portable MP3 and rejects mislabeled audio", async () => {
  const project = { ...face, format: "maclock-loading-screen", sound: "/downloaded/custom.mp3" };
  const entry = { name: "loading.json", data: encode(JSON.stringify(project)) };
  const mp3 = { name: "sound.mp3", data: encode("ID3example") };
  assert.deepEqual((await readProjectArchive(await archive([entry, mp3]), true)).project, project);
  await assert.rejects(readProjectArchive(await archive([entry, { ...mp3, data: encode("not MP3") }]), true));
});

test("ZIP rejects missing, non-string, blank and duplicate layer identifiers", async () => {
  const shape = { type: "rectangle", x: 0, y: 0, width: 10, height: 10 };
  for (const id of [undefined, 42, "  ", "existing"]) {
    const objects = [{ ...shape, id: "existing" }, { ...shape, id }];
    const entry = { ...manifest, data: encode(JSON.stringify({ ...face, objects })) };
    await assert.rejects(readProjectArchive(await archive([entry]), false));
  }
});

test("loading ZIP requires custom audio unless already installed on this device", async () => {
  const project = { ...face, format: "maclock-loading-screen", sound: "/downloaded/custom.mp3" };
  const entry = { name: "loading.json", data: encode(JSON.stringify(project)) };
  const buffer = await archive([entry]);
  await assert.rejects(readProjectArchive(buffer, true));
  const result = await readProjectArchive(buffer, true, Infinity, [{ path: project.sound }]);
  assert.equal(result.project.sound, project.sound);
});

test("ZIP exports only referenced PNGs after local collision resolution, unlike a project copy", async () => {
  const { planProjectCopy } = await import("../src/face_editor/projectAssets.js");
  const remote = ["old-photo.png", "local.png", "sunny.png", "rainy.png", "cloudy.png",
    ...["18", "38", "40", "47", "68"].map(hex => "plugin_0x" + hex + ".png")];
  const objects = ["local.png", "{weather_asset}.png", "plugin_{i2c}.png"].map((template, id) =>
    ({ type: "image", id, template }));
  const local = new Map([[0, { template: "local.png", image: {} }]]);
  const exported = planProjectCopy({ objects: structuredClone(objects) }, remote, local, { referencedOnly: true });
  assert.deepEqual(exported.map(file => file.name), [...remote.slice(2), "local_2.png"]);
  const copied = planProjectCopy({ objects }, remote, local);
  assert.deepEqual(copied.map(file => file.name), [...remote, "local_2.png"]);
});
