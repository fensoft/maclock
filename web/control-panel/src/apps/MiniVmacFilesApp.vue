<script setup>

defineProps({
  t: Function,
  miniVmacFiles: Array,
  formatSoundSize: Function,
  busy: String,
  chooseMiniVmacFile: Function,
  miniVmacDownloadUrl: Function,
});
</script>

<template>
  <section class="panel-form">
    <h2>{{ t("miniVmacFiles") }}</h2>
    <p class="help-text">{{ t("miniVmacFilesHelp") }}</p>
    <table class="classic-table media-files">
      <thead>
        <tr>
          <th scope="col">{{ t("file") }}</th>
          <th scope="col">{{ t("status") }}</th>
          <th scope="col">{{ t("actions") }}</th>
        </tr>
      </thead>
      <tbody>
        <tr v-for="file in miniVmacFiles" :key="file.slot">
          <th scope="row">{{ file.name }}</th>
          <td>
            {{
              file.exists
                ? t("installedFileSize", {
                    size: formatSoundSize(file.size),
                  })
                : t("notInstalled")
            }}
          </td>
          <td>
            <div class="button-row">
              <label class="mac-button mac-button--secondary">
                {{ t("upload") }}
                <input
                  class="visually-hidden"
                  type="file"
                  accept=".rom,.ROM,.dsk,.DSK,application/octet-stream"
                  :disabled="!!busy"
                  @change="chooseMiniVmacFile($event, file.slot)"
                />
              </label>
              <a
                v-if="file.exists"
                class="mac-button"
                :href="miniVmacDownloadUrl(file.slot)"
                :download="file.name"
              >
                {{ t("download") }}
              </a>
            </div>
          </td>
        </tr>
      </tbody>
    </table>
    <p class="help-text">{{ t("miniVmacReplaceWarning") }}</p>
  </section>
</template>
