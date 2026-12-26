import { designFace } from "./generator.js";
import { projectError } from "./projectContract.js";

export function catalogFaces(catalog) {
  if (!Array.isArray(catalog?.faces) || !catalog.faces.length || catalog.faces.length > 24)
    throw new Error("catalog");
  return catalog.faces.map(designFace);
}

export function offlineFaces() {
  return catalogFaces({ faces: [
    { name: "Paper", layout: "digital", fields: ["date"] },
    { name: "Midnight", layout: "analog", background: "#0f233e", ink: "#f4edd8",
      accent: "#fc744a", seconds: true, fields: ["weather", "temperature"] },
    { name: "Terminal", layout: "segment", background: "#081c17", ink: "#9affcb",
      accent: "#377863", fields: ["weekday", "city", "date"] },
    { name: "Bauhaus", layout: "analog", background: "#ffbb34", ink: "#191817", accent: "#d0302a" },
  ] });
}

export async function installFace(project, existing, save) {
  if (projectError(project, false)) throw new Error("project");
  const stem = project.name.toLowerCase().replace(/[^a-z0-9_-]+/g, "_")
    .replace(/^_+|_+$/g, "").slice(0, 32) || "studio";
  let id = stem;
  for (let n = 2; existing.includes(id); ++n) id = stem + "_" + n;
  if ((await save(id, JSON.stringify(project), true))?.ok !== true) throw new Error("save");
  return id;
}
