function copyFields(source, fields) {
  return fields.reduce((result, field) => {
    result[field] = source[field];
    return result;
  }, {});
}

export function editableSnapshot(appId, panelState) {
  if (!panelState.value) return null;
  switch (appId) {
    case "appearance":
      return copyFields(panelState.value.appearance, [
        "language",
        "face",
        "customClockFace",
        "loadingScreen",
        "animationSpeed",
        "colonBlink",
        "continuousSeconds",
        "showSeconds",
        "theme",
        "accent",
        "fontSize",
        "weather",
        "flipSpeed",
        "brightness",
        "hourFormat",
        "leadingZero",
        "seconds",
        "weekday",
      ]);
    case "location":
      return copyFields(panelState.value.location, ["city", "country"]);
    case "screensaver": {
      const { mode, delay, scene } = panelState.value.screensaver;
      return { mode, delay, ...(scene ? { scene: JSON.stringify(scene) } : {}) };
    }
    case "timer":
      return panelState.value.timers.map(timer =>
        copyFields(timer, ["minutes", "sound", "volume", "label"]),
      );
    case "alarms":
      return panelState.value.alarms.map((alarm) =>
        copyFields(alarm, [
          "enabled",
          "hour",
          "minute",
          "weekdays",
          "sound",
          "volume",
          "oneTime",
          "gradualVolume",
          "sunrise",
          "label",
        ]),
      );
    case "night":
      return copyFields(panelState.value.night, [
        "enabled",
        "start",
        "end",
        "screenOff",
        "offHour",
      ]);
    case "chime":
      return copyFields(panelState.value.chime, [
        "mode",
        "sound",
        "volume",
        "quiet",
        "quietStart",
        "quietEnd",
      ]);
    case "sounds":
      return copyFields(panelState.value.systemSounds, [
        "startup",
        "startupVolume",
        "floppy",
        "floppyVolume",
      ]);
    case "update":
    case "backup":
      return null;
    default:
      return null;
  }
}
