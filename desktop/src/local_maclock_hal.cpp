#include "local_maclock_hal.h"
#include "host_compat.h"
#include "local_audio_output.h"
#include "local_simulator_ui.h"

#include <Arduino.h>
#include "ESP32Encoder.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>

#if defined(__APPLE__)
#include <ApplicationServices/ApplicationServices.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <vector>

extern "C" void MinivMacAPI_RequestSafeExit(void);

namespace
{
constexpr int kDisplayWidth = 320;
constexpr int kDisplayHeight = 240;
constexpr int kLogicalWidth = 304;
constexpr int kLogicalHeight = 224;
constexpr int kLogicalTop = 16;
constexpr int kDevicePanelWidth = 400;
constexpr int kWindowHorizontalPadding = 20;
constexpr int kWindowVerticalPadding = 213;
constexpr int kMinimumWindowHeight = 700;

struct LocalWindowSize
{
    int width;
    int height;
};

LocalWindowSize window_size_for_scale(uint8_t scale)
{
    const uint8_t framebuffer_scale =
        scale > 1 ? static_cast<uint8_t>(scale - 1) : scale;
    return {
        kLogicalWidth * framebuffer_scale +
            kDevicePanelWidth +
            kWindowHorizontalPadding,
        std::max(
            kMinimumWindowHeight,
            kLogicalHeight * framebuffer_scale +
                kWindowVerticalPadding)};
}

uint8_t automatic_scale(const SDL_Rect &usable)
{
    const int maximum_width =
        std::max(640, usable.w - 80);
    const int maximum_height =
        std::max(520, usable.h - 80);
    // Auto mode leaves one additional pixel of desktop scaling headroom.
    // Explicit --scale 4 remains available when a 3x framebuffer is wanted.
    for (int scale = 3; scale >= 1; --scale)
    {
        const LocalWindowSize size =
            window_size_for_scale(
                static_cast<uint8_t>(scale));
        if (size.width <= maximum_width &&
            size.height <= maximum_height)
        {
            return static_cast<uint8_t>(scale);
        }
    }
    return 1;
}

#if defined(__APPLE__)
bool display_has_fullscreen_window(
    const SDL_Rect &display_bounds,
    CFArrayRef windows)
{
    if (!windows || display_bounds.w <= 0 ||
        display_bounds.h <= 0)
        return false;

    const CGRect display = CGRectMake(
        display_bounds.x, display_bounds.y,
        display_bounds.w, display_bounds.h);
    const CGFloat display_area =
        display.size.width * display.size.height;
    const CFIndex count = CFArrayGetCount(windows);
    for (CFIndex index = 0; index < count; ++index)
    {
        auto *window = static_cast<CFDictionaryRef>(
            CFArrayGetValueAtIndex(windows, index));
        int layer = 0;
        int owner_pid = 0;
        auto *layer_value = static_cast<CFNumberRef>(
            CFDictionaryGetValue(window, kCGWindowLayer));
        auto *pid_value = static_cast<CFNumberRef>(
            CFDictionaryGetValue(window, kCGWindowOwnerPID));
        if (!layer_value ||
            !CFNumberGetValue(
                layer_value, kCFNumberIntType, &layer) ||
            layer != 0)
            continue;
        if (pid_value)
            CFNumberGetValue(
                pid_value, kCFNumberIntType, &owner_pid);
        if (owner_pid == static_cast<int>(getpid()))
            continue;

        auto *bounds_value = static_cast<CFDictionaryRef>(
            CFDictionaryGetValue(window, kCGWindowBounds));
        CGRect bounds = CGRectZero;
        if (!bounds_value ||
            !CGRectMakeWithDictionaryRepresentation(
                bounds_value, &bounds))
            continue;
        const CGRect intersection =
            CGRectIntersection(display, bounds);
        if (CGRectIsNull(intersection))
            continue;
        const CGFloat covered =
            intersection.size.width *
            intersection.size.height;
        if (covered >= display_area * 0.97)
            return true;
    }
    return false;
}

SDL_DisplayID preferred_window_display()
{
    int display_count = 0;
    SDL_DisplayID *displays =
        SDL_GetDisplays(&display_count);
    if (!displays || display_count <= 0)
        return SDL_GetPrimaryDisplay();

    const SDL_DisplayID primary =
        SDL_GetPrimaryDisplay();
    CFArrayRef windows = CGWindowListCopyWindowInfo(
        static_cast<CGWindowListOption>(
            kCGWindowListOptionOnScreenOnly |
            kCGWindowListExcludeDesktopElements),
        kCGNullWindowID);
    SDL_DisplayID selected = primary
        ? primary
        : displays[0];
    auto display_is_free = [&](SDL_DisplayID display_id)
    {
        SDL_Rect bounds{};
        return SDL_GetDisplayBounds(display_id, &bounds) &&
               !display_has_fullscreen_window(
                   bounds, windows);
    };

    if (!primary || !display_is_free(primary))
    {
        for (int index = 0; index < display_count; ++index)
        {
            if (display_is_free(displays[index]))
            {
                selected = displays[index];
                break;
            }
        }
    }
    if (windows)
        CFRelease(windows);
    SDL_free(displays);
    return selected;
}
#else
SDL_DisplayID preferred_window_display()
{
    return SDL_GetPrimaryDisplay();
}
#endif

void apply_classic_mac_style(ImGuiStyle &style)
{
    style.WindowPadding = ImVec2(8, 8);
    style.FramePadding = ImVec2(8, 5);
    style.ItemSpacing = ImVec2(8, 6);
    style.ItemInnerSpacing = ImVec2(6, 4);
    style.WindowBorderSize = 1;
    style.ChildBorderSize = 1;
    style.PopupBorderSize = 1;
    style.FrameBorderSize = 1;
    style.TabBorderSize = 1;
    style.WindowRounding = 0;
    style.ChildRounding = 0;
    style.FrameRounding = 0;
    style.PopupRounding = 0;
    style.ScrollbarRounding = 0;
    style.GrabRounding = 0;
    style.TabRounding = 0;

    ImVec4 *colors = style.Colors;
    colors[ImGuiCol_Text] =
        ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    colors[ImGuiCol_TextDisabled] =
        ImVec4(0.35f, 0.35f, 0.35f, 1.0f);
    colors[ImGuiCol_WindowBg] =
        ImVec4(0.82f, 0.82f, 0.82f, 1.0f);
    colors[ImGuiCol_ChildBg] =
        ImVec4(0.82f, 0.82f, 0.82f, 1.0f);
    colors[ImGuiCol_PopupBg] =
        ImVec4(0.94f, 0.94f, 0.94f, 1.0f);
    colors[ImGuiCol_Border] =
        ImVec4(0.05f, 0.05f, 0.05f, 1.0f);
    colors[ImGuiCol_BorderShadow] =
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    colors[ImGuiCol_FrameBg] =
        ImVec4(0.96f, 0.96f, 0.96f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] =
        ImVec4(0.86f, 0.86f, 0.86f, 1.0f);
    colors[ImGuiCol_FrameBgActive] =
        ImVec4(0.72f, 0.72f, 0.72f, 1.0f);
    colors[ImGuiCol_TitleBg] =
        ImVec4(0.82f, 0.82f, 0.82f, 1.0f);
    colors[ImGuiCol_TitleBgActive] =
        ImVec4(0.82f, 0.82f, 0.82f, 1.0f);
    colors[ImGuiCol_CheckMark] =
        ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    colors[ImGuiCol_SliderGrab] =
        ImVec4(0.18f, 0.18f, 0.18f, 1.0f);
    colors[ImGuiCol_SliderGrabActive] =
        ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    colors[ImGuiCol_Button] =
        ImVec4(0.92f, 0.92f, 0.92f, 1.0f);
    colors[ImGuiCol_ButtonHovered] =
        ImVec4(0.80f, 0.80f, 0.80f, 1.0f);
    colors[ImGuiCol_ButtonActive] =
        ImVec4(0.64f, 0.64f, 0.64f, 1.0f);
    colors[ImGuiCol_Header] =
        ImVec4(0.90f, 0.90f, 0.90f, 1.0f);
    colors[ImGuiCol_HeaderHovered] =
        ImVec4(0.78f, 0.78f, 0.78f, 1.0f);
    colors[ImGuiCol_HeaderActive] =
        ImVec4(0.64f, 0.64f, 0.64f, 1.0f);
    colors[ImGuiCol_Separator] =
        ImVec4(0.18f, 0.18f, 0.18f, 1.0f);
    colors[ImGuiCol_SeparatorHovered] =
        ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    colors[ImGuiCol_SeparatorActive] =
        ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    colors[ImGuiCol_TableHeaderBg] =
        ImVec4(0.82f, 0.82f, 0.82f, 1.0f);
    colors[ImGuiCol_NavHighlight] =
        ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
}

uint32_t local_wall_epoch()
{
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    maclock_localtime(now, local);
    return static_cast<uint32_t>(maclock_timegm(local));
}

uint16_t apply_backlight(
    uint16_t pixel, uint8_t pwm)
{
    if (pwm == 255)
        return pixel;
    const uint16_t red = static_cast<uint16_t>(
        (((pixel >> 11) & 0x1F) * pwm + 127) /
        255);
    const uint16_t green = static_cast<uint16_t>(
        (((pixel >> 5) & 0x3F) * pwm + 127) /
        255);
    const uint16_t blue = static_cast<uint16_t>(
        ((pixel & 0x1F) * pwm + 127) / 255);
    return static_cast<uint16_t>(
        (red << 11) | (green << 5) | blue);
}

bool safe_reset_directory(
    const std::filesystem::path &requested,
    const std::filesystem::path &data_directory)
{
    if (requested.empty())
        return false;
    const auto requested_path =
        std::filesystem::absolute(requested).lexically_normal();
    std::error_code canonical_error;
    for (auto component = requested_path;
         !component.empty() && component != component.root_path();
         component = component.parent_path())
    {
        if (std::filesystem::is_symlink(
                std::filesystem::symlink_status(
                    component, canonical_error)))
            return false;
        canonical_error.clear();
    }
    const auto path = std::filesystem::weakly_canonical(
        requested_path, canonical_error);
    if (canonical_error)
        return false;
    const auto root = path.root_path();
    const auto temporary =
        std::filesystem::temp_directory_path().lexically_normal();
    const auto current =
        std::filesystem::current_path().lexically_normal();
    const auto data =
        std::filesystem::absolute(data_directory)
            .lexically_normal();
    if (path == root || path == temporary ||
        path == current || path == data ||
        path.filename().empty())
    {
        return false;
    }
    for (const auto &user_root : maclock_user_roots())
    {
        if (path == std::filesystem::weakly_canonical(
                        user_root, canonical_error))
            return false;
        canonical_error.clear();
    }
    return true;
}
} // namespace

struct LocalMaclockHal::Impl
{
    explicit Impl(LocalMaclockOptions configured)
        : options(std::move(configured)),
          started(std::chrono::steady_clock::now()),
          framebuffer(kDisplayWidth * kDisplayHeight, 0)
    {
        pins.fill(HIGH);
        pin_modes.fill(MaclockPinMode::Input);
        i2c_register.fill(0);
        i2c_register[0x38] = 0;
        if (options.data_directory.empty())
            options.data_directory = MACLOCK_DATA_DIR;
        if (options.state_directory.empty())
            options.state_directory = maclock_default_state_directory();

        pins[GPIO_CHARGING] = LOW;
        floppy = options.floppy_inserted;
        pins[GPIO_FLOPPY] = floppy ? LOW : HIGH;
        pins[GPIO_ALARM] = HIGH;
        pins[GPIO_CLOCK] =
            options.startup == LocalStartupMode::Config
                ? LOW
                : HIGH;
        pins[GPIO_TOUCH] = HIGH;
    }

    LocalMaclockOptions options;
    std::chrono::steady_clock::time_point started;
    std::thread::id main_thread;
    std::atomic<bool> quit{false};
    std::atomic<bool> restart_requested{false};
    LocalStartupMode restart_startup = LocalStartupMode::Config;
    bool begun = false;
    bool app_ready = false;
    bool emulator_active = false;
    bool session_exit_sent = false;
    unsigned session_exits = 0;

    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *texture = nullptr;
    bool imgui_ready = false;
    uint64_t last_frame_ms = 0;

    mutable std::mutex framebuffer_mutex;
    std::vector<uint16_t> framebuffer;
    int window_x = 0;
    int window_y = 0;
    int window_width = kDisplayWidth;
    int window_height = kDisplayHeight;
    size_t window_position = 0;
    uint8_t rotation = 3;
    int panel_width = kDisplayWidth;
    int panel_height = kDisplayHeight;

    mutable std::mutex io_mutex;
    std::array<int, 64> pins;
    std::array<int, 64> pwm{};
    std::array<MaclockPinMode, 64> pin_modes;
    void *encoder = nullptr;
    bool floppy = false;
    bool screen_touch = false;
    bool touchscreen_present = true;
    uint16_t touch_raw_x = 0;
    uint16_t touch_raw_y = 0;

    uint8_t weather_kind = 0;
    uint8_t weather_address = 0x47;
    bool weather_present = true;
    float temperature = 21.0f;
    float pressure = 1013.0f;
    float humidity = 50.0f;

    bool rtc_present = true;
    bool rtc_ds1307 = false;
    int64_t rtc_offset = 0;
    uint32_t frozen_epoch = 0;

    uint32_t i2c_frequency = 100000;
    uint8_t tx_address = 0;
    std::vector<uint8_t> tx_data;
    std::deque<uint8_t> rx_data;
    std::array<uint8_t, 128> i2c_register;
    std::array<std::array<uint8_t, 256>, 128> device_registers{};

    uint32_t spi_frequency = 0;
    bool spi_active = false;

    LocalAudioOutput audio;
    std::atomic<uint64_t> non_silent_frames{0};

    std::filesystem::path hardwareStatePath() const
    {
        return maclock_host_path(options.state_directory) /
               "local-hardware-state.txt";
    }

    void loadHardwareState()
    {
        std::ifstream input(hardwareStatePath());
        unsigned version = 0;
        int touch = 1;
        int weather = 0;
        int address = 0x47;
        int weather_connected = 1;
        int rtc_type = 0;
        int rtc_connected = 1;
        int floppy_state = 0;
        if (input >> version >> touch >> weather >> address >>
                weather_connected >> temperature >> pressure >>
                humidity >> rtc_type >> rtc_connected >>
                floppy_state &&
            version == 1)
        {
            touchscreen_present = touch != 0;
            weather_kind = static_cast<uint8_t>(weather);
            weather_address = static_cast<uint8_t>(address);
            weather_present = weather_connected != 0;
            rtc_ds1307 = rtc_type != 0;
            rtc_present = rtc_connected != 0;
            floppy = floppy_state != 0;
            pins[GPIO_FLOPPY] = floppy ? LOW : HIGH;
        }
    }

    void saveHardwareStateUnlocked() const
    {
        const std::filesystem::path destination =
            hardwareStatePath();
        std::filesystem::path temporary = destination;
        temporary += ".tmp";
        std::ofstream output(temporary, std::ios::trunc);
        output << 1 << ' ' << (touchscreen_present ? 1 : 0) << ' '
               << static_cast<unsigned>(weather_kind) << ' '
               << static_cast<unsigned>(weather_address) << ' '
               << (weather_present ? 1 : 0) << ' '
               << temperature << ' ' << pressure << ' '
               << humidity << ' ' << (rtc_ds1307 ? 1 : 0) << ' '
               << (rtc_present ? 1 : 0) << ' '
               << (floppy ? 1 : 0) << '\n';
        output.close();
        maclock_replace_file(temporary, destination);
    }

    bool i2cPresent(uint8_t address) const
    {
        if (address == 0x18)
            return true;
        if (address == 0x38)
            return touchscreen_present;
        if (address == 0x68)
            return rtc_present;
        if (weather_kind == 0)
            return weather_present &&
                   address == weather_address;
        if (weather_kind == 1)
            return weather_present && address == 0x40;
        return false;
    }

    uint8_t readDeviceRegister(uint8_t address, uint8_t reg)
    {
        if (address == 0x38)
        {
            switch (reg)
            {
            case 0x02:
                return screen_touch ? 1 : 0;
            case 0x03:
                return static_cast<uint8_t>(
                    (touch_raw_x >> 8) & 0x0F);
            case 0x04:
                return static_cast<uint8_t>(touch_raw_x);
            case 0x05:
                return static_cast<uint8_t>(
                    (touch_raw_y >> 8) & 0x0F);
            case 0x06:
                return static_cast<uint8_t>(touch_raw_y);
            case 0x9F:
                return 0x26;
            case 0xA0:
                return 0x01;
            case 0xA3:
                return 0x64;
            case 0xA8:
                return 0x11;
            default:
                return device_registers[address][reg];
            }
        }
        if (address == 0x68 && reg == 0x0E)
        {
            uint8_t &control = device_registers[address][reg];
            if (!rtc_ds1307)
                control &= static_cast<uint8_t>(~0x20);
            return control;
        }
        return device_registers[address][reg];
    }

    void writeDeviceRegister(
        uint8_t address, uint8_t reg, uint8_t value)
    {
        device_registers[address][reg] = value;
        if (address == 0x68 && reg == 0x0E && !rtc_ds1307)
            device_registers[address][reg] &=
                static_cast<uint8_t>(~0x20);
    }

    void setTouch(bool down, float x, float y)
    {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (!touchscreen_present)
        {
            screen_touch = false;
            return;
        }
        screen_touch = down;
        if (!down)
            return;
        const int logical_x = std::clamp(
            static_cast<int>(x), 0, kLogicalWidth - 1);
        const int logical_y = std::clamp(
            static_cast<int>(y) - kLogicalTop,
            0, kLogicalHeight - 1);
        const int rotated_x =
            logical_x * 320 / (kLogicalWidth - 1);
        const int rotated_y =
            logical_y * 240 / (kLogicalHeight - 1);
        touch_raw_x = static_cast<uint16_t>(rotated_y);
        touch_raw_y = static_cast<uint16_t>(
            320 - rotated_x);
    }

    void setButton(int pin, bool pressed)
    {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (pin >= 0 && pin < static_cast<int>(pins.size()))
        {
            pins[pin] = pressed ? LOW : HIGH;
        }
    }

    void encoderDelta(int delta)
    {
        if (encoder)
            static_cast<ESP32Encoder *>(encoder)->localAdd(delta);
    }

    void render()
    {
        if (!imgui_ready)
            return;
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
            {
                quit = true;
            }
        }

        std::vector<uint16_t> snapshot;
        {
            std::lock_guard<std::mutex> lock(framebuffer_mutex);
            snapshot = framebuffer;
        }
        uint8_t backlight_pwm = 0;
        {
            std::lock_guard<std::mutex> lock(io_mutex);
            backlight_pwm = static_cast<uint8_t>(
                std::clamp(pwm[TFT_BL_VAR], 0, 255));
        }
        if (backlight_pwm != 255)
        {
            for (uint16_t &pixel : snapshot)
                pixel =
                    apply_backlight(
                        pixel, backlight_pwm);
        }
        SDL_UpdateTexture(
            texture, nullptr, snapshot.data(),
            kDisplayWidth * sizeof(uint16_t));

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        const ImGuiViewport *viewport =
            ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin(
            "Maclock Local HAL", nullptr,
            ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoSavedSettings);
        LocalSimulatorUiModel model;
        model.texture = texture;
        model.scale = options.scale;
        model.backlight_percent =
            static_cast<uint8_t>(
                (backlight_pwm * 100 + 127) / 255);
        {
            std::lock_guard<std::mutex> lock(io_mutex);
            model.weather_kind = weather_kind;
            model.weather_address = weather_address;
            model.weather_present = weather_present;
            model.temperature = temperature;
            model.pressure = pressure;
            model.humidity = humidity;
            model.rtc_ds1307 = rtc_ds1307;
            model.rtc_present = rtc_present;
            model.floppy = floppy;
        }
        model.set_weather =
            [this](
                uint8_t kind, uint8_t address,
                bool present, float temp,
                float pressure_value, float humidity_value)
            {
                std::lock_guard<std::mutex> lock(io_mutex);
                weather_kind = kind;
                weather_address = address;
                weather_present = present;
                temperature = temp;
                pressure = pressure_value;
                humidity = humidity_value;
                saveHardwareStateUnlocked();
            };
        model.set_rtc =
            [this](bool ds1307, bool present)
            {
                std::lock_guard<std::mutex> lock(io_mutex);
                rtc_ds1307 = ds1307;
                rtc_present = present;
                saveHardwareStateUnlocked();
            };
        model.reset_rtc =
            [this]()
            {
                std::lock_guard<std::mutex> lock(io_mutex);
                rtc_offset = 0;
            };
        const LocalAudioSnapshot audio_state =
            audio.snapshot();
        model.audio_available = audio_state.available;
        model.muted = audio_state.muted;
        model.audio_rate = audio_state.sample_rate;
        model.volume = audio_state.volume;
        model.set_volume =
            [this](uint8_t new_volume)
            {
                audio.setVolume(new_volume);
            };
        model.http_port = options.http_port;
        model.emulator_active = emulator_active;
        model.touchscreen_present = touchscreen_present;
        model.set_touchscreen_present =
            [this](bool present)
            {
                std::lock_guard<std::mutex> lock(io_mutex);
                touchscreen_present = present;
                if (!present)
                    screen_touch = false;
                saveHardwareStateUnlocked();
            };
        model.reset_maclock =
            [this](uint8_t target)
            {
                if (target == 2)
                    restart_startup = LocalStartupMode::Emulator;
                else if (target == 1)
                    restart_startup = LocalStartupMode::Clock;
                else
                    restart_startup = LocalStartupMode::Config;
                restart_requested = true;
                quit = true;
                if (emulator_active)
                    MinivMacAPI_RequestSafeExit();
            };
        model.set_touch =
            [this](bool down, float x, float y)
            {
                setTouch(down, x, y);
            };
        model.encoder_delta =
            [this](int delta) { encoderDelta(delta); };
        model.set_floppy =
            [this](bool pressed)
            {
                std::lock_guard<std::mutex> lock(io_mutex);
                floppy = pressed;
                pins[GPIO_FLOPPY] =
                    pressed ? LOW : HIGH;
                saveHardwareStateUnlocked();
            };
        model.set_alarm =
            [this](bool pressed)
            {
                setButton(GPIO_ALARM, pressed);
            };
        model.set_clock =
            [this](bool pressed)
            {
                setButton(GPIO_CLOCK, pressed);
            };
        model.set_discrete_touch =
            [this](bool pressed)
            {
                setButton(GPIO_TOUCH, pressed);
            };
        model.encoder_value =
            [this]()
            {
                const auto *registered_encoder =
                    static_cast<ESP32Encoder *>(encoder);
                return registered_encoder
                           ? registered_encoder->getCount()
                           : int64_t{0};
            };
        maclock_local_draw_hardware_panel(model);
        ImGui::End();
        ImGui::Render();

        SDL_SetRenderDrawColor(renderer, 192, 192, 192, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(
            ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }
};

LocalMaclockHal::LocalMaclockHal(LocalMaclockOptions options)
    : impl_(new Impl(std::move(options)))
{
}

LocalMaclockHal::~LocalMaclockHal()
{
    impl_->audio.stop();
    if (impl_->imgui_ready)
    {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }
    if (impl_->texture)
        SDL_DestroyTexture(impl_->texture);
    if (impl_->renderer)
        SDL_DestroyRenderer(impl_->renderer);
    if (impl_->window)
        SDL_DestroyWindow(impl_->window);
    SDL_Quit();
}

bool LocalMaclockHal::begin()
{
    if (impl_->begun)
        return true;
    impl_->main_thread = std::this_thread::get_id();
    if (impl_->options.reset_state)
    {
        if (!safe_reset_directory(
                maclock_host_path(impl_->options.state_directory),
                maclock_host_path(impl_->options.data_directory)))
        {
            Serial.println(
                "Refusing to reset an unsafe simulator state path");
            return false;
        }
        std::error_code error;
        std::filesystem::remove_all(
            maclock_host_path(impl_->options.state_directory), error);
        if (error)
            return false;
    }
    std::error_code directory_error;
    std::filesystem::create_directories(
        maclock_host_path(impl_->options.state_directory), directory_error);
    if (directory_error)
        return false;
    impl_->loadHardwareState();
    if (impl_->options.touch_option_set)
        impl_->touchscreen_present =
            !impl_->options.touch_disconnected;
    if (impl_->options.floppy_inserted)
    {
        impl_->floppy = true;
        impl_->pins[GPIO_FLOPPY] = LOW;
    }

    if (!impl_->options.headless)
    {
        if (!SDL_Init(
                SDL_INIT_VIDEO | SDL_INIT_EVENTS))
        {
            return false;
        }
        SDL_Rect usable = {0, 0, 1440, 900};
        const SDL_DisplayID target_display =
            preferred_window_display();
        if (target_display)
            SDL_GetDisplayUsableBounds(
                target_display, &usable);
        if (impl_->options.scale == 0)
            impl_->options.scale =
                automatic_scale(usable);
        const LocalWindowSize window_size =
            window_size_for_scale(
                impl_->options.scale);
        impl_->window = SDL_CreateWindow(
            "Maclock Simulator",
            window_size.width,
            window_size.height,
            SDL_WINDOW_RESIZABLE);
        if (!impl_->window)
            return false;
        SDL_SetWindowMinimumSize(
            impl_->window, 760, 680);
        SDL_SetWindowPosition(
            impl_->window,
            usable.x +
                std::max(0,
                    (usable.w - window_size.width) / 2),
            usable.y +
                std::max(0,
                    (usable.h - window_size.height) / 2));
        impl_->renderer =
            SDL_CreateRenderer(impl_->window, nullptr);
        if (!impl_->renderer)
            return false;
        impl_->texture = SDL_CreateTexture(
            impl_->renderer,
            SDL_PIXELFORMAT_RGB565,
            SDL_TEXTUREACCESS_STREAMING,
            kDisplayWidth, kDisplayHeight);
        if (!impl_->texture)
            return false;
        SDL_SetTextureScaleMode(
            impl_->texture, SDL_SCALEMODE_NEAREST);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        ImFont *font = nullptr;
        const std::filesystem::path font_path =
            maclock_host_path(impl_->options.data_directory) /
            "Chicago.ttf";
        if (std::filesystem::exists(font_path))
        {
            font = io.Fonts->AddFontFromFileTTF(
                maclock_host_path_utf8(font_path).c_str(), 18.0f);
        }
        if (!font)
        {
            ImFontConfig font_config;
            font_config.SizePixels = 17.0f;
            io.Fonts->AddFontDefault(&font_config);
        }
        ImGuiStyle &style = ImGui::GetStyle();
        apply_classic_mac_style(style);
        ImGui_ImplSDL3_InitForSDLRenderer(
            impl_->window, impl_->renderer);
        ImGui_ImplSDLRenderer3_Init(impl_->renderer);
        impl_->imgui_ready = true;
    }
    if (!impl_->options.probe_pcm && !impl_->audio.start(44100))
        return false;
    impl_->begun = true;
    return true;
}

void LocalMaclockHal::pump()
{
    if (impl_->options.run_for_ms &&
        millis() >= impl_->options.run_for_ms)
    {
        impl_->quit = true;
    }
    if (impl_->quit)
    {
        impl_->setButton(GPIO_CLOCK, true);
        impl_->setButton(GPIO_ALARM, true);
    }
    if (impl_->options.headless ||
        std::this_thread::get_id() != impl_->main_thread)
    {
        return;
    }
    const uint64_t now = micros() / 1000;
    if (now - impl_->last_frame_ms < 16)
        return;
    impl_->last_frame_ms = now;
    impl_->render();
}

bool LocalMaclockHal::shouldQuit() const
{
    return impl_->quit;
}

void LocalMaclockHal::requestQuit() noexcept
{
    impl_->quit = true;
}

bool LocalMaclockHal::restartRequested() const
{
    return impl_->restart_requested;
}

LocalStartupMode LocalMaclockHal::restartStartup() const
{
    return impl_->restart_startup;
}

bool LocalMaclockHal::touchscreenPresent() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->touchscreen_present;
}

void LocalMaclockHal::appReady()
{
    impl_->app_ready = true;
    if (impl_->options.startup == LocalStartupMode::Config)
        impl_->setButton(GPIO_CLOCK, false);
}

void LocalMaclockHal::emulatorModeChanged(bool active)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->emulator_active = active;
    impl_->session_exit_sent = false;
}

bool LocalMaclockHal::overrideBootEmulator(
    bool &enabled) const
{
    switch (impl_->options.startup)
    {
    case LocalStartupMode::Emulator:
        enabled = true;
        return true;
    case LocalStartupMode::Config:
    case LocalStartupMode::Clock:
        enabled = false;
        return true;
    case LocalStartupMode::Firmware:
        return false;
    }
    return false;
}

uint32_t LocalMaclockHal::millis() const
{
    return static_cast<uint32_t>(micros() / 1000);
}

uint64_t LocalMaclockHal::micros() const
{
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - impl_->started)
            .count());
}

void LocalMaclockHal::delay(uint32_t milliseconds)
{
    const uint64_t until =
        micros() + static_cast<uint64_t>(milliseconds) * 1000;
    do
    {
        pump();
        const uint64_t remaining =
            until > micros() ? until - micros() : 0;
        std::this_thread::sleep_for(
            std::chrono::microseconds(
                std::min<uint64_t>(remaining, 1000)));
    } while (micros() < until);
}

unsigned LocalMaclockHal::sessionExits() const
{
    return impl_->session_exits;
}

void LocalMaclockHal::yield()
{
    pump();
    // Only the synchronous emulator owner may request exit. With a short
    // fixture ROM the upstream wait loop yields instead of executing a guest.
    if (impl_->options.probe_sessions && std::this_thread::get_id() == impl_->main_thread &&
        impl_->emulator_active && !impl_->session_exit_sent)
    {
        impl_->session_exit_sent = true;
        ++impl_->session_exits;
        MinivMacAPI_RequestSafeExit();
    }
    std::this_thread::yield();
}

void LocalMaclockHal::pinMode(
    int pin, MaclockPinMode mode)
{
    if (pin < 0 || pin >= static_cast<int>(impl_->pins.size()))
        return;
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->pin_modes[pin] = mode;
    if (mode == MaclockPinMode::InputPullup &&
        pin != GPIO_FLOPPY && pin != GPIO_ALARM &&
        pin != GPIO_CLOCK && pin != GPIO_TOUCH)
    {
        impl_->pins[pin] = HIGH;
    }
    if (mode == MaclockPinMode::InputPulldown)
        impl_->pins[pin] = LOW;
}

int LocalMaclockHal::digitalRead(int pin) const
{
    if (pin < 0 || pin >= static_cast<int>(impl_->pins.size()))
        return LOW;
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->pins[pin];
}

void LocalMaclockHal::digitalWrite(int pin, int value)
{
    if (pin < 0 || pin >= static_cast<int>(impl_->pins.size()))
        return;
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->pins[pin] = value ? HIGH : LOW;
}

void LocalMaclockHal::analogWrite(int pin, int value)
{
    if (pin < 0 || pin >= static_cast<int>(impl_->pwm.size()))
        return;
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->pwm[pin] = std::clamp(value, 0, 255);
}

int LocalMaclockHal::analogRead(int) const
{
    return 0;
}

void LocalMaclockHal::begin(
    int, int, uint32_t frequency)
{
    impl_->i2c_frequency = frequency;
}

void LocalMaclockHal::setClock(uint32_t frequency)
{
    impl_->i2c_frequency = frequency;
}

void LocalMaclockHal::beginTransmission(uint8_t address)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->tx_address = address;
    impl_->tx_data.clear();
}

size_t LocalMaclockHal::write(uint8_t value)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->tx_data.push_back(value);
    return 1;
}

uint8_t LocalMaclockHal::endTransmission(bool)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    const uint8_t address = impl_->tx_address;
    if (!impl_->i2cPresent(address))
        return 4;
    if (!impl_->tx_data.empty())
    {
        uint8_t reg = impl_->tx_data.front();
        impl_->i2c_register[address] = reg;
        for (size_t i = 1; i < impl_->tx_data.size(); ++i)
            impl_->writeDeviceRegister(
                address, reg++,
                impl_->tx_data[i]);
    }
    return 0;
}

size_t LocalMaclockHal::requestFrom(
    uint8_t address, size_t count)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->rx_data.clear();
    if (!impl_->i2cPresent(address))
        return 0;
    uint8_t reg = impl_->i2c_register[address];
    for (size_t i = 0; i < count; ++i)
        impl_->rx_data.push_back(
            impl_->readDeviceRegister(address, reg++));
    impl_->i2c_register[address] = reg;
    return impl_->rx_data.size();
}

int LocalMaclockHal::available() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return static_cast<int>(impl_->rx_data.size());
}

int LocalMaclockHal::read()
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    if (impl_->rx_data.empty())
        return -1;
    const int value = impl_->rx_data.front();
    impl_->rx_data.pop_front();
    return value;
}

void LocalMaclockHal::beginBus()
{
}

void LocalMaclockHal::beginTransaction(uint32_t frequency)
{
    impl_->spi_frequency = frequency;
    impl_->spi_active = true;
}

uint8_t LocalMaclockHal::transfer(uint8_t value)
{
    return value;
}

void LocalMaclockHal::endTransaction()
{
    impl_->spi_active = false;
}

void LocalMaclockHal::initialize(int width, int height)
{
    impl_->panel_width = width;
    impl_->panel_height = height;
    fill(0);
}

void LocalMaclockHal::setRotation(uint8_t rotation)
{
    impl_->rotation = rotation;
}

uint8_t LocalMaclockHal::rotation() const
{
    return impl_->rotation;
}

int LocalMaclockHal::width() const
{
    return impl_->panel_width;
}

int LocalMaclockHal::height() const
{
    return impl_->panel_height;
}

void LocalMaclockHal::setAddressWindow(
    int x, int y, int width, int height)
{
    std::lock_guard<std::mutex> lock(
        impl_->framebuffer_mutex);
    impl_->window_x = x;
    impl_->window_y = y;
    impl_->window_width = width;
    impl_->window_height = height;
    impl_->window_position = 0;
}

void LocalMaclockHal::writePixels(
    const uint16_t *pixels, size_t count, bool swap_bytes)
{
    if (!pixels)
        return;
    std::lock_guard<std::mutex> lock(impl_->framebuffer_mutex);
    if (impl_->window_width <= 0 || impl_->window_height <= 0)
        return;
    const auto width = static_cast<size_t>(impl_->window_width);
    const auto height = static_cast<size_t>(impl_->window_height);
    for (size_t i = 0; i < count; ++i)
    {
        const size_t offset = impl_->window_position;
        if (offset / width >= height) break;
        ++impl_->window_position;
        const int64_t x = impl_->window_x + static_cast<int64_t>(offset % width);
        const int64_t y = impl_->window_y + static_cast<int64_t>(offset / width);
        if (x < 0 || x >= kDisplayWidth || y < 0 || y >= kDisplayHeight)
            continue;
        // TFT_eSPI swaps native RGB565 words for the wire by default.
        // With swap disabled the caller supplies already ordered bytes.
        const uint16_t pixel = pixels[i];
        impl_->framebuffer[y * kDisplayWidth + x] = swap_bytes ? pixel :
            static_cast<uint16_t>((pixel >> 8) | (pixel << 8));
    }
}

void LocalMaclockHal::fill(uint16_t color)
{
    std::lock_guard<std::mutex> lock(
        impl_->framebuffer_mutex);
    std::fill(
        impl_->framebuffer.begin(),
        impl_->framebuffer.end(), color);
}

void LocalMaclockHal::fillRect(
    int x, int y, int width, int height, uint16_t color)
{
    std::lock_guard<std::mutex> lock(
        impl_->framebuffer_mutex);
    for (int row = std::max(0, y);
         row < std::min(kDisplayHeight, y + height); ++row)
    {
        for (int column = std::max(0, x);
             column < std::min(kDisplayWidth, x + width);
             ++column)
        {
            impl_->framebuffer[
                row * kDisplayWidth + column] = color;
        }
    }
}

void LocalMaclockHal::drawRect(
    int x, int y, int width, int height, uint16_t color)
{
    fillRect(x, y, width, 1, color);
    fillRect(x, y + height - 1, width, 1, color);
    fillRect(x, y, 1, height, color);
    fillRect(x + width - 1, y, 1, height, color);
}

bool LocalMaclockHal::begin(
    uint32_t sample_rate, uint8_t channels)
{
    return impl_->options.probe_pcm || impl_->audio.start(sample_rate, channels);
}

void LocalMaclockHal::stop()
{
    impl_->audio.stop();
}

size_t LocalMaclockHal::write(
    const int16_t *samples, size_t frame_count,
    uint8_t channels)
{
    if (impl_->options.probe_pcm)
    {
        if (!samples || !channels) return 0;
        size_t non_silent = 0;
        for (size_t i = 0; i < frame_count; ++i)
            for (size_t ch = 0; ch < channels; ++ch)
                if (samples[i * channels + ch])
                {
                    ++non_silent;
                    break;
                }
        impl_->non_silent_frames += non_silent;
        return frame_count;
    }
    return impl_->audio.write(
        samples, frame_count, channels);
}

uint64_t LocalMaclockHal::nonSilentFrames() const
{
    return impl_->non_silent_frames.load();
}

void LocalMaclockHal::drain()
{
    impl_->audio.drain();
}

void LocalMaclockHal::setVolume(uint8_t volume)
{
    impl_->audio.setVolume(volume);
}

void LocalMaclockHal::setMuted(bool muted)
{
    impl_->audio.setMuted(muted);
}

const char *LocalMaclockHal::dataDirectory() const
{
    return impl_->options.data_directory.c_str();
}

const char *LocalMaclockHal::stateDirectory() const
{
    return impl_->options.state_directory.c_str();
}

uint16_t LocalMaclockHal::remapServerPort(uint16_t requested) const
{
    return requested == 80
               ? impl_->options.http_port
               : requested;
}

const char *LocalMaclockHal::simulatedSsid() const
{
    return "Mac Host Network";
}

void LocalMaclockHal::registerEncoder(void *encoder)
{
    impl_->encoder = encoder;
}

bool LocalMaclockHal::rtcPresent() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->rtc_present;
}

bool LocalMaclockHal::rtcIsDs1307() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->rtc_ds1307;
}

void LocalMaclockHal::freezeRtc(uint32_t epoch)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->frozen_epoch = epoch;
}

uint32_t LocalMaclockHal::rtcEpoch() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    if (impl_->frozen_epoch)
        return impl_->frozen_epoch;
    return static_cast<uint32_t>(
        static_cast<int64_t>(local_wall_epoch()) +
        impl_->rtc_offset);
}

void LocalMaclockHal::adjustRtc(uint32_t epoch)
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->rtc_offset =
        static_cast<int64_t>(epoch) - local_wall_epoch();
}

void LocalMaclockHal::resetRtc()
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    impl_->rtc_offset = 0;
}

uint8_t LocalMaclockHal::weatherKind() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->weather_present
               ? impl_->weather_kind
               : 2;
}

uint8_t LocalMaclockHal::weatherAddress() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->weather_address;
}

float LocalMaclockHal::temperature() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->temperature;
}

float LocalMaclockHal::pressure() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->pressure;
}

float LocalMaclockHal::humidity() const
{
    std::lock_guard<std::mutex> lock(impl_->io_mutex);
    return impl_->humidity;
}

bool LocalMaclockHal::saveFramebuffer(
    const std::string &path, bool backlit) const
{
    uint8_t pwm = 255;
    if (backlit)
    {
        std::lock_guard<std::mutex> lock(impl_->io_mutex);
        pwm = static_cast<uint8_t>(std::clamp(impl_->pwm[TFT_BL_VAR], 0, 255));
    }
    std::ofstream output(
        maclock_host_path(path),
        std::ios::binary | std::ios::trunc);
    if (!output)
        return false;
    output << "P6\n" << kDisplayWidth << " "
           << kDisplayHeight << "\n255\n";
    std::lock_guard<std::mutex> lock(
        impl_->framebuffer_mutex);
    for (uint16_t pixel : impl_->framebuffer)
    {
        if (pwm != 255)
            pixel = apply_backlight(pixel, pwm);
        const unsigned char rgb[3] = {
            static_cast<unsigned char>(
                ((pixel >> 11) & 0x1F) * 255 / 31),
            static_cast<unsigned char>(
                ((pixel >> 5) & 0x3F) * 255 / 63),
            static_cast<unsigned char>(
                (pixel & 0x1F) * 255 / 31)};
        output.write(
            reinterpret_cast<const char *>(rgb), 3);
    }
    return static_cast<bool>(output);
}

LocalMaclockHal &local_maclock_hal()
{
    return static_cast<LocalMaclockHal &>(maclock_hal());
}
