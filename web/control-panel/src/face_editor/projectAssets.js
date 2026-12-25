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

// Keep decoded HTMLImageElements outside the reactive, serializable draft.
export function createImageCache() {
  const images = new Map(), imageUrls = new Map(), localImageTemplates = new Map();
  const caches = [images, imageUrls, localImageTemplates];
  return {
    images, imageUrls, localImageTemplates,
    copy(from, to) {
      for (const cache of caches) if (cache.has(from)) cache.set(to, cache.get(from));
    },
    remove(id) { for (const cache of caches) cache.delete(id); },
    clear() { for (const cache of caches) cache.clear(); },
  };
}
