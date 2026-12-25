// Keep in sync with project_contract.h. Both run the same fixtures in projects.test.js.
export function projectError(project, loading, json = JSON.stringify(project)) {
  if (new TextEncoder().encode(json).length > 32768) return "JSON > 32768 bytes";
  if (project.format !== (loading ? "maclock-loading-screen" : "maclock-clock-face")) return "format";
  if (project.version !== 1) return "version";
  if (project.width !== 304 || project.height !== 224) return "width / height";
  if (!Array.isArray(project.objects) || project.objects.length > 64) return "objects";
  if (loading && project.sound != null && (typeof project.sound !== "string" ||
      project.sound && (!project.sound.startsWith("/") || /\.\.|\\/.test(project.sound)))) return "sound";
  if (loading && project.sound_volume != null && ![10, 20, 40, 60, 80, 100].includes(project.sound_volume)) return "sound_volume";
  const coordinate = n => Number.isInteger(n) && n >= -32768 && n <= 32767;
  let texts = 0, images = 0, module = false;
  for (const [index, layer] of project.objects.entries()) {
    const at = (layer?.id || "#" + (index + 1)) + ": ";
    if (!layer) return at + "type";
    for (const key of ["x", "y", "width", "height"]) if (!coordinate(layer[key])) return at + key;
    for (const [key, max] of [["width", 304], ["height", 224]]) {
      if (layer[key] > max || layer[key] < (layer.type === "line" ? -max : 0)) return at + key;
    }
    if (["line", "rectangle", "circle"].includes(layer.type)) continue;
    if (layer.type === "text") {
      if (!loading && ++texts > 32) return at + "text > 32";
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
