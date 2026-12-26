#pragma once

#include <stddef.h>
#include <stdint.h>

#include <lvgl.h>
#include <TFT_eSPI.h>

#include "AudioOutputI2S.h"
#include "es8311.h"
#if defined(MACLOCK_LVGL_DMA) && MACLOCK_LVGL_DMA && !defined(MACLOCK_LOCAL)
#include "face_render.h"
#define MACLOCK_DISPLAY_DMA 1
#endif

class MaclockApp;

enum class MirrorControl : uint8_t { None, Touch, Alarm, Clock, Left, Right };

class DisplayService
{
public:
    DisplayService() = default;

    void setPalette(int mode)
    {
        if (mode == palette_) return;
        palette_ = mode;
        if (display_) lv_obj_invalidate(lv_screen_active());
    }
    bool mirroring() const { return mirror_ != nullptr; }
    MirrorControl takeMirrorControl()
    {
        const auto control = remote_control_;
        remote_control_ = MirrorControl::None;
        return control;
    }
    lv_point_t remotePoint() const { return remote_point_; }
    void useClassicChrome(bool enabled) { classic_chrome_ = enabled; }
    void cancelHeldTouch()
    {
        if (input_ && lv_indev_get_state(input_) == LV_INDEV_STATE_PRESSED)
            lv_indev_wait_release(input_);
    }
    bool takeRemotePress()
    {
        const bool pressed = remote_press_;
        remote_press_ = false;
        return pressed;
    }
    void registerMirror(MaclockApp &owner);
    void expireMirror(uint32_t now, bool allowed);
    void beginPanel();
    void beginLvgl();
    void beginLvglInput();
    void registerLittleFs();
    void beginCodec();
    void stopAudioOutput();
    void startAudioOutput();

    TFT_eSPI &tft() { return tft_; }
    AudioOutputI2S *audioOutput() { return audio_output_; }
    es8311_handle_t codec() { return codec_; }

    void prepareAudioPlayback();
    unsigned takePeak();
    size_t writeStereoFrames(
        const int16_t *frames, size_t frame_count);

private:
    static void flush(
        lv_display_t *display,
        const lv_area_t *area,
        uint8_t *pixels);
    static void readTouch(
        lv_indev_t *input, lv_indev_data_t *data);
    static void log(
        lv_log_level_t level, const char *message);

    TFT_eSPI tft_;
    lv_display_t *display_ = nullptr;
    lv_indev_t *input_ = nullptr;
    uint8_t *display_buffer_ = nullptr;
    es8311_handle_t codec_ = nullptr;
    AudioOutputI2S *audio_output_ = nullptr;
    void copyFrame(const lv_area_t &area, const uint16_t *pixels);
    uint16_t *mirror_ = nullptr;
    uint32_t mirror_time_ = 0, remote_time_ = 0;
    bool frame_ready_ = false, physical_down_ = false;
    bool remote_press_ = false;
    MirrorControl remote_control_ = MirrorControl::None;
    uint8_t remote_phase_ = 0;
    lv_point_t remote_point_{};
    int palette_ = 0;
    bool classic_chrome_ = false;
    bool display_cleared_ = false;
#ifdef MACLOCK_DISPLAY_DMA
    face_render::DmaTransfer transfer_;
    uint8_t *second_buffer_ = nullptr;
#endif
};

class EmulatorHardwareBridge
{
public:
    static void bind(DisplayService &display);
    static void ensureCodec();
    static TFT_eSPI &display();
    static AudioOutputI2S *audioOutput();
    static es8311_handle_t codec();
    static void stopAudioOutput();
};
