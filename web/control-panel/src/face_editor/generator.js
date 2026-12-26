import { projectError } from "./projectContract.js";

const fields = {
  date: "{date}", weather: "{weather}", temperature: "{internal_temp}{temperature_unit}",
  city: "{city}", weekday: "{weekday_short}",
};
const vocabulary = {
  layout: ["digital", "analog", "segment"], fields: Object.keys(fields),
  background: "#RRGGBB", ink: "#RRGGBB", accent: "#RRGGBB", seconds: "boolean", name: "string",
};

function localDesign(prompt) {
  const words = prompt.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "");
  const dark = /dark|night|black|sombre|nuit|noir|oscur|negro|schwarz|dunkel|notte|scuro|nero/.test(words);
  const design = {
    layout: /analog|aiguill|agujas|zeiger|lancett/.test(words) ? "analog" :
      /segment|led|lcd/.test(words) ? "segment" : "digital",
    seconds: /second|segundo|sekund/.test(words),
    background: dark ? "#101820" : "#fcf8ee",
    ink: dark ? "#f8f6e8" : "#152431",
    accent: words.match(/#[0-9a-f]{6}/)?.[0] ||
      (/blue|bleu|azul|blau|blu/.test(words) ? "#3989ee" :
       /green|vert|verde|grun/.test(words) ? "#269969" : "#dc543c"),
    fields: [],
  };
  if (/date|datum|fecha|data/.test(words)) design.fields.push("date");
  if (/weather|meteo|wetter|clima|tiempo/.test(words)) design.fields.push("weather");
  if (/temp|grad/.test(words)) design.fields.push("temperature");
  if (/city|ville|stadt|citta|ciudad/.test(words)) design.fields.push("city");
  if (/weekday|jour|wochentag|giorno|dia/.test(words)) design.fields.push("weekday");
  design.fields = design.fields.slice(0, 3);
  return design;
}

// Remote designs are data, never raw layers, code, images or new URLs.
export function designFace(design) {
  const { name = "Studio", layout, fields: list = [], seconds = false,
    background = "#fcf8ee", ink = "#152431", accent = "#dc543c" } = design;
  if (Object.keys(design).some(key => !Object.hasOwn(vocabulary, key)) ||
      !vocabulary.layout.includes(layout) || typeof name !== "string" || !name.trim() || name.length > 48 ||
      typeof seconds !== "boolean" || !Array.isArray(list) || list.length > 3 ||
      list.some(key => typeof key !== "string" || !Object.hasOwn(fields, key)) ||
      ![background, ink, accent].every(value => typeof value === "string" && /^#[0-9a-f]{6}$/i.test(value)))
    throw new Error("design");
  const objects = [];
  function add(type, x, y, width, height, style) {
    objects.push({ id: type + "_" + objects.length, type, x, y, width, height, stroke: ink, ...style });
  }
  function text(template, x, y, w, size, segment = false) {
    const family = segment ? "seven_segment" : "chicago";
    add("text", x, y, w, size + 8, { template, align: "center",
      font_family: "lv_font_" + family + "_" + size, font_size: size });
  }
  const cy = list.length ? 87 : 112;
  if (layout === "analog") {
    add("circle", 77, cy - 75, 150, 150, { stroke_width: 2, fill: "transparent" });
    for (let i = 0; i < 12; i++) {
      const angle = i * Math.PI / 6;
      add("circle", 150 + Math.round(65 * Math.sin(angle)), cy - 2 - Math.round(65 * Math.cos(angle)), 4, 4,
        { fill: ink });
    }
    add("line", 152, cy, 0, 38, { angle: "{hour}", max: 12, stroke_width: 5 });
    add("line", 152, cy, 0, 55, { angle: "{minute}", max: 60, stroke_width: 3 });
    if (seconds) add("line", 152, cy, 0, 62, { angle: "{second}", max: 60, stroke_width: 1, stroke: accent });
    add("circle", 148, cy - 4, 8, 8, { fill: accent, stroke: accent });
  } else {
    add("rectangle", 24, cy - 59, 256, 3, { fill: accent, stroke: accent });
    add("rectangle", 24, cy + 56, 256, 3, { fill: accent, stroke: accent });
    const segment = layout === "segment";
    const size = segment && !seconds ? 80 : 48;
    text(seconds ? "{time_seconds}" : "{time_min}", 2, cy - size / 2 - 4, 300, size, segment);
  }
  const slot = Math.floor(300 / list.length);
  list.forEach((key, index) => text(fields[key], 2 + slot * index, 182, slot, list.length === 1 ? 24 : 8));
  const project = { format: "maclock-clock-face", version: 1, name, width: 304, height: 224, background, objects };
  if (projectError(project, false)) throw new Error("project");
  return project;
}

export async function remoteJson(endpoint, options, max = 8192) {
  const url = new URL(endpoint);
  if (url.protocol !== "https:" && !(url.protocol === "http:" &&
      ["localhost", "127.0.0.1", "[::1]"].includes(url.hostname)) || url.username || url.password)
    throw new Error("endpoint");
  const response = await fetch(url.href, { ...options, credentials: "omit", redirect: "error",
    referrerPolicy: "no-referrer", cache: "no-store" });
  if (!response.ok) throw new Error("response");
  const reader = response.body.getReader();
  const bytes = new Uint8Array(max);
  let length = 0;
  try {
    for (;;) {
      const { done, value } = await reader.read();
      if (done) break;
      bytes.set(value, length);
      length += value.length;
    }
  } finally { await reader.cancel(); }
  return JSON.parse(new TextDecoder().decode(bytes.subarray(0, length)));
}

export async function generateFace(prompt, endpoint = "", signal) {
  if (!prompt.trim() || prompt.length > 512) throw new Error("prompt");
  const design = endpoint.trim() ? await remoteJson(endpoint, {
    method: "POST", headers: { "Content-Type": "application/json" }, signal,
    body: JSON.stringify({ prompt, vocabulary }),
  }) : localDesign(prompt);
  return designFace(design);
}
