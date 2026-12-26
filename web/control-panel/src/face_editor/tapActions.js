import { nextLayerId } from "./projectAssets.js";

// Stable project IDs, with labels in the same order as the panel languages.
export const tapActions = {
  timer: ["Timer", "Minuteur", "Temporizador", "Timer", "Timer"],
  pomodoro: ["Pomodoro"],
  agenda: ["Agenda", "Agenda", "Agenda", "Terminplan", "Agenda"],
  month: ["Calendar", "Calendrier", "Calendario", "Kalender", "Calendario"],
  forecast: ["Forecast", "Prévisions météo", "Pronóstico", "Vorhersage", "Previsioni"],
  history: ["Weather history", "Historique météo", "Historial meteorológico", "Wetterverlauf", "Storico meteo"],
  world: ["World clock", "Horloge mondiale", "Reloj mundial", "Weltuhr", "Orologio mondiale"],
  countdown: ["Countdown", "Compte à rebours", "Cuenta atrás", "Countdown", "Conto alla rovescia"],
  inbox: ["Inbox", "Réception", "Bandeja de entrada", "Posteingang", "Posta in arrivo"],
  home: ["Home", "Maison", "Casa", "Zuhause", "Casa"],
  rss: ["RSS"],
  jukebox: ["Jukebox"],
  arcade: ["Arcade"],
  pixel: ["Pixel"],
  terminal: ["Terminal", "Terminal", "Terminal", "Terminal", "Terminale"],
  parody: ["Parody", "Parodie", "Parodia", "Parodie", "Parodia"],
  diagnostic: ["Diagnostics", "Diagnostic", "Diagnóstico", "Diagnose", "Diagnostica"],
  alarms: ["Alarms", "Alarmes", "Alarmas", "Wecker", "Sveglie"],
};

export function createTapZone(objects) {
  return {
    id: nextLayerId(objects, "tap"), type: "rectangle", x: 104, y: 92, width: 96, height: 40,
    fill: "transparent", stroke_width: 0, tap_action: "timer",
  };
}

export function setTapAction(layer, action) {
  if (action) layer.tap_action = action;
  else delete layer.tap_action;
}
