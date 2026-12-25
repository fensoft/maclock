#include "view_actions.h"

static const BootOptionsPage
    g_boot_options_section_first[BOOT_OPTIONS_SECTION_COUNT] = {
        BOOT_OPTIONS_LANGUAGE,
        BOOT_OPTIONS_CLOCK_FACE,
        BOOT_OPTIONS_CHIME,
        BOOT_OPTIONS_START};

static const BootOptionsPage
    g_boot_options_section_last[BOOT_OPTIONS_SECTION_COUNT] = {
        BOOT_OPTIONS_DATETIME,
        BOOT_OPTIONS_NIGHT_SCREEN,
        BOOT_OPTIONS_CHIME_QUIET,
        BOOT_OPTIONS_ABOUT};

static bool boot_options_page_position(
    BootOptionsPage page,
    BootOptionsSection *section,
    uint8_t *position,
    uint8_t *page_count)
{
    for (uint8_t i = 0; i < BOOT_OPTIONS_SECTION_COUNT; ++i)
    {
        const BootOptionsPage first =
            g_boot_options_section_first[i];
        const BootOptionsPage last =
            g_boot_options_section_last[i];
        if (page < first || page > last)
            continue;

        if (section)
            *section = static_cast<BootOptionsSection>(i);
        if (position)
            *position = static_cast<uint8_t>(page - first);
        if (page_count)
            *page_count =
                static_cast<uint8_t>(last - first + 1);
        return true;
    }
    return false;
}

void update_boot_mode_button(UiContext &ctx)
{
    if (!ctx.boot.boot_mode_button_label)
        return;
    lv_label_set_text(
        ctx.boot.boot_mode_button_label,
        (!ctx.app.touchscreenAvailable())
            ? tr("Boot: Clock")
            : ctx.settings.boot_floppy_emulator
            ? tr("Boot: Emulator")
            : tr("Boot: Clock"));
}

void BootOptionsView::tick(uint32_t now)
{
    if (ctx.boot.page == BOOT_OPTIONS_WIFI &&
        now - ctx.boot.wifi_refresh_ms >= 1000)
    {
        ctx.boot.wifi_refresh_ms = now;
        update_wifi_options_ui(ctx);
    }
    if (ctx.boot.page == BOOT_OPTIONS_DATETIME &&
        (!ctx.boot.datetime_last_refresh_ms ||
         now - ctx.boot.datetime_last_refresh_ms >= 250))
    {
        ctx.boot.datetime_last_refresh_ms = now;
        ctx.boot.refreshDateTime();
    }
    else if (
        ctx.boot.page == BOOT_OPTIONS_UPDATE &&
        (!ctx.boot.update_last_refresh_ms ||
         now - ctx.boot.update_last_refresh_ms >= 250))
    {
        ctx.boot.update_last_refresh_ms = now;
        ctx.boot.refreshUpdate();
    }
}

void BootOptionsView::setPage(BootOptionsPage page)
{
    if (page >= BOOT_OPTIONS_PAGE_COUNT)
        return;
    if (page != BOOT_OPTIONS_UPDATE)
        ctx.boot.standalone_update_prompt = false;

    const char *page_names[BOOT_OPTIONS_PAGE_COUNT] = {
        tr("Configuration"), tr("Language"),
        tr("Regional"), tr("Date / Time"), tr("Clock Face"),
        tr("Face Settings"), tr("Screensaver"),
        tr("Night Schedule"), tr("Night Screen"), tr("Chime"),
        tr("Chime Sound"), tr("Chime Volume"), tr("Quiet Hours"),
        tr("Start"), tr("Preferences"), tr("Wi-Fi"),
        tr("Tools"), tr("Software Update"), tr("About")};
    const char *section_names[BOOT_OPTIONS_SECTION_COUNT] = {
        tr("General"), tr("Display"), tr("Sound"), tr("System")};
    ctx.boot.page = page;
    for (size_t i = 0; i < BOOT_OPTIONS_PAGE_COUNT; ++i)
        lv_obj_add_flag(
            ctx.boot.pages[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(
        ctx.boot.pages[page], LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_height(
        ctx.boot.pages[BOOT_OPTIONS_UPDATE], 130);
    lv_obj_clear_flag(
        ctx.boot.exit, LV_OBJ_FLAG_HIDDEN);
    if (page == BOOT_OPTIONS_DATETIME)
    {
        ctx.boot.datetime_last_refresh_ms = 0;
        ctx.boot.refreshDateTime();
    }
    else if (page == BOOT_OPTIONS_UPDATE)
    {
        ctx.boot.update_last_refresh_ms = 0;
        ctx.boot.refreshUpdate();
        if (ctx.boot.standalone_update_prompt)
        {
            lv_obj_set_height(
                ctx.boot.pages[BOOT_OPTIONS_UPDATE],
                168);
            lv_label_set_text(
                ctx.boot.title,
                tr("Software Update"));
            lv_obj_add_flag(
                ctx.boot.previous,
                LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(
                ctx.boot.exit,
                LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(
                ctx.boot.next,
                LV_OBJ_FLAG_HIDDEN);
            return;
        }
    }
    else if (page == BOOT_OPTIONS_CHIME_SOUND)
    {
        ctx.boot.chime_sound_selector.reload(
            ctx.chime_sound_path);
    }

    if (page == BOOT_OPTIONS_HOME)
    {
        lv_label_set_text(
            ctx.boot.title, tr("Configuration"));
        lv_obj_add_flag(
            ctx.boot.previous, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(
            ctx.boot.next, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(
            ctx.boot.exit_label, tr("Exit"));
        return;
    }

    BootOptionsSection section = BOOT_OPTIONS_SECTION_GENERAL;
    uint8_t position = 0;
    uint8_t page_count = 0;
    if (!boot_options_page_position(
            page, &section, &position, &page_count))
    {
        return;
    }

    char title[72];
    snprintf(
        title, sizeof(title), "%s - %s (%u/%u)",
        section_names[section], page_names[page],
        (unsigned)position + 1, (unsigned)page_count);
    lv_label_set_text(ctx.boot.title, title);
    lv_label_set_text(
        ctx.boot.exit_label, tr("Sections"));

    if (position == 0)
        lv_obj_add_flag(
            ctx.boot.previous, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_clear_flag(
            ctx.boot.previous, LV_OBJ_FLAG_HIDDEN);

    if (position + 1 >= page_count)
        lv_obj_add_flag(
            ctx.boot.next, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_clear_flag(
            ctx.boot.next, LV_OBJ_FLAG_HIDDEN);
}

void boot_options_previous_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    uint8_t position = 0;
    if (boot_options_page_position(
            ctx.boot.page, nullptr, &position, nullptr) &&
        position > 0)
        ctx.boot.setPage(static_cast<BootOptionsPage>(
            ctx.boot.page - 1));
}

void boot_options_next_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    uint8_t position = 0;
    uint8_t page_count = 0;
    if (boot_options_page_position(
            ctx.boot.page, nullptr,
            &position, &page_count) &&
        position + 1 < page_count)
        ctx.boot.setPage(static_cast<BootOptionsPage>(
            ctx.boot.page + 1));
}

void boot_options_section_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *button =
        (lv_obj_t *)lv_event_get_target(event);
    const uint32_t section =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(button);
    if (section >= BOOT_OPTIONS_SECTION_COUNT)
        return;
    ctx.boot.setPage(
        g_boot_options_section_first[section]);
}
