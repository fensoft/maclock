import { tapActions } from "./tapActions.js";

const encoder = new TextEncoder();

// Measure the intermediate localized program, not JavaScript UTF-16 units.
// The firmware reserves one byte for the terminating NUL.
function textError(source, translations, loading) {
  const max = loading ? 159 : 191;
  for (const language of ["en", "fr", "es", "de", "it"]) {
    let length = 0, offset = 0;
    for (;;) {
      const start = source.indexOf("{tr.", offset);
      if (start < 0) {
        length += encoder.encode(source.slice(offset)).length;
        break;
      }
      const end = source.indexOf("}", start + 4);
      const key = source.slice(start + 4, end);
      if (end < 0 || !key || encoder.encode(key).length >= 48) return "translation key";
      const entry = translations?.[key];
      const text = entry?.[language];
      const fallback = typeof entry?.en === "string" ? entry.en : "";
      const value = typeof text === "string" && (!loading || text) ? text : fallback;
      length += encoder.encode(source.slice(offset, start)).length + encoder.encode(value).length;
      if (length > max) break;
      offset = end + 1;
    }
    if (length > max) return `${language} > ${max} bytes`;
  }
  return "";
}

// Keep in sync with project_contract.h. Both run the same fixtures in projects.test.js.
export function projectError(project, loading, json = JSON.stringify(project)) {
  if (encoder.encode(json).length > 32768) return "JSON > 32768 bytes";
  if (project.format !== (loading ? "maclock-loading-screen" : "maclock-clock-face")) return "format";
  if (project.version !== 1) return "version";
  if (project.width !== 304 || project.height !== 224) return "width / height";
  if (!Array.isArray(project.objects) || project.objects.length > 64) return "objects";
  if (loading && project.sound != null && (typeof project.sound !== "string" ||
      project.sound && (!project.sound.startsWith("/") || /\.\.|\\/.test(project.sound)))) return "sound";
  if (loading && project.sound_volume != null && ![10, 20, 40, 60, 80, 100].includes(project.sound_volume)) return "sound_volume";
  const coordinate = n => Number.isInteger(n) && n >= -32768 && n <= 32767;
  let texts = 0, images = 0, motions = 0, sprites = 0, module = false;
  for (const [index, layer] of project.objects.entries()) {
    const at = (layer?.id || "#" + (index + 1)) + ": ";
    if (!layer) return at + "type";
    if (layer.tap_action != null && (loading || typeof layer.tap_action !== "string" ||
        !Object.hasOwn(tapActions, layer.tap_action))) return at + "tap_action";
    if (layer.animation != null) {
      const { effect, period_ms, distance } = layer.animation;
      if (loading || ++motions > 8 || !["slide", "float", "bounce"].includes(effect) ||
          !Number.isInteger(period_ms) || period_ms < 800 || period_ms > 30000 ||
          !Number.isInteger(distance) || !distance || Math.abs(distance) > 100) return at + "animation";
    }
    for (const key of ["x", "y", "width", "height"]) if (!coordinate(layer[key])) return at + key;
    for (const [key, max] of [["width", 304], ["height", 224]]) {
      if (layer[key] > max || layer[key] < (layer.type === "line" ? -max : 0)) return at + key;
    }
    if (layer.sprite != null) {
      const { columns, delays_ms: delays } = layer.sprite;
      if (loading || layer.type !== "image" || ++sprites > 2 || String(layer.template ?? layer.source).includes("{") ||
          !Number.isInteger(columns) || columns < 1 || !Array.isArray(delays) || delays.length < 2 ||
          columns > delays.length || delays.length > 32 || !layer.width || !layer.height ||
          delays.some(ms => !Number.isInteger(ms) || ms < 100 || ms > 10000)) return at + "sprite";
      const width = layer.width * columns, height = layer.height * Math.ceil(delays.length / columns);
      if (width > 2048 || height > 2048 || width * height > 120000) return at + "sprite";
    }
    if (["line", "rectangle", "circle"].includes(layer.type)) continue;
    if (layer.type === "text") {
      if (!loading && ++texts > 32) return at + "text > 32";
      const variants = !loading && Array.isArray(layer.random) && layer.random.length;
      const template = typeof layer.template === "string" ? layer.template : "";
      for (const [i, source] of (variants ? layer.random : [template]).entries()) {
        const error = textError(typeof source === "string" ? source : template, project.translations, loading);
        if (error) return at + (variants ? `random[${i}]` : "template") + ": " + error;
      }
      if (loading && !/^lv_font_chicago_(8|24|32|48)$/.test(layer.font_family ?? "lv_font_chicago_8")) return at + "font_family";
    } else if (layer.type === "image") {
      const asset = layer.template ?? layer.source ?? "";
      if (loading && layer.id === "module") {
        if (module || asset !== "plugin_{i2c}.png" || project.objects.length > 61) return at + "template";
        for (const key of ["next_module_x", "next_module_y"]) if (!coordinate(layer[key])) return at + key;
        module = true;
        continue;
      }
      if (typeof asset !== "string" || asset.length > 64 || !/^[a-z0-9_.-]+\.png$/i.test(loading ? asset : asset.replace("{weather_asset}", "sunny"))) return at + "template";
      if (asset.includes("{") && ++images > 8) return at + "image > 8";
    } else if (loading || !["flip", "odometer", "colon", "flip_background", "odometer_background"].includes(layer.type)) return at + "type";
  }
  return "";
}
