// The Arduino SDK links a weak descriptor built when its libraries were cached.
// Supply the application version at link time, before esptool hashes the image.
#include <esp_app_desc.h>
#include <sdkconfig.h>
#include "maclock_version.h"

_Static_assert(sizeof(MACLOCK_VERSION) <= sizeof(((esp_app_desc_t *)0)->version),
               "Maclock version does not fit the ESP application descriptor");

const esp_app_desc_t esp_app_desc __attribute__((section(".rodata_desc"))) = {
    .magic_word = ESP_APP_DESC_MAGIC_WORD,
#ifdef CONFIG_BOOTLOADER_APP_SECURE_VERSION
    .secure_version = CONFIG_BOOTLOADER_APP_SECURE_VERSION,
#endif
    .version = MACLOCK_VERSION,
    .project_name = "maclock",
#ifdef CONFIG_APP_COMPILE_TIME_DATE
    .time = __TIME__,
    .date = __DATE__,
#endif
    .idf_ver = IDF_VER,
    .min_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MIN_FULL,
    .max_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MAX_FULL,
    .mmu_page_size = 31 - __builtin_clz(CONFIG_MMU_PAGE_SIZE),
};
