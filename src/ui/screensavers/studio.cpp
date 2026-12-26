#ifdef MACLOCK_COMBINED_SOURCE
namespace
{
lv_color_t studio_color(const char *hex)
{
    return lv_color_hex(strtoul(hex + 1, nullptr, 16));
}

void activate_studio(ClockView &view, bool active)
{
    if (view.studio_root)
    {
        lv_obj_delete(view.studio_root);
        view.studio_root = nullptr;
    }
    if (!active)
        return;

    const auto &scene = view.ctx.settings.saver_scene;
    view.studio_started_ms = millis();
    view.studio_root = create_clock_face_root(view.screensaver, studio_color(scene.background));
    lv_obj_clear_flag(view.studio_root, LV_OBJ_FLAG_HIDDEN);
    for (uint8_t i = 0; i < scene.count; ++i)
    {
        const auto &layer = scene.layers[i];
        const lv_color_t color = studio_color(layer.color);
        if (layer.kind == SaverKind::Clock || layer.kind == SaverKind::Text)
        {
            static const lv_font_t *const fonts[] = {
                &lv_font_chicago_24, &lv_font_chicago_32, &lv_font_chicago_48};
            lv_obj_t *label = create_clock_face_label(view.studio_root, fonts[layer.size], color);
            lv_obj_set_style_max_width(label, kScreensaverWidth, 0);
            lv_label_set_text(label, layer.kind == SaverKind::Clock ? "--:--" : layer.text);
        }
        else
        {
            static constexpr uint8_t sizes[] = {18, 36, 64};
            lv_obj_t *shape = lv_obj_create(view.studio_root);
            lv_obj_remove_style_all(shape);
            lv_obj_remove_flag(shape, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_remove_flag(shape, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_size(shape, sizes[layer.size], sizes[layer.size]);
            lv_obj_set_style_bg_color(shape, color, 0);
            lv_obj_set_style_bg_opa(shape, LV_OPA_COVER, 0);
            if (layer.kind == SaverKind::Circle)
                lv_obj_set_style_radius(shape, LV_RADIUS_CIRCLE, 0);
        }
    }
}

// Reflect elapsed travel rather than accumulating steps; a slow frame does
// not change speed or let a layer escape the display.
int studio_axis(int available, uint8_t percent, uint32_t travel)
{
    if (available <= 0)
        return 0;
    const int phase = (available * percent / 100 + travel) % (2 * available);
    return phase > available ? 2 * available - phase : phase;
}

void update_studio(ClockView &view, uint32_t now, const DateTime &current)
{
    const auto &scene = view.ctx.settings.saver_scene;
    const uint32_t elapsed = now - view.studio_started_ms;
    char time[8];
    format_configured_time(view.ctx, current, time, sizeof(time));
    for (uint8_t i = 0; i < scene.count; ++i)
    {
        const SaverLayer &layer = scene.layers[i];
        lv_obj_t *item = lv_obj_get_child(view.studio_root, i);
        if (layer.kind == SaverKind::Clock && strcmp(lv_label_get_text(item), time))
            lv_label_set_text(item, time);
    }
    lv_obj_update_layout(view.studio_root);
    for (uint8_t i = 0; i < scene.count; ++i)
    {
        const SaverLayer &layer = scene.layers[i];
        lv_obj_t *item = lv_obj_get_child(view.studio_root, i);
        const uint64_t distance = static_cast<uint64_t>(elapsed) * layer.speed;
        const bool bounce = layer.motion == SaverMotion::Bounce;
        const uint32_t dx = bounce || layer.motion == SaverMotion::Horizontal ? distance / 1000 : 0;
        const uint32_t dy = bounce ? distance * 7 / 10000 :
            layer.motion == SaverMotion::Vertical ? distance / 1000 : 0;
        lv_obj_set_pos(item,
            studio_axis(kScreensaverWidth - lv_obj_get_width(item), layer.x, dx),
            studio_axis(kScreensaverHeight - lv_obj_get_height(item), layer.y, dy));
    }
}
} // namespace
#endif
