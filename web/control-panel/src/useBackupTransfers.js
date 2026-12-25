import { ref, watch } from "vue";
import { exportConfiguration, restoreConfiguration } from "./api";

export function useBackupTransfers({ busy, unsaved, showNotice, t, loadState }) {
  const restoreConfirmation = ref(false);
  const selectedParts = ref([]);
  const pendingBackupFile = ref(null);
  const restorePreview = ref(null);
  watch([pendingBackupFile, selectedParts], () => { restorePreview.value = null; },
    { deep: true, flush: "sync" });

  async function downloadConfigurationBackup() {
    if (busy.value || unsaved.value) return;
    busy.value = "configuration-export";
    try {
      const blob = await exportConfiguration();
      const now = new Date();
      const twoDigits = (value) => String(value).padStart(2, "0");
      const timestamp = [
        now.getFullYear(),
        twoDigits(now.getMonth() + 1),
        twoDigits(now.getDate()),
      ].join("-") +
        "_" +
        [
          twoDigits(now.getHours()),
          twoDigits(now.getMinutes()),
          twoDigits(now.getSeconds()),
        ].join("-");
      const url = blob
        ? URL.createObjectURL(blob)
        : "/api/configuration/export";
      const link = document.createElement("a");
      link.href = url;
      link.download = `maclock-backup-${timestamp}.zip`;
      document.body.appendChild(link);
      link.click();
      link.remove();
      if (blob) {
        window.setTimeout(() => URL.revokeObjectURL(url), 1000);
      }
      showNotice(t("backupDownloaded"));
    } catch {
      showNotice(t("backupExportError"), "error");
    } finally {
      busy.value = "";
    }
  }

  function chooseConfigurationBackup(event) {
    const file = event.target.files?.[0];
    if (!file || busy.value || unsaved.value) return;
    if (!/\.zip$/i.test(file.name || "")) {
      showNotice(t("backupZipOnly"), "error");
      event.target.value = "";
      return;
    }
    selectedParts.value = [1, 2, 4, 8, 16, 32, 64];
    pendingBackupFile.value = file;
    restoreConfirmation.value = true;
  }

  function cancelConfigurationRestore() {
    restoreConfirmation.value = false;
    pendingBackupFile.value = null;
  }

  async function confirmConfigurationRestore() {
    const file = pendingBackupFile.value;
    if (!file || busy.value || unsaved.value) return;
    const parts = selectedParts.value.reduce((mask, bit) => mask | bit, 0);
    if (!parts || restorePreview.value?.fits === false || restorePreview.value?.mqttConflict) return;
    if (!restorePreview.value) {
      busy.value = "configuration-preview";
      try {
        const preview = await restoreConfiguration(file, parts, true);
        if (!preview?.ok || typeof preview.fits !== "boolean" ||
            !Array.isArray(preview.replace) || !Array.isArray(preview.add)) throw new Error();
        restorePreview.value = preview;
      } catch {
        showNotice(t("backupRestoreError"), "error");
      } finally {
        busy.value = "";
      }
      return;
    }
    busy.value = "configuration-import";
    try {
      const result = await restoreConfiguration(file, parts);
      restoreConfirmation.value = false;
      pendingBackupFile.value = null;
      if (!result.networkChanged) {
        await loadState({ quiet: true });
      }
      const warnings = Array.isArray(result.warnings)
        ? result.warnings.join(" ")
        : "";
      showNotice(
        [
          result.networkChanged
            ? t("backupRestoredReconnect")
            : t("backupRestored"),
          warnings,
        ]
          .filter(Boolean)
          .join(" "),
      );
    } catch {
      showNotice(t("backupRestoreError"), "error");
    } finally {
      busy.value = "";
    }
  }

  return {
    restoreConfirmation, pendingBackupFile, selectedParts, restorePreview,
    downloadConfigurationBackup, chooseConfigurationBackup,
    cancelConfigurationRestore, confirmConfigurationRestore,
  };
}
