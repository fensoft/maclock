import { projectError } from "./projectContract.js";

// The existing JSON path is the commit pointer. Never replace a referenced
// image in-place: an interrupted save may leave unreferenced files but cannot
// make the previous JSON point at a mixture of old and new pixels.
export async function publishRevision({ project, loading, changed, upload, commit }) {
  const revision = Array.from(crypto.getRandomValues(new Uint8Array(12)), n => n.toString(16).padStart(2, "0")).join("");
  const staged = [];
  const objects = project.objects.map((item, index) => {
    if (item.type !== "image" || !changed.has(item.id)) return item;
    const template = "rev_" + revision + "_" + index + ".png";
    staged.push([template, changed.get(item.id)]);
    return { ...item, template };
  });
  const result = { ...project, objects };
  const json = JSON.stringify(result);
  const error = projectError(result, loading, json);
  if (error) throw new Error(error);
  for (const [asset, blob] of staged) {
    if ((await upload(asset, blob))?.ok !== true) throw new Error(asset);
  }
  if ((await commit(json))?.ok !== true) throw new Error("manifest");
  return result;
}
