// Match the firmware's replace_black_with_red without tinting white fills,
// colored artwork, or the background visible through transparent pixels.
const missingIcons = new WeakMap();
export function missingModuleImage(image) {
  if (missingIcons.has(image)) return missingIcons.get(image);
  const canvas = document.createElement("canvas");
  canvas.width = image.naturalWidth;
  canvas.height = image.naturalHeight;
  const context = canvas.getContext("2d");
  context.drawImage(image, 0, 0);
  const pixels = context.getImageData(0, 0, canvas.width, canvas.height);
  const { data } = pixels;
  for (let i = 0; i < data.length; i += 4) {
    if (data[i + 3] && data[i] <= 8 && data[i + 1] <= 8 && data[i + 2] <= 8) {
      data[i] = 255;
      data[i + 1] = data[i + 2] = 0;
    }
  }
  context.putImageData(pixels, 0, 0);
  missingIcons.set(image, canvas);
  return canvas;
}

export function nextLayerId(objects, type) {
  const ids = new Set(objects.map(item => item.id));
  let n = objects.length + 1;
  while (ids.has(`${type}_${n}`)) ++n;
  return `${type}_${n}`;
}

export function serializeProject(project) {
  const objects = project.objects.map(({ assetName, ratio, source, editor, ...item }) =>
    item.type === "image" ? { ...item, template: item.template || source || "" } : item);
  return JSON.stringify({ ...project, objects }, null, 2);
}

// A draft image is a save input, not a decoded preview. Swapping the
// weather, editing a template or completing an old fetch must not replace it.
export function createImageCache() {
  const local = new Map();
  const previews = new Map();
  function clear() {
    local.clear();
    previews.clear();
  }
  function capture(project) {
    const changed = new Map();
    for (const layer of project.objects) {
      const entry = local.get(layer.id);
      if (layer.type === "image" && entry && entry.template === layer.template)
        changed.set(layer.id, entry);
    }
    return changed;
  }
  return {
    clear,
    capture,
    snapshot: () => new Map(local),
    restore(entries) {
      clear();
      for (const [id, entry] of entries) local.set(id, entry);
    },
    matches(project, captured) {
      const current = capture(project);
      if (current.size !== captured.size) return false;
      for (const [id, entry] of captured) if (current.get(id) !== entry) return false;
      return true;
    },
    setLocal(layer, image) {
      local.set(layer.id, { template: layer.template, image });
      previews.delete(layer.id);
    },
    reconcile(project) {
      // Clipboard JSON carries references only, not the original PNG bytes.
      const retained = capture(project);
      clear();
      for (const [id, entry] of retained) local.set(id, entry);
    },
    replace(prepared) {
      clear();
      for (const { id, url, image } of prepared) previews.set(id, { url, image });
    },
    copy(from, to) {
      if (local.has(from)) local.set(to, local.get(from));
      if (previews.get(from)?.image) previews.set(to, previews.get(from));
    },
    remove(id) {
      local.delete(id);
      previews.delete(id);
      if (id === "module")
        for (const key of previews.keys()) if (String(key).startsWith("module:")) previews.delete(key);
    },
    preview(id, template, url, load, ready) {
      const draft = local.get(id);
      if (draft && draft.template === template) {
        previews.delete(id);
        return draft.image;
      }
      if (!url) {
        previews.delete(id);
        return;
      }
      const cached = previews.get(id);
      if (cached?.url === url) return cached.image;
      const request = { url };
      previews.set(id, request);
      load(url).then(image => {
        if (previews.get(id) !== request) return;
        request.image = image;
        ready(image);
      }, () => {
        // Leave a failed URL cached until it changes; rendering runs every second.
      });
    },
    acknowledge(draft, revision, captured, urlFor) {
      for (const saved of revision.objects) {
        const entry = captured.get(saved.id);
        if (!entry || local.get(saved.id) !== entry) continue;
        const layer = draft.objects.find(item => item.id === saved.id);
        if (layer?.type !== "image" || layer.template !== entry.template) continue;
        layer.template = layer.assetName = saved.template;
        local.delete(saved.id);
        previews.set(saved.id, { url: urlFor(saved.template), image: entry.image });
      }
    },
  };
}

export async function encodeChanges(captured, encode) {
  const blobs = new Map();
  for (const [id, entry] of captured) blobs.set(id, await encode(entry.image));
  return blobs;
}

// Operate on a serialized snapshot, never on the live reactive draft.
// Existing remote names are reserved even when their variant isn't visible.
export function planProjectCopy(snapshot, assets, captured, { referencedOnly = false } = {}) {
  const referenced = new Set();
  const remote = new Set(assets);
  const names = new Set(assets.map(name => name.toLowerCase()));
  const files = assets.map(name => ({ name }));
  const assigned = new Map();
  for (const layer of snapshot.objects) {
    if (layer.type !== "image") continue;
    const draft = captured.get(layer.id);
    if (!draft) {
      const template = layer.template;
      const required = template === "plugin_{i2c}.png"
        ? ["18", "38", "40", "47", "68"].map(hex => `plugin_0x${hex}.png`)
        : template.includes("{weather_asset}")
          ? ["sunny", "cloudy", "rainy"].map(weather => template.replace("{weather_asset}", weather))
          : [template];
      for (const name of required) {
        if (!remote.has(name)) throw new Error(name);
        referenced.add(name);
      }
      continue;
    }
    // A duplicated layer can share its original pixels. Independent imports
    // with the same basename must receive different project-local filenames.
    if (!assigned.has(draft)) {
      let name = draft.template;
      const stem = name.slice(0, -4);
      for (let n = 2; names.has(name.toLowerCase()); ++n) {
        const suffix = `_${n}.png`;
        name = stem.slice(0, 64 - suffix.length) + suffix;
      }
      names.add(name.toLowerCase());
      assigned.set(draft, name);
      files.push({ name, image: draft.image });
    }
    layer.template = assigned.get(draft);
  }
  // Reserve every remote filename before assigning local names, but never
  // fetch or export deleted layers, old revisions or unrelated private art.
  return referencedOnly ? files.filter(file => file.image || referenced.has(file.name)) : files;
}
