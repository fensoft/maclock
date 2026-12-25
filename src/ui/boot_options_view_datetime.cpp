#include "view_actions.h"

static uint8_t datetime_days_in_month(
    uint16_t year, uint8_t month)
{
    static const uint8_t days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31};
    if (month == 2)
    {
        const bool leap =
            (year % 4 == 0 && year % 100 != 0) ||
            year % 400 == 0;
        return leap ? 29 : 28;
    }
    return days[month - 1];
}

static void datetime_set_enabled(UiContext &ctx, bool enabled)
{
    lv_obj_t *objects[] = {
        ctx.boot.datetime_fields,
        ctx.boot.datetime_minus,
        ctx.boot.datetime_plus};
    for (lv_obj_t *object : objects)
    {
        if (!object)
            continue;
        if (enabled)
            lv_obj_remove_state(object, LV_STATE_DISABLED);
        else
            lv_obj_add_state(object, LV_STATE_DISABLED);
    }
}

void BootOptionsView::refreshDateTime()
{
    if (!ctx.boot.datetime_fields)
        return;

    if (!ctx.app.rtc().available())
    {
        for (uint8_t i = 0;
             i < BOOT_DATETIME_FIELD_COUNT; ++i)
        {
            strlcpy(
                ctx.boot.datetime_text[i], "--",
                sizeof(ctx.boot.datetime_text[i]));
        }
        datetime_set_enabled(ctx, false);
    }
    else
    {
        datetime_set_enabled(ctx, true);
        const DateTime current = rtc_now(ctx);
        snprintf(
            ctx.boot.datetime_text[BOOT_DATETIME_HOUR],
            sizeof(ctx.boot.datetime_text[0]),
            "%s\n%02u", tr("Hour"), current.hour());
        snprintf(
            ctx.boot.datetime_text[BOOT_DATETIME_MINUTE],
            sizeof(ctx.boot.datetime_text[0]),
            "%s\n%02u", tr("Minute"), current.minute());
        snprintf(
            ctx.boot.datetime_text[BOOT_DATETIME_SECOND],
            sizeof(ctx.boot.datetime_text[0]),
            "%s\n%02u", tr("Second"), current.second());
        snprintf(
            ctx.boot.datetime_text[BOOT_DATETIME_DAY],
            sizeof(ctx.boot.datetime_text[0]),
            "%s\n%02u", tr("Day"), current.day());
        snprintf(
            ctx.boot.datetime_text[BOOT_DATETIME_MONTH],
            sizeof(ctx.boot.datetime_text[0]),
            "%s\n%02u", tr("Month"), current.month());
        snprintf(
            ctx.boot.datetime_text[BOOT_DATETIME_YEAR],
            sizeof(ctx.boot.datetime_text[0]),
            "%s\n%04u", tr("Year"), current.year());
    }

    ctx.boot.datetime_field_order[0] =
        BOOT_DATETIME_HOUR;
    ctx.boot.datetime_field_order[1] =
        BOOT_DATETIME_MINUTE;
    ctx.boot.datetime_field_order[2] =
        BOOT_DATETIME_SECOND;
    switch (ctx.settings.date_format)
    {
    case UI_DATE_FORMAT_MDY:
        ctx.boot.datetime_field_order[3] =
            BOOT_DATETIME_MONTH;
        ctx.boot.datetime_field_order[4] =
            BOOT_DATETIME_DAY;
        ctx.boot.datetime_field_order[5] =
            BOOT_DATETIME_YEAR;
        break;
    case UI_DATE_FORMAT_YMD:
        ctx.boot.datetime_field_order[3] =
            BOOT_DATETIME_YEAR;
        ctx.boot.datetime_field_order[4] =
            BOOT_DATETIME_MONTH;
        ctx.boot.datetime_field_order[5] =
            BOOT_DATETIME_DAY;
        break;
    default:
        ctx.boot.datetime_field_order[3] =
            BOOT_DATETIME_DAY;
        ctx.boot.datetime_field_order[4] =
            BOOT_DATETIME_MONTH;
        ctx.boot.datetime_field_order[5] =
            BOOT_DATETIME_YEAR;
        break;
    }

    for (uint8_t i = 0; i < 3; ++i)
    {
        ctx.boot.datetime_map[i] =
            ctx.boot.datetime_text[
                ctx.boot.datetime_field_order[i]];
        ctx.boot.datetime_map[i + 4] =
            ctx.boot.datetime_text[
                ctx.boot.datetime_field_order[i + 3]];
    }
    ctx.boot.datetime_map[3] = "\n";
    ctx.boot.datetime_map[7] = "";
    lv_buttonmatrix_set_map(
        ctx.boot.datetime_fields,
        ctx.boot.datetime_map);

    uint32_t selected_button = 0;
    for (uint8_t i = 0;
         i < BOOT_DATETIME_FIELD_COUNT; ++i)
    {
        if (ctx.boot.datetime_field_order[i] ==
            ctx.boot.datetime_selected)
        {
            selected_button = i;
            break;
        }
    }
    set_checked_button(
        ctx.boot.datetime_fields, selected_button);
}

void boot_datetime_field_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *matrix =
        (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(matrix);
    if (selected >= BOOT_DATETIME_FIELD_COUNT)
        return;
    ctx.boot.datetime_selected =
        ctx.boot.datetime_field_order[selected];
    set_checked_button(matrix, selected);
}

static void adjust_boot_datetime(UiContext &ctx, int delta)
{
    if (!ctx.app.rtc().available())
        return;

    const DateTime current = rtc_now(ctx);
    int year = current.year();
    int month = current.month();
    int day = current.day();
    int hour = current.hour();
    int minute = current.minute();
    int second = current.second();

    switch (ctx.boot.datetime_selected)
    {
    case BOOT_DATETIME_HOUR:
        hour = constrain(hour + delta, 0, 23);
        break;
    case BOOT_DATETIME_MINUTE:
        minute = constrain(minute + delta, 0, 59);
        break;
    case BOOT_DATETIME_SECOND:
        second = constrain(second + delta, 0, 59);
        break;
    case BOOT_DATETIME_DAY:
        day = constrain(
            day + delta, 1,
            (int)datetime_days_in_month(year, month));
        break;
    case BOOT_DATETIME_MONTH:
        month = constrain(month + delta, 1, 12);
        day = min(
            day,
            (int)datetime_days_in_month(year, month));
        break;
    case BOOT_DATETIME_YEAR:
        year = constrain(year + delta, 2000, 2099);
        day = min(
            day,
            (int)datetime_days_in_month(year, month));
        break;
    default:
        return;
    }

    ctx.app.adjustRtc(
        DateTime(year, month, day, hour, minute, second));
    ctx.boot.refreshDateTime();
}

void boot_datetime_minus_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    adjust_boot_datetime(ctx, -1);
}

void boot_datetime_plus_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    adjust_boot_datetime(ctx, 1);
}
