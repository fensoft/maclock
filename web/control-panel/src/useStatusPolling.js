import { onBeforeUnmount } from "vue";
import { fetchStatus, fetchUpdateDetails } from "./api";

export function useStatusPolling(panelState, timerRemaining) {
  let statusRevision = 0;
  let timer, pending;
  const controller = new AbortController();

  function pollStatus() {
    if (controller.signal.aborted || document.hidden) return;
    if (pending) return pending;
    window.clearTimeout(timer);
    pending = readStatus().finally(() => {
      pending = null;
      if (!controller.signal.aborted) schedule();
    });
    return pending;
  }

  function schedule() {
    if (document.hidden) return;
    timer = window.setTimeout(pollStatus, 3000);
  }

  function invalidateStatus() {
    ++statusRevision;
  }

  async function readStatus() {
    if (!panelState.value) return;
    try {
      const revision = ++statusRevision;
      const status = await fetchStatus(controller.signal);
      if (revision !== statusRevision) return;
      panelState.value.maintenanceAllowed = status.maintenanceAllowed;
      panelState.value.timer.active = status.timer.active;
      panelState.value.timer.remaining = status.timer.remaining;
      timerRemaining.value = status.timer.remaining || 0;
      panelState.value.screensaver.active =
        status.screensaver.active;
      if (status.upcomingAlarm) {
        panelState.value.upcomingAlarm = status.upcomingAlarm;
      }
      if (status.update) {
        const previous = panelState.value.update;
        if (status.update.notesKey !== previous?.notesKey && !("releaseNotes" in status.update)) {
          const details = await fetchUpdateDetails(controller.signal);
          if (revision !== statusRevision) return;
          panelState.value.update = details.update;
        } else {
          panelState.value.update = { ...previous, ...status.update };
        }
      }
      if (status.mqtt) {
        [
          "connected",
          "status",
          "deviceId",
          "topicBase",
          "displayState",
          "currentId",
          "pendingId",
          "lastId",
          "lastResult",
          "lastError",
        ].forEach((field) => {
          if (field in status.mqtt) panelState.value.mqtt[field] = status.mqtt[field];
        });
      }
    } catch {
      // Keep the last known timer state during a transient Wi-Fi interruption.
    }
  }

  function visibilityChanged() {
    if (document.hidden) window.clearTimeout(timer);
    else pollStatus();
  }

  window.addEventListener("visibilitychange", visibilityChanged);
  schedule();
  onBeforeUnmount(() => {
    window.removeEventListener("visibilitychange", visibilityChanged);
    invalidateStatus();
    controller.abort();
    window.clearTimeout(timer);
  });
  return { pollStatus, invalidateStatus };
}
