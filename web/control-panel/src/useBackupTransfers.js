import { ref } from "vue";
import { exportConfiguration, restoreConfiguration } from "./api";

export function useBackupTransfers({ busy, unsaved, showNotice, t, loadState }) {
  const restoreConfirmation = ref(false);
  const pendingBackupFile = ref(null);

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
    busy.value = "configuration-import";
    try {
      const result = await restoreConfiguration(file);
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
    restoreConfirmation, pendingBackupFile,
    downloadConfigurationBackup, chooseConfigurationBackup,
    cancelConfigurationRestore, confirmConfigurationRestore,
  };
}
