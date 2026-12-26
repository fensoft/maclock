#include "view_actions.h"

namespace
{
constexpr size_t kCustomFaceMaxObjects = ProjectContract::MaxObjects;
constexpr size_t kCustomFaceMaxJsonBytes = ProjectContract::MaxBytes;
constexpr size_t kCustomFaceMaxDynamicTexts = ProjectContract::MaxTexts;
constexpr size_t kCustomFaceMaxDynamicImages = ProjectContract::MaxImages;

static bool ensure_custom_face_storage(ClockView &view)
{
    if (view.custom_texts && view.custom_images && view.custom_visibility)
        return true;
    view.custom_texts = static_cast<CustomFaceDynamicText *>(
        heap_caps_calloc(kCustomFaceMaxDynamicTexts,
            sizeof(CustomFaceDynamicText), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    view.custom_images = static_cast<CustomFaceDynamicImage *>(
        heap_caps_calloc(kCustomFaceMaxDynamicImages,
            sizeof(CustomFaceDynamicImage), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    view.custom_visibility = static_cast<CustomFaceVisibility *>(
        heap_caps_calloc(kCustomFaceMaxObjects,
            sizeof(CustomFaceVisibility), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (view.custom_texts && view.custom_images && view.custom_visibility)
        return true;
    heap_caps_free(view.custom_texts);
    heap_caps_free(view.custom_images);
    heap_caps_free(view.custom_visibility);
    view.custom_texts = nullptr;
    view.custom_images = nullptr;
    view.custom_visibility = nullptr;
    return false;
}

static void flip_scale_y_animation(void *object, int32_t scale)
{
    lv_obj_set_style_transform_scale_y(
        static_cast<lv_obj_t *>(object), scale, 0);
}

static uint32_t custom_flip_collapse_duration(UiContext &ctx)
{
    return ctx.settings.face_customization.flip_speed == FlipAnimationSpeed::Slow ? 260 :
        ctx.settings.face_customization.flip_speed == FlipAnimationSpeed::Fast ? 100 : 170;
}

static uint32_t custom_flip_expand_duration(FlipAnimationSpeed speed)
{
    return speed == FlipAnimationSpeed::Slow ? 320 :
        speed == FlipAnimationSpeed::Fast ? 130 : 210;
}

static uint32_t custom_odometer_duration(UiContext &ctx)
{
    return ctx.settings.face_customization.flip_speed == FlipAnimationSpeed::Slow ? 480 :
        ctx.settings.face_customization.flip_speed == FlipAnimationSpeed::Fast ? 160 : 320;
}

static uint32_t custom_colon_blink_period(UiContext &ctx)
{
    return ctx.settings.face_customization.colon_blink == ColonBlinkInterval::HalfSecond
        ? 500 : 1000;
}

static uint32_t custom_second_refresh_interval(UiContext &ctx);
static uint32_t custom_elapsed_in_second(const ClockRenderSnapshot &snapshot);

static bool custom_colon_visible(UiContext &ctx, const ClockRenderSnapshot &snapshot)
{
    if (ctx.settings.face_customization.colon_blink == ColonBlinkInterval::None)
        return true;
    if (ctx.settings.face_customization.colon_blink == ColonBlinkInterval::OneSecond)
        return snapshot.current.unixtime() % 2;
    return (custom_elapsed_in_second(snapshot) /
        custom_colon_blink_period(ctx)) % 2;
}

static uint32_t custom_face_refresh_interval(UiContext &ctx)
{
    if (ctx.settings.face_customization.colon_blink == ColonBlinkInterval::None)
        return custom_second_refresh_interval(ctx);
    const uint32_t blink = custom_colon_blink_period(ctx);
    const uint32_t seconds = custom_second_refresh_interval(ctx);
    return blink < seconds ? blink : seconds;
}

static int16_t custom_text_width(const lv_font_t *font, const char *text)
{
    int16_t width = 0;
    for (const char *cursor = text; *cursor; ++cursor)
        width += lv_font_get_glyph_width(font,
            static_cast<uint8_t>(*cursor),
            static_cast<uint8_t>(cursor[1]));
    return width;
}

static bool custom_face_localize_template(UiContext &ctx,
    const char *source, JsonObjectConst translations,
    char *destination, size_t destination_size)
{
    static_assert(sizeof(face_render::Variant::program) == ProjectContract::FaceTextCapacity);
    return ProjectContract::localize(source, translations, ctx.settings.language, false,
                                     destination, destination_size);
}

static void set_face_visibility(lv_obj_t *object, bool visible)
{
    if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN) == visible)
    {
        if (visible)
            lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
}

static void set_face_opacity(lv_obj_t *object, lv_opa_t opacity)
{
    if (lv_obj_get_style_opa(object, LV_PART_MAIN) != opacity)
        lv_obj_set_style_opa(object, opacity, 0);
}

static bool render_custom_text(UiContext &ctx,
    lv_obj_t *parent, CustomFaceDynamicText &state,
    const char *text, const ClockRenderSnapshot &snapshot)
{
    const bool initialized = state.part_count != 0;
    uint8_t colon_count = 0;
    for (const char *cursor = text; *cursor; ++cursor)
        if (*cursor == ':') ++colon_count;
    if (state.blink_colons && colon_count > 2)
        return false;
    const uint8_t required_parts = state.blink_colons
        ? static_cast<uint8_t>(1 + 2 * colon_count) : 1;
    if (required_parts > sizeof(state.parts) / sizeof(state.parts[0]))
        return false;
    state.active_parts = required_parts;
    while (state.part_count < required_parts)
    {
        lv_obj_t *part = create_clock_face_label(parent, state.font, state.stroke);
        // A later random variant may require more label parts. Keep the
        // parts together below project layers created after the text.
        if (initialized) lv_obj_move_to_index(part, lv_obj_get_index(state.parts[state.part_count - 1]) + 1);
        lv_label_set_long_mode(part, LV_LABEL_LONG_CLIP);
        state.parts[state.part_count++] = part;
    }

    if (!state.blink_colons)
    {
        lv_obj_t *part = state.parts[0];
        if (!initialized || state.variant_count)
        {
            lv_obj_set_pos(part, state.x, state.y);
            lv_obj_set_width(part, state.width);
            lv_obj_set_style_text_align(part, state.align, 0);
        }
        if (strcmp(lv_label_get_text(part), text))
            lv_label_set_text(part, text);
        return true;
    }

    const int16_t total_width = custom_text_width(state.font, text);
    int16_t cursor_x = state.align == LV_TEXT_ALIGN_RIGHT
        ? state.width - total_width : state.align == LV_TEXT_ALIGN_CENTER
        ? (state.width - total_width) / 2 : 0;
    const char *segment_start = text;
    uint8_t part_index = 0;
    for (const char *cursor = text;; ++cursor)
    {
        if (*cursor != ':' && *cursor != '\0')
            continue;
        char segment[64] = {};
        const size_t segment_length = min(
            static_cast<size_t>(cursor - segment_start), sizeof(segment) - 1);
        memcpy(segment, segment_start, segment_length);
        const int16_t segment_width = custom_text_width(state.font, segment);
        lv_obj_t *part = state.parts[part_index++];
        if (strcmp(lv_label_get_text(part), segment))
            lv_label_set_text(part, segment);
        lv_obj_set_pos(part, state.x + cursor_x, state.y);
        lv_obj_set_width(part, segment_width);
        lv_obj_set_style_text_align(part, LV_TEXT_ALIGN_LEFT, 0);
        lv_obj_set_style_opa(part, LV_OPA_COVER, 0);
        cursor_x += segment_width;
        if (*cursor == '\0')
            break;

        const int16_t colon_width = custom_text_width(state.font, ":");
        lv_obj_t *colon = state.parts[part_index++];
        if (strcmp(lv_label_get_text(colon), ":"))
            lv_label_set_text(colon, ":");
        lv_obj_set_pos(colon, state.x + cursor_x, state.y);
        lv_obj_set_width(colon, colon_width);
        lv_obj_set_style_text_align(colon, LV_TEXT_ALIGN_LEFT, 0);
        set_face_opacity(colon,
            custom_colon_visible(ctx, snapshot) ? LV_OPA_COVER : LV_OPA_TRANSP);
        cursor_x += colon_width;
        segment_start = cursor + 1;
    }
    return true;
}

static uint32_t custom_second_refresh_interval(UiContext &ctx)
{
    return ctx.settings.face_customization.continuous_seconds ? 20 : 1000;
}

static uint32_t custom_elapsed_in_second(const ClockRenderSnapshot &snapshot)
{
    static uint32_t observed_epoch = UINT32_MAX;
    static uint32_t second_started_ms = 0;
    const uint32_t now_ms = millis();
    const uint32_t epoch = snapshot.current.unixtime();
    if (epoch != observed_epoch)
    {
        observed_epoch = epoch;
        second_started_ms = now_ms;
    }
    const uint32_t raw_elapsed = now_ms - second_started_ms;
    return raw_elapsed > 999 ? 999 : raw_elapsed;
}

static float custom_precise_second(UiContext &ctx, const ClockRenderSnapshot &snapshot)
{
    const uint32_t interval = custom_second_refresh_interval(ctx);
    const uint32_t elapsed = custom_elapsed_in_second(snapshot);
    const float fraction = interval >= 1000 ? 0.0f :
        (elapsed / interval) * interval / 1000.0f;
    return snapshot.current.second() + fraction;
}

static void custom_flip_expand_completed(lv_anim_t *animation)
{
    FlipCardAnimation *state = static_cast<FlipCardAnimation *>(
        lv_anim_get_user_data(animation));
    if (!state) return;
    strlcpy(state->displayed, state->pending, sizeof(state->displayed));
    lv_label_set_text(state->top_label, state->displayed);
    lv_label_set_text(state->bottom_label, state->displayed);
    lv_obj_set_style_transform_scale_y(state->bottom_flap, LV_SCALE_NONE, 0);
    lv_obj_add_flag(state->bottom_flap, LV_OBJ_FLAG_HIDDEN);
    state->animating = false;
}

static void custom_flip_collapse_completed(lv_anim_t *animation)
{
    FlipCardAnimation *state = static_cast<FlipCardAnimation *>(
        lv_anim_get_user_data(animation));
    if (!state) return;
    lv_obj_add_flag(state->top_flap, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(state->bottom_flap_label, state->pending);
    lv_obj_clear_flag(state->bottom_flap, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(state->bottom_flap);
    lv_anim_t expand;
    lv_anim_init(&expand);
    lv_anim_set_var(&expand, state->bottom_flap);
    lv_anim_set_exec_cb(&expand, flip_scale_y_animation);
    lv_anim_set_values(&expand, 12, LV_SCALE_NONE);
    lv_anim_set_duration(&expand, custom_flip_expand_duration(*state->speed));
    lv_anim_set_path_cb(&expand, lv_anim_path_ease_out);
    lv_anim_set_user_data(&expand, state);
    lv_anim_set_completed_cb(&expand, custom_flip_expand_completed);
    lv_anim_start(&expand);
}

static void update_flip_card(UiContext &ctx, FlipCardAnimation &state, const char *value)
{
    if (!state.initialized)
    {
        strlcpy(state.displayed, value, sizeof(state.displayed));
        strlcpy(state.pending, value, sizeof(state.pending));
        for (lv_obj_t *label : {state.top_label, state.bottom_label,
             state.top_flap_label, state.bottom_flap_label})
            lv_label_set_text(label, value);
        state.initialized = true;
        return;
    }
    if (state.animating || !strcmp(value, state.displayed))
        return;
    strlcpy(state.pending, value, sizeof(state.pending));
    lv_label_set_text(state.top_label, state.pending);
    lv_label_set_text(state.bottom_label, state.displayed);
    lv_label_set_text(state.top_flap_label, state.displayed);
    lv_label_set_text(state.bottom_flap_label, state.pending);
    lv_obj_set_style_transform_scale_y(state.top_flap, LV_SCALE_NONE, 0);
    lv_obj_set_style_transform_scale_y(state.bottom_flap, 12, 0);
    lv_obj_clear_flag(state.top_flap, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(state.bottom_flap, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(state.top_flap);
    state.speed = &ctx.settings.face_customization.flip_speed;
    state.animating = true;
    lv_anim_t collapse;
    lv_anim_init(&collapse);
    lv_anim_set_var(&collapse, state.top_flap);
    lv_anim_set_exec_cb(&collapse, flip_scale_y_animation);
    lv_anim_set_values(&collapse, LV_SCALE_NONE, 12);
    lv_anim_set_duration(&collapse, custom_flip_collapse_duration(ctx));
    lv_anim_set_path_cb(&collapse, lv_anim_path_ease_in);
    lv_anim_set_user_data(&collapse, &state);
    lv_anim_set_completed_cb(&collapse, custom_flip_collapse_completed);
    lv_anim_start(&collapse);
}

static bool custom_face_name_valid(const char *name)
{
    if (!name || !name[0])
        return false;
    for (const char *cursor = name; *cursor; ++cursor)
    {
        const char value = *cursor;
        if (!((value >= 'a' && value <= 'z') ||
              (value >= '0' && value <= '9') ||
              value == '_' || value == '-'))
            return false;
    }
    return true;
}

static const lv_font_t *custom_face_font(const char *name)
{
    if (!name || !name[0] || !strcmp(name, "lv_font_chicago_8"))
        return &lv_font_chicago_8;
    if (!strcmp(name, "lv_font_chicago_24")) return &lv_font_chicago_24;
    if (!strcmp(name, "lv_font_chicago_32")) return &lv_font_chicago_32;
    if (!strcmp(name, "lv_font_chicago_48")) return &lv_font_chicago_48;
    if (!strcmp(name, "lv_font_chicago_digits_6")) return &lv_font_chicago_digits_6;
    if (!strcmp(name, "lv_font_chicago_digits_10")) return &lv_font_chicago_digits_10;
    if (!strcmp(name, "lv_font_chicago_digits_40")) return &lv_font_chicago_digits_40;
    if (!strcmp(name, "lv_font_chicago_digits_56")) return &lv_font_chicago_digits_56;
    if (!strcmp(name, "lv_font_seven_segment_24")) return &lv_font_seven_segment_24;
    if (!strcmp(name, "lv_font_seven_segment_48")) return &lv_font_seven_segment_48;
    if (!strcmp(name, "lv_font_seven_segment_64")) return &lv_font_seven_segment_64;
    if (!strcmp(name, "lv_font_seven_segment_80")) return &lv_font_seven_segment_80;
    if (!strcmp(name, "lv_font_seven_segment_96")) return &lv_font_seven_segment_96;
    return nullptr;
}

static bool custom_face_color(const char *source, lv_color_t &color)
{
    if (!source || source[0] != '#')
        return false;
    if (strlen(source) == 4)
    {
        const char digits[] = {source[1], source[1], source[2], source[2], source[3], source[3], '\0'};
        char *end = nullptr;
        const unsigned long value = strtoul(digits, &end, 16);
        if (!end || *end)
            return false;
        color = lv_color_hex(value);
        return true;
    }
    char *end = nullptr;
    const unsigned long value = strtoul(source + 1, &end, 16);
    if (!end || *end || strlen(source) != 7)
        return false;
    color = lv_color_hex(value);
    return true;
}

static void custom_face_error(ClockView &view, const char *message)
{
    if (view.custom_face)
        lv_obj_clean(view.custom_face);
    lv_obj_set_style_bg_color(view.custom_face, lv_color_black(), 0);
    view.custom_error = create_clock_face_label(
        view.custom_face, &lv_font_chicago_8, lv_color_white());
    lv_obj_set_width(view.custom_error, 280);
    lv_obj_set_style_text_align(view.custom_error, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text_fmt(
        view.custom_error, tr("Clock Face Error\n%s"), tr(message));
    lv_obj_center(view.custom_error);
    view.custom_loaded = false;
}

static lv_obj_t *create_custom_flip_half(
    lv_obj_t *card, int16_t y, int16_t width, int16_t height,
    bool bottom, lv_obj_t **label)
{
    lv_obj_t *half = lv_obj_create(card);
    lv_obj_remove_style_all(half);
    lv_obj_remove_flag(half, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(half, 2, y);
    lv_obj_set_size(half, width - 4, height);
    lv_obj_set_style_bg_color(half,
        bottom ? lv_color_hex(0x101010) : lv_color_hex(0x1d1d1d), 0);
    lv_obj_set_style_bg_opa(half, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(half, lv_color_hex(0x090909), 0);
    lv_obj_set_style_border_width(half, 1, 0);
    lv_obj_set_style_radius(half, 3, 0);
    *label = create_clock_face_label(half, &lv_font_chicago_48, lv_color_white());
    lv_obj_set_width(*label, lv_pct(100));
    return half;
}

static lv_obj_t *create_custom_flip_flap(
    lv_obj_t *card, int16_t y, int16_t width, int16_t height,
    bool bottom, lv_obj_t **label)
{
    lv_obj_t *flap = create_custom_flip_half(
        card, y, width, height, bottom, label);
    lv_obj_set_style_transform_pivot_x(flap, (width - 4) / 2, 0);
    lv_obj_set_style_transform_pivot_y(flap, bottom ? 0 : height, 0);
    lv_obj_set_style_transform_scale_y(flap, LV_SCALE_NONE, 0);
    lv_obj_add_flag(flap, LV_OBJ_FLAG_HIDDEN);
    return flap;
}

static void create_custom_flip_card(
    CustomFaceWidget &widget, uint8_t index, int16_t x, int16_t width)
{
    FlipCardAnimation &state = widget.flip_cards[index];
    const int16_t half_height = (widget.height - 6) / 2;
    const int16_t bottom_y = 4 + half_height;
    state.card = lv_obj_create(widget.root);
    lv_obj_remove_style_all(state.card);
    lv_obj_remove_flag(state.card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(state.card, x, 0);
    lv_obj_set_size(state.card, width, widget.height);
    lv_obj_set_style_bg_color(state.card, lv_color_hex(0x55544e), 0);
    lv_obj_set_style_bg_opa(state.card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(state.card, lv_color_hex(0x77766e), 0);
    lv_obj_set_style_border_width(state.card, 1, 0);
    lv_obj_set_style_radius(state.card, 6, 0);
    state.top_panel = create_custom_flip_half(
        state.card, 2, width, half_height, false, &state.top_label);
    state.bottom_panel = create_custom_flip_half(
        state.card, bottom_y, width, half_height, true, &state.bottom_label);
    state.top_flap = create_custom_flip_flap(
        state.card, 2, width, half_height, false, &state.top_flap_label);
    state.bottom_flap = create_custom_flip_flap(
        state.card, bottom_y, width, half_height, true, &state.bottom_flap_label);
    const int16_t label_y = (widget.height -
        static_cast<int16_t>(lv_font_get_line_height(&lv_font_chicago_48))) / 2 - 4;
    lv_obj_set_y(state.top_label, label_y);
    lv_obj_set_y(state.top_flap_label, label_y);
    lv_obj_set_y(state.bottom_label, label_y - bottom_y);
    lv_obj_set_y(state.bottom_flap_label, label_y - bottom_y);
}

static void custom_widget_set_text(UiContext &ctx,
    CustomFaceWidget &widget, const char *text, bool initial)
{
    if (!initial && !strcmp(widget.displayed, text))
        return;
    if (widget.type == CustomFaceWidgetType::Flip)
    {
        if (initial)
        {
            widget.character_count = min(strlen(text),
                sizeof(widget.flip_cards) / sizeof(widget.flip_cards[0]));
            const int16_t cell_width = widget.character_count
                ? widget.width / widget.character_count : widget.width;
            for (uint8_t i = 0; i < widget.character_count; ++i)
                create_custom_flip_card(widget, i, i * cell_width, cell_width);
        }
        for (uint8_t i = 0; i < widget.character_count && text[i]; ++i)
        {
            char digit[2] = {text[i], '\0'};
            update_flip_card(ctx, widget.flip_cards[i], digit);
        }
        strlcpy(widget.displayed, text, sizeof(widget.displayed));
        return;
    }
    if (initial)
    {
        widget.character_count = min(
            strlen(text), sizeof(widget.current) / sizeof(widget.current[0]));
        const int16_t cell_width =
            widget.character_count ? widget.width / widget.character_count : widget.width;
        widget.text_y = (widget.height -
            static_cast<int16_t>(lv_font_get_line_height(widget.font))) / 2 - 4 +
            (widget.type == CustomFaceWidgetType::Odometer ? 2 : 0);
        for (uint8_t i = 0; i < widget.character_count; ++i)
        {
            char digit[2] = {text[i], '\0'};
            int16_t label_x = i * cell_width;
            int16_t label_width = cell_width;
            lv_obj_t *label_parent = widget.root;
            if (widget.type == CustomFaceWidgetType::Odometer &&
                isdigit(static_cast<unsigned char>(text[i])))
            {
                const int16_t window_width = cell_width - 2;
                const int16_t window_x =
                    label_x + (cell_width - window_width) / 2;
                lv_obj_t *window = lv_obj_create(widget.root);
                lv_obj_remove_style_all(window);
                lv_obj_remove_flag(window, LV_OBJ_FLAG_SCROLLABLE);
                lv_obj_clear_flag(window, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
                lv_obj_set_size(window, window_width, widget.height);
                lv_obj_set_pos(window, window_x, 0);
                lv_obj_set_style_border_color(window, widget.stroke, 0);
                lv_obj_set_style_border_width(window, 1, 0);
                lv_obj_set_style_radius(window, 2, 0);
                label_parent = window;
                label_x = 0;
                label_width = window_width;
            }
            widget.current[i] = create_clock_face_label(
                label_parent, widget.font, lv_color_white());
            widget.next[i] = create_clock_face_label(
                label_parent, widget.font, lv_color_white());
            for (lv_obj_t *label : {widget.current[i], widget.next[i]})
            {
                lv_obj_set_pos(label, label_x, widget.text_y);
                lv_obj_set_size(label, label_width, widget.height);
                lv_obj_set_style_text_align(label, widget.align, 0);
                lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
            }
            lv_label_set_text(widget.current[i], digit);
            lv_obj_set_y(widget.next[i], widget.text_y + widget.height);
        }
        strlcpy(widget.displayed, text, sizeof(widget.displayed));
        return;
    }
    for (uint8_t i = 0; i < widget.character_count && text[i]; ++i)
    {
        if (widget.displayed[i] == text[i])
            continue;
        char digit[2] = {text[i], '\0'};
        lv_anim_delete(widget.current[i], nullptr);
        lv_anim_delete(widget.next[i], nullptr);
        lv_label_set_text(widget.next[i], digit);
        lv_obj_set_y(widget.next[i], widget.text_y + widget.height);
        for (lv_obj_t *label : {widget.current[i], widget.next[i]})
        {
            lv_anim_t animation;
            lv_anim_init(&animation);
            lv_anim_set_var(&animation, label);
            lv_anim_set_values(&animation,
                label == widget.current[i] ? widget.text_y : widget.text_y + widget.height,
                label == widget.current[i] ? widget.text_y - widget.height : widget.text_y);
            lv_anim_set_duration(&animation,
                widget.type == CustomFaceWidgetType::Flip ? 180 :
                custom_odometer_duration(ctx));
            lv_anim_set_exec_cb(&animation, [](void *object, int32_t value) {
                lv_obj_set_y(static_cast<lv_obj_t *>(object), value);
            });
            lv_anim_start(&animation);
        }
        lv_obj_t *swap = widget.current[i];
        widget.current[i] = widget.next[i];
        widget.next[i] = swap;
    }
    strlcpy(widget.displayed, text, sizeof(widget.displayed));
}

static bool custom_face_expand(UiContext &ctx,
    const char *source, const ClockRenderSnapshot &snapshot,
    char *destination, size_t destination_size)
{
    if (!source || !destination || !destination_size)
        return false;
    const DateTime &now = snapshot.current;
    char time[12];
    format_configured_time(ctx, now, time, sizeof(time));
    if (ctx.settings.time_format.show_seconds)
    {
        const size_t length = strlen(time);
        snprintf(time + length, sizeof(time) - length, ":%02u", now.second());
    }
    const uint8_t hour = configured_display_hour(ctx, now.hour());
    const char *value = source;
    size_t length = 0;
    while (*value && length + 1 < destination_size)
    {
        if (*value != '{')
        {
            destination[length++] = *value++;
            continue;
        }
        const auto key = static_cast<face_render::Key>(value[1]);
        const char *replacement = nullptr;
        char buffer[32] = {};
        if (key >= face_render::Key::Mqtt1 && key <= face_render::Key::Mqtt6)
            replacement = ctx.app.mqtt().variable(unsigned(key) - unsigned(face_render::Key::Mqtt1));
        else if (key == face_render::Key::Time)
            replacement = time;
        else if (key == face_render::Key::TimeMin)
        {
            format_configured_time(ctx, now, buffer, sizeof(buffer));
            replacement = buffer;
        }
        else if (key == face_render::Key::TimeSeconds)
        {
            snprintf(buffer, sizeof(buffer), "%02u:%02u:%02u", hour, now.minute(), now.second());
            replacement = buffer;
        }
        else if (key == face_render::Key::Minute)
        {
            snprintf(buffer, sizeof(buffer), "%02u", now.minute()); replacement = buffer;
        }
        else if (key == face_render::Key::MinuteTens)
        { snprintf(buffer, sizeof(buffer), "%02u", now.minute()); buffer[1] = '\0'; replacement = buffer; }
        else if (key == face_render::Key::MinuteOnes)
        { snprintf(buffer, sizeof(buffer), "%02u", now.minute()); buffer[0] = buffer[1]; buffer[1] = '\0'; replacement = buffer; }
        else if (key == face_render::Key::Second)
        {
            snprintf(buffer, sizeof(buffer), "%02u", now.second()); replacement = buffer;
        }
        else if (key == face_render::Key::SecondTens)
        { snprintf(buffer, sizeof(buffer), "%02u", now.second()); buffer[1] = '\0'; replacement = buffer; }
        else if (key == face_render::Key::SecondOnes)
        { snprintf(buffer, sizeof(buffer), "%02u", now.second()); buffer[0] = buffer[1]; buffer[1] = '\0'; replacement = buffer; }
        else if (key == face_render::Key::Hour)
        {
            snprintf(buffer, sizeof(buffer), "%02u", hour); replacement = buffer;
        }
        else if (key == face_render::Key::HourTens)
        { snprintf(buffer, sizeof(buffer), "%02u", hour); buffer[1] = '\0'; replacement = buffer; }
        else if (key == face_render::Key::HourOnes)
        { snprintf(buffer, sizeof(buffer), "%02u", hour); buffer[0] = buffer[1]; buffer[1] = '\0'; replacement = buffer; }
        else if (key == face_render::Key::Meridiem)
            replacement = configured_meridiem(now.hour());
        else if (key == face_render::Key::Date)
        {
            format_display_date(ctx, now, buffer, sizeof(buffer)); replacement = buffer;
        }
        else if (key == face_render::Key::Newline)
            replacement = "\n";
        else if (key == face_render::Key::City)
            replacement = snapshot.online.city;
        else if (key == face_render::Key::Weather)
        {
            if (snapshot.online.forecast_valid)
            {
                replacement = snapshot.online.weather_code <= 1 ? tr("Sunny") :
                    (snapshot.online.weather_code <= 3 ||
                     snapshot.online.weather_code == 45 ||
                     snapshot.online.weather_code == 48) ? tr("Cloudy") :
                    tr("Rainy");
            }
            else if (snapshot.sensor.valid)
            {
                replacement = snapshot.sensor.condition == WeatherCondition::Sunny ? tr("Sunny") :
                    snapshot.sensor.condition == WeatherCondition::Rainy ? tr("Rainy") :
                    tr("Cloudy");
            }
            else replacement = "--";
        }
        else if (key == face_render::Key::WeatherAsset)
        {
            if (snapshot.online.forecast_valid)
            {
                replacement = snapshot.online.weather_code <= 1 ? "sunny" :
                    (snapshot.online.weather_code <= 3 ||
                     snapshot.online.weather_code == 45 ||
                     snapshot.online.weather_code == 48) ? "cloudy" : "rainy";
            }
            else
            {
                replacement = snapshot.sensor.condition == WeatherCondition::Sunny ? "sunny" :
                    snapshot.sensor.condition == WeatherCondition::Rainy ? "rainy" : "cloudy";
            }
        }
        else if (key == face_render::Key::WeekdayShort)
        {
            static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
            replacement = tr(weekdays[now.dayOfTheWeek() % 7]);
        }
        else if (key == face_render::Key::InternalTemp)
        {
            snprintf(buffer, sizeof(buffer), "%.1f", snapshot.sensor.valid ? snapshot.sensor.temperature : 0.0f); replacement = buffer;
        }
        else if (key == face_render::Key::ExternalTemp)
        {
            snprintf(buffer, sizeof(buffer), "%.1f", snapshot.online.current_temperature); replacement = buffer;
        }
        else if (key == face_render::Key::TimerRemaining)
            replacement = snapshot.timer_active ? snapshot.timer_remaining : "--:--";
        else if (key == face_render::Key::TemperatureUnit)
            replacement = ctx.settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
                ? "\xC2\xB0" "F" : "\xC2\xB0" "C";
        else if (key == face_render::Key::ExternalMin)
        {
            snprintf(buffer, sizeof(buffer), "%.0f", snapshot.online.minimum_temperature); replacement = buffer;
        }
        else if (key == face_render::Key::ExternalMax)
        {
            snprintf(buffer, sizeof(buffer), "%.0f", snapshot.online.maximum_temperature); replacement = buffer;
        }
        else
            replacement = "";
        const size_t replacement_length = strlen(replacement);
        if (length + replacement_length >= destination_size)
            return false;
        memcpy(destination + length, replacement, replacement_length);
        length += replacement_length;
        value += 2;
    }
    destination[length] = '\0';
    return !*value;
}

static bool custom_face_visible(UiContext &ctx,
    face_render::Condition condition, const ClockRenderSnapshot &snapshot)
{
    using namespace face_render;
    uint8_t flags = Rtc;
    if (snapshot.sensor.valid || snapshot.online.forecast_valid) flags |= Weather;
    if (snapshot.online.connected) flags |= Wifi;
    if (snapshot.timer_active) flags |= Timer;
    if (snapshot.alarm_indicator) flags |= Alarm;
    if (ctx.settings.time_format.show_seconds) flags |= Seconds;
    if (((condition.required | condition.forbidden) & Floppy) &&
        digitalRead(GPIO_FLOPPY) == LOW) flags |= Floppy;
    return condition.matches(flags);
}

static void update_custom_line(UiContext &ctx,
    CustomFaceDynamicLine &line, const ClockRenderSnapshot &snapshot)
{
    const DateTime &now = snapshot.current;
    const float precise_second = custom_precise_second(ctx, snapshot);
    float value = line.fixed_angle;
    if (line.hand == face_render::Key::Hour)
        value = (now.hour() % 12) + now.minute() / 60.0f +
            precise_second / 3600.0f;
    else if (line.hand == face_render::Key::Minute)
        value = now.minute() + precise_second / 60.0f;
    else if (line.hand == face_render::Key::Second)
        value = precise_second;
    if (line.rotation == INT32_MIN)
    {
        line.points[0] = {line.length, line.length};
        line.points[1] = {line.length, 0};
        lv_line_set_points(line.object, line.points, 2);
        lv_obj_set_size(line.object, line.length * 2, line.length * 2);
        lv_obj_set_pos(line.object, line.x - line.length, line.y - line.length);
        lv_obj_set_style_transform_pivot_x(line.object, line.length, 0);
        lv_obj_set_style_transform_pivot_y(line.object, line.length, 0);
    }
    const int32_t rotation = static_cast<int32_t>(lroundf(value / line.maximum * 3600.0f));
    if (face_render::changed(line.rotation, rotation))
        lv_obj_set_style_transform_rotation(line.object, rotation, 0);
}
}

bool custom_face_visible(UiContext &ctx, const char *expression, const ClockRenderSnapshot &snapshot)
{
    return custom_face_visible(ctx, face_render::condition(expression), snapshot);
}

bool ClockView::showCustomFace(const ClockRenderSnapshot &snapshot)
{
    const char *name = ctx.app.displayFace();
    if (!custom_face_name_valid(name))
        return false;
    if (!custom_face)
    {
        custom_face = create_clock_face_root(lv_screen_active(), lv_color_black());
        custom_loaded_name[0] = '\0';
    }
    if (!ensure_custom_face_storage(*this))
    {
        custom_face_error(*this, "Not enough memory");
        lv_obj_clear_flag(custom_face, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(custom_face);
        return true;
    }
    if (strcmp(custom_loaded_name, name))
    {
        lv_obj_clean(custom_face);
        custom_loaded = false;
        custom_widget_count = 0;
        custom_line_count = 0;
        custom_seconds_hand = false;
        custom_line_ms = 0;
        for (size_t i = 0; i < custom_text_count; ++i)
            heap_caps_free(custom_texts[i].variants);
        custom_text_count = 0;
        custom_image_count = 0;
        custom_visibility_count = 0;
        custom_tap_count = 0;
        custom_motion_count = 0;
        custom_sprite_count = 0;
        custom_random_interval_seconds = 0;
        custom_random_bucket = 0;
        custom_loaded_name[0] = '\0';
        const String path = String("/clockface/") + name + "/clockface.json";
        File file = LittleFS.open(path.c_str(), "r");
        if (!file || file.size() > kCustomFaceMaxJsonBytes)
        {
            custom_face_error(*this, "Project missing");
        }
        else
        {
            JsonDocument document;
            const size_t bytes = file.size();
            const DeserializationError error = deserializeJson(document, file);
            file.close();
            JsonArrayConst objects = document["objects"];
            JsonObjectConst translations = document["translations"];
            if (error || !ProjectContract::valid(document, false, bytes, ctx.settings.language))
            {
                custom_face_error(*this, "Invalid project");
            }
            else
            {
                lv_color_t background;
                if (!custom_face_color(document["background"] | "#000000", background))
                    background = lv_color_black();
                lv_obj_set_style_bg_color(custom_face, background, 0);
                bool valid = true;
                size_t object_index = 0;
                const uint32_t random_interval =
                    document["random_interval_seconds"] | 60;
                for (JsonObjectConst item : objects)
                {
                    const char *visible_if = item["visible_if"] | "";
                    const char *type = item["type"] | "";
                    const int16_t x = item["x"] | 0;
                    const int16_t y = item["y"] | 0;
                    const int16_t width = item["width"] | 0;
                    const int16_t height = item["height"] | 0;
                    if ((!strcmp(type, "line") &&
                         (abs(width) > 304 || abs(height) > 224)) ||
                        (strcmp(type, "line") &&
                         (width < 0 || height < 0 || width > 304 || height > 224)))
                    { valid = false; break; }
                    lv_color_t stroke;
                    if (!custom_face_color(item["stroke"] | "#000000", stroke))
                        stroke = lv_color_black();
                    lv_color_t fill;
                    const char *fill_text = item["fill"] | "transparent";
                    const bool filled = strcmp(fill_text, "transparent") != 0 && custom_face_color(fill_text, fill);
                    const int16_t stroke_width = item["stroke_width"] | 1;
                    const int16_t border_radius = item["border_radius"] |
                        (!strcmp(type, "circle") ? LV_RADIUS_CIRCLE :
                          !strcmp(type, "odometer_background") ||
                          !strcmp(type, "odometer") ? 6 : 0);
                    lv_obj_t *object = nullptr;
                    if (!strcmp(type, "rectangle") || !strcmp(type, "circle") || !strcmp(type, "odometer_background") || !strcmp(type, "flip_background"))
                    {
                        object = lv_obj_create(custom_face);
                        lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
                        lv_obj_set_pos(object, x, y);
                        lv_obj_set_size(object, width, height);
                        lv_obj_set_style_bg_opa(object, filled ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
                        if (filled) lv_obj_set_style_bg_color(object, fill, 0);
                        lv_obj_set_style_border_color(object, stroke, 0);
                        lv_obj_set_style_border_width(object, stroke_width, 0);
                        lv_obj_set_style_radius(object, border_radius, 0);
                    }
                    else if (!strcmp(type, "line"))
                    {
                        object = lv_line_create(custom_face);
                        lv_obj_remove_style_all(object);
                        custom_line_points[object_index][0] = {0, 0};
                        char angle[48];
                        char program[64];
                        if (!custom_face_localize_template(ctx, item["angle"] | "", translations,
                                program, sizeof(program)) || !face_render::compile(program) ||
                            !custom_face_expand(ctx, program, snapshot, angle, sizeof(angle)))
                        { valid = false; break; }
                        float value = strtof(angle, nullptr);
                        const float maximum = item["max"].as<float>();
                        if (angle[0] && maximum > 0.0f)
                        {
                            const char *angle_template = item["angle"] | "";
                            const DateTime &now = snapshot.current;
                            const float precise_second = custom_precise_second(ctx, snapshot);
                            if (!strcmp(angle_template, "{hour}"))
                                value = (now.hour() % 12) +
                                    now.minute() / 60.0f +
                                    precise_second / 3600.0f;
                            else if (!strcmp(angle_template, "{minute}"))
                                value = now.minute() + precise_second / 60.0f;
                            else if (!strcmp(angle_template, "{second}"))
                                value = precise_second;
                            const float radians = value / maximum * 6.28318530718f;
                            const float length = abs(height ? height : width);
                            custom_line_points[object_index][1] = {
                                (lv_value_precise_t)lroundf(sinf(radians) * length),
                                (lv_value_precise_t)lroundf(-cosf(radians) * length)};
                        }
                        else
                            custom_line_points[object_index][1] = {width, height};
                        const lv_value_precise_t end_x =
                            custom_line_points[object_index][1].x;
                        const lv_value_precise_t end_y =
                            custom_line_points[object_index][1].y;
                        const lv_value_precise_t min_x =
                            end_x < 0 ? end_x : 0;
                        const lv_value_precise_t min_y =
                            end_y < 0 ? end_y : 0;
                        custom_line_points[object_index][0] = {-min_x, -min_y};
                        custom_line_points[object_index][1] = {
                            end_x - min_x, end_y - min_y};
                        lv_line_set_points(
                            object, custom_line_points[object_index], 2);
                        lv_obj_set_pos(object, x + min_x, y + min_y);
                        lv_obj_set_style_line_color(object, stroke, 0);
                        lv_obj_set_style_line_width(object, stroke_width, 0);
                        const char *angle_template = item["angle"] | "";
                        if (angle_template[0] && maximum > 0.0f &&
                            custom_line_count <
                                sizeof(custom_lines) / sizeof(custom_lines[0]))
                        {
                            CustomFaceDynamicLine &line =
                                custom_lines[custom_line_count++];
                            line = {};
                            line.object = object;
                            line.x = x;
                            line.y = y;
                            line.length = abs(height ? height : width);
                            line.maximum = maximum;
                            if (!strcmp(angle_template, "{second}"))
                                custom_seconds_hand = true;
                            line.hand = !strcmp(angle_template, "{second}") ? face_render::Key::Second :
                                !strcmp(angle_template, "{minute}") ? face_render::Key::Minute :
                                !strcmp(angle_template, "{hour}") ? face_render::Key::Hour :
                                face_render::Key::Unknown;
                            line.fixed_angle = strtof(angle_template, nullptr);
                            update_custom_line(ctx, line, snapshot);
                        }
                    }
                    else if (!strcmp(type, "text"))
                    {
                        if (custom_text_count >=
                            kCustomFaceMaxDynamicTexts)
                        { valid = false; break; }
                        const lv_font_t *font = custom_face_font(item["font_family"] | "lv_font_chicago_8");
                        if (!font) { valid = false; break; }
                        const char *align = item["align"] | "left";
                        CustomFaceDynamicText &dynamic_text =
                            custom_texts[custom_text_count++];
                        dynamic_text = {};
                        dynamic_text.font = font;
                        dynamic_text.stroke = stroke;
                        dynamic_text.x = x;
                        dynamic_text.y = y;
                        dynamic_text.width = width;
                        dynamic_text.align = !strcmp(align, "right")
                            ? LV_TEXT_ALIGN_RIGHT : !strcmp(align, "center")
                            ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT;
                        dynamic_text.visible_if = face_render::condition(visible_if);
                        const JsonArrayConst random = item["random"];
                        const char *template_text = item["template"] | "";
                        const char *face_name = document["name"] | "";
                        const bool blink = ctx.settings.face_customization.colon_blink != ColonBlinkInterval::None &&
                            strcmp(face_name, "Departure Board");
                        if (random.size())
                        {
                            custom_random_interval_seconds = random_interval ? random_interval : 1;
                            custom_random_bucket = snapshot.current.unixtime() / custom_random_interval_seconds;
                            dynamic_text.variants = static_cast<face_render::Variant *>(
                                heap_caps_calloc(random.size(), sizeof(face_render::Variant),
                                    MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
                            if (!dynamic_text.variants) { valid = false; break; }
                            dynamic_text.variant_count = random.size();
                        }
                        face_render::Variant single = {};
                        for (size_t n = 0; n < (random.size() ? random.size() : 1); ++n)
                        {
                            auto &variant = random.size() ? dynamic_text.variants[n] : single;
                            const char *source = random.size() ? (random[n] | template_text) : template_text;
                            if (!custom_face_localize_template(ctx, source, translations,
                                    variant.program, sizeof(variant.program)))
                            { valid = false; break; }
                            variant.blink = blink &&
                                (strstr(variant.program, "{hour}") || strstr(variant.program, "{time}") ||
                                 strstr(variant.program, "{time_min}") || strstr(variant.program, "{time_seconds}"));
                            if (!face_render::compile(variant.program))
                            { valid = false; break; }
                        }
                        if (!valid) break;
                        const auto *selected = face_render::select(dynamic_text.variants,
                            dynamic_text.variant_count, custom_random_bucket);
                        if (!selected) selected = &single;
                        dynamic_text.blink_colons = selected->blink;
                        strlcpy(dynamic_text.template_text, selected->program, sizeof(dynamic_text.template_text));
                        char text[192];
                        if (!custom_face_expand(ctx, dynamic_text.template_text,
                                snapshot, text, sizeof(text)) ||
                            !render_custom_text(ctx, custom_face, dynamic_text,
                                text, snapshot))
                        { valid = false; break; }
                        object = dynamic_text.parts[0];
                    }
                    else if (!strcmp(type, "image"))
                    {
                        char image_template[128];
                        if (!custom_face_localize_template(ctx,
                                item["template"] | item["source"] | "",
                                translations, image_template,
                                sizeof(image_template)))
                        { valid = false; break; }
                        char asset[128];
                        if (!face_render::compile(image_template) ||
                            !custom_face_expand(ctx, image_template, snapshot,
                                asset, sizeof(asset)) || !asset[0] || strchr(asset, '/'))
                        { valid = false; break; }
                        auto &path = custom_image_paths[object_index];
                        if (!face_render::imagePath(path, name, asset) ||
                            !LittleFS.exists(path + 2))
                        { valid = false; break; }
                        JsonObjectConst sprite = item["sprite"];
                        if (!sprite.isNull())
                        {
                            if (custom_sprite_count >= sizeof(custom_sprites) / sizeof(*custom_sprites))
                            { valid = false; break; }
                            auto &state = custom_sprites[custom_sprite_count++];
                            state = {};
                            state.columns = sprite["columns"].as<uint8_t>();
                            state.width = width;
                            state.height = height;
                            for (JsonVariantConst delay : sprite["delays_ms"].as<JsonArrayConst>())
                                state.delays[state.count++] = delay.as<uint16_t>();
                            const unsigned rows = (state.count + state.columns - 1) / state.columns;
                            lv_image_header_t header{};
                            if (lv_image_decoder_get_info(path, &header) != LV_RESULT_OK ||
                                header.w != state.columns * width || header.h != rows * height)
                            { valid = false; break; }
                            // The clipped viewport owns motion and visibility. Moving
                            // the sheet never changes the source or its cache key.
                            object = lv_obj_create(custom_face);
                            lv_obj_remove_style_all(object);
                            lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_remove_flag(object, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
                            state.atlas = lv_image_create(object);
                            lv_image_set_src(state.atlas, path);
                            lv_obj_set_pos(state.atlas, 0, 0);
                        }
                        else
                        {
                            object = lv_image_create(custom_face);
                            lv_image_set_src(object, path);
                        }
                        lv_obj_set_pos(object, x, y);
                        lv_obj_set_size(object, width, height);
                        if (strchr(image_template, '{'))
                        {
                            if (custom_image_count >=
                                kCustomFaceMaxDynamicImages)
                            { valid = false; break; }
                            CustomFaceDynamicImage &image =
                                custom_images[custom_image_count++];
                            image = {};
                            image.object = object;
                            image.path_index = object_index;
                            strlcpy(image.template_text, image_template,
                                sizeof(image.template_text));
                        }
                    }
                    else if (!strcmp(type, "flip") || !strcmp(type, "odometer"))
                    {
                        if (custom_widget_count >=
                            sizeof(custom_widgets) / sizeof(custom_widgets[0]))
                        { valid = false; break; }
                        const lv_font_t *font = custom_face_font(
                            item["font_family"] | "lv_font_chicago_48");
                        if (!font) { valid = false; break; }
                        CustomFaceWidget &widget =
                            custom_widgets[custom_widget_count++];
                        widget = {};
                        widget.type = !strcmp(type, "flip")
                            ? CustomFaceWidgetType::Flip
                            : CustomFaceWidgetType::Odometer;
                        if (!custom_face_localize_template(ctx,
                                item["template"] | "", translations,
                                widget.template_text,
                                sizeof(widget.template_text)))
                        { valid = false; break; }
                        widget.width = width;
                        widget.height = height;
                        widget.root = lv_obj_create(custom_face);
                        lv_obj_remove_style_all(widget.root);
                        lv_obj_remove_flag(widget.root, LV_OBJ_FLAG_SCROLLABLE);
                        lv_obj_set_pos(widget.root, x, y);
                        lv_obj_set_size(widget.root, width, height);
                        lv_obj_set_style_bg_color(widget.root,
                            filled ? fill : widget.type == CustomFaceWidgetType::Flip
                                ? lv_color_hex(0x181818) : lv_color_hex(0x080808), 0);
                        lv_obj_set_style_bg_opa(widget.root,
                            widget.type == CustomFaceWidgetType::Flip ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
                        lv_obj_set_style_border_color(widget.root, stroke, 0);
                        lv_obj_set_style_border_width(widget.root,
                            widget.type == CustomFaceWidgetType::Odometer ||
                            widget.type == CustomFaceWidgetType::Flip
                                ? 0 : stroke_width, 0);
                        lv_obj_set_style_radius(widget.root, border_radius, 0);
                        widget.font = font;
                        widget.stroke = stroke;
                        const char *alignment = item["align"] | "center";
                        widget.align = !strcmp(alignment, "left")
                            ? LV_TEXT_ALIGN_LEFT : !strcmp(alignment, "right")
                            ? LV_TEXT_ALIGN_RIGHT : LV_TEXT_ALIGN_CENTER;
                        char text[64];
                        if (!face_render::compile(widget.template_text) ||
                            !custom_face_expand(ctx, widget.template_text, snapshot, text, sizeof(text)))
                        { valid = false; break; }
                        custom_widget_set_text(ctx, widget, text, true);
                        object = widget.root;
                    }
                    else if (!strcmp(type, "colon"))
                    {
                        if (custom_widget_count >= sizeof(custom_widgets) / sizeof(custom_widgets[0]))
                        { valid = false; break; }
                        CustomFaceWidget &widget = custom_widgets[custom_widget_count++];
                        widget = {};
                        widget.type = CustomFaceWidgetType::Colon;
                        widget.blink = item["blink"].is<bool>()
                            ? item["blink"].as<bool>() : true;
                        widget.root = lv_obj_create(custom_face);
                        lv_obj_remove_style_all(widget.root);
                        lv_obj_remove_flag(widget.root, LV_OBJ_FLAG_SCROLLABLE);
                        lv_obj_set_pos(widget.root, x, y);
                        lv_obj_set_size(widget.root, width, height);
                        for (const int16_t dot_y : {height / 3 - 2, height * 2 / 3 - 2})
                        {
                            lv_obj_t *dot = lv_obj_create(widget.root);
                            lv_obj_remove_style_all(dot);
                            lv_obj_remove_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_size(dot, 4, 4);
                            lv_obj_set_pos(dot, (width - 4) / 2, dot_y);
                            lv_obj_set_style_bg_color(dot, stroke, 0);
                            lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
                            lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
                        }
                        object = widget.root;
                    }
                    else
                    { valid = false; break; }
                    if (const char *action = ProjectContract::tapAction(item["tap_action"]))
                    {
                        if (!custom_taps)
                            custom_taps = static_cast<CustomFaceTap *>(heap_caps_calloc(
                                kCustomFaceMaxObjects, sizeof(CustomFaceTap),
                                MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
                        if (!custom_taps) { valid = false; break; }
                        // ProjectContract limits all layers together to MaxObjects.
                        custom_taps[custom_tap_count++] = {object, {action, x, y, width, height}};
                    }
                    const bool visible = custom_face_visible(ctx, visible_if, snapshot);
                    if (!strcmp(type, "text"))
                    {
                        CustomFaceDynamicText &dynamic_text =
                            custom_texts[custom_text_count - 1];
                        for (size_t i = 0; i < dynamic_text.part_count; ++i)
                        {
                            if (visible)
                                lv_obj_clear_flag(dynamic_text.parts[i], LV_OBJ_FLAG_HIDDEN);
                            else
                                lv_obj_add_flag(dynamic_text.parts[i], LV_OBJ_FLAG_HIDDEN);
                        }
                    }
                    else if (object && visible_if[0])
                    {
                        if (custom_visibility_count >=
                            kCustomFaceMaxObjects)
                        { valid = false; break; }
                        CustomFaceVisibility &visibility =
                            custom_visibility[custom_visibility_count++];
                        visibility.object = object;
                        visibility.expression = face_render::condition(visible_if);
                        if (visible)
                            lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
                        else
                            lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
                    }
                    JsonObjectConst animation = item["animation"];
                    if (!animation.isNull())
                    {
                        if (custom_motion_count >= sizeof(custom_motions) / sizeof(*custom_motions))
                        { valid = false; break; }
                        const char *effect = animation["effect"] | "";
                        auto &motion = custom_motions[custom_motion_count++];
                        motion.object = object;
                        motion.text = !strcmp(type, "text") ? &custom_texts[custom_text_count - 1] : nullptr;
                        motion.period = animation["period_ms"].as<uint16_t>();
                        motion.distance = animation["distance"].as<int16_t>();
                        motion.horizontal = !strcmp(effect, "slide");
                        motion.bounce = !strcmp(effect, "bounce");
                    }
                    ++object_index;
                }
                if (!valid)
                    custom_face_error(*this, "Unsupported layer");
                else
                {
                    strlcpy(custom_loaded_name, name, sizeof(custom_loaded_name));
                    custom_loaded = true;
                    custom_started_ms = custom_last_refresh_ms = millis();
                }
            }
        }
    }
    lv_obj_clear_flag(custom_face, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(custom_face);
    return true;
}

const char *ClockView::tapActionAt(int32_t x, int32_t y) const
{
    if (!custom_loaded || !custom_tap_count || !custom_face ||
        lv_obj_has_flag(custom_face, LV_OBJ_FLAG_HIDDEN))
        return nullptr;
    lv_obj_update_layout(custom_face);
    return face_render::tapActionAt(x, y, custom_tap_count, [&](size_t i) -> face_render::TapTarget {
        const auto &tap = custom_taps[i];
        auto *object = tap.object;
        if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) return {};
        auto bounds = tap.bounds;
        if (lv_obj_check_type(object, &lv_line_class))
        {
            // Rotating hands use a square LVGL canvas. Use the actual endpoints
            // rather than allowing a hand to capture the entire dial.
            lv_area_t area;
            lv_obj_get_coords(object, &area);
            const auto *points = lv_line_get_points(object);
            lv_point_t ends[2];
            for (size_t j = 0; j < 2; ++j)
                ends[j] = {area.x1 + int32_t(points[j].x), area.y1 + int32_t(points[j].y)};
            lv_obj_transform_point_array(object, ends, 2, LV_OBJ_POINT_TRANSFORM_FLAG_NONE);
            const int pad = lv_obj_get_style_line_width(object, LV_PART_MAIN) / 2;
            bounds.x = min(ends[0].x, ends[1].x) - pad;
            bounds.y = min(ends[0].y, ends[1].y) - pad;
            bounds.width = abs(ends[1].x - ends[0].x) + 1 + pad * 2;
            bounds.height = abs(ends[1].y - ends[0].y) + 1 + pad * 2;
        }
        else
        {
            // Use the entire authored box, including split blinking text and
            // transparent zones, offset by the most recently rendered motion.
            bounds.x += lv_obj_get_style_translate_x(object, LV_PART_MAIN);
            bounds.y += lv_obj_get_style_translate_y(object, LV_PART_MAIN);
        }
        return bounds;
    });
}

void ClockView::updateCustomFace(const ClockRenderSnapshot &snapshot)
{
    if (!custom_loaded)
        return;

    // The normal 100 ms snapshot drives motion; no timers survive a rebuild
    // and no new work is scheduled while the display owner is paused.
    const uint32_t elapsed = millis() - custom_started_ms;
    for (size_t i = 0; i < custom_sprite_count; ++i)
    {
        auto &sprite = custom_sprites[i];
        const size_t frame = face_render::spriteFrame(elapsed, sprite.delays, sprite.count);
        if (frame == sprite.frame) continue;
        sprite.frame = frame;
        lv_obj_set_pos(sprite.atlas,
            -int(frame % sprite.columns) * sprite.width,
            -int(frame / sprite.columns) * sprite.height);
    }
    for (size_t i = 0; i < custom_motion_count; ++i)
    {
        const auto &motion = custom_motions[i];
        const int offset = face_render::motionOffset(elapsed, motion.period,
            motion.distance, motion.bounce);
        const size_t count = motion.text ? motion.text->part_count : 1;
        for (size_t part = 0; part < count; ++part)
        {
            lv_obj_t *object = motion.text ? motion.text->parts[part] : motion.object;
            if (motion.horizontal)
            {
                if (lv_obj_get_style_translate_x(object, LV_PART_MAIN) != offset)
                    lv_obj_set_style_translate_x(object, offset, 0);
            }
            else if (lv_obj_get_style_translate_y(object, LV_PART_MAIN) != offset)
                lv_obj_set_style_translate_y(object, offset, 0);
        }
    }

    if (custom_random_interval_seconds)
    {
        const uint32_t bucket = snapshot.current.unixtime() /
            custom_random_interval_seconds;
        if (bucket != custom_random_bucket)
        {
            custom_random_bucket = bucket;
            custom_last_refresh_ms = 0;
            for (size_t i = 0; i < custom_text_count; ++i)
            {
                auto &state = custom_texts[i];
                const auto *selected = face_render::select(state.variants, state.variant_count, bucket);
                if (!selected) continue;
                state.blink_colons = selected->blink;
                strlcpy(state.template_text, selected->program, sizeof(state.template_text));
            }
        }
    }

    if (custom_line_count)
        refreshCustomFaceLines(snapshot);
    if (custom_widget_count)
        refreshCustomFaceWidgets(snapshot);

    for (size_t i = 0; i < custom_visibility_count; ++i)
    {
        CustomFaceVisibility &visibility = custom_visibility[i];
        set_face_visibility(visibility.object,
            custom_face_visible(ctx, visibility.expression, snapshot));
    }

    const uint32_t now = millis();
    if (custom_last_refresh_ms &&
        now - custom_last_refresh_ms < custom_face_refresh_interval(ctx))
        return;
    custom_last_refresh_ms = now;

    for (size_t i = 0; i < custom_text_count; ++i)
    {
        CustomFaceDynamicText &text_state = custom_texts[i];
        char text[192];
        if (custom_face_expand(ctx, text_state.template_text, snapshot,
                text, sizeof(text)))
            render_custom_text(ctx, custom_face, text_state, text, snapshot);
        const bool visible = custom_face_visible(ctx, text_state.visible_if, snapshot);
        for (size_t part = 0; part < text_state.part_count; ++part)
        {
            set_face_visibility(text_state.parts[part], visible && part < text_state.active_parts);
        }
    }

    for (size_t i = 0; i < custom_image_count; ++i)
    {
        CustomFaceDynamicImage &image = custom_images[i];
        char asset[128];
        if (!custom_face_expand(ctx, image.template_text, snapshot,
                asset, sizeof(asset)) || !asset[0] || strchr(asset, '/'))
            continue;
        char path[sizeof(custom_image_paths[0])];
        if (!face_render::imagePath(path, custom_loaded_name, asset))
            continue;
        char *stored_path = custom_image_paths[image.path_index];
        if (face_render::changedImage(stored_path, path,
                [](const char *name) { return LittleFS.exists(name); }))
        {
            strlcpy(stored_path, path,
                sizeof(custom_image_paths[image.path_index]));
            lv_image_set_src(image.object, stored_path);
        }
    }
}

void ClockView::refreshCustomFaceLines(
    const ClockRenderSnapshot &snapshot)
{
    const uint32_t now = millis();
    if (custom_line_ms && now - custom_line_ms < custom_second_refresh_interval(ctx))
        return;
    custom_line_ms = now;
    for (size_t i = 0; i < custom_line_count; ++i)
        update_custom_line(ctx, custom_lines[i], snapshot);
}

void ClockView::refreshCustomFaceWidgets(
    const ClockRenderSnapshot &snapshot)
{
    for (size_t i = 0; i < custom_widget_count; ++i)
    {
        CustomFaceWidget &widget = custom_widgets[i];
        if (widget.type == CustomFaceWidgetType::Colon)
        {
            set_face_opacity(widget.root,
                !widget.blink || custom_colon_visible(ctx, snapshot) ? LV_OPA_COVER : LV_OPA_TRANSP);
            continue;
        }
        char text[64];
        if (custom_face_expand(ctx, widget.template_text, snapshot, text, sizeof(text)))
            custom_widget_set_text(ctx, widget, text, false);
    }
}

void ClockView::hideCustomFace()
{
    if (custom_face)
        lv_obj_add_flag(custom_face, LV_OBJ_FLAG_HIDDEN);
}
