#include "runtime_metrics.h"
#include "input_service.h"

#include <Arduino.h>

#include "maclock_hal.h"

namespace
{
InputService *g_emulator_input = nullptr;
}

InputService::InputService() : touch_(GPIO_TOUCH)
{
}

void InputService::begin()
{
    touch_.begin();
    pinMode(GPIO_FLOPPY, INPUT);
    pinMode(GPIO_ALARM, INPUT);
    pinMode(GPIO_CLOCK, INPUT);
    pinMode(GPIO_ENCODER1, INPUT_PULLUP);
    pinMode(GPIO_ENCODER2, INPUT_PULLUP);
    ESP32Encoder::useInternalWeakPullResistors = puType::up;
    encoder_.attachHalfQuad(GPIO_ENCODER1, GPIO_ENCODER2);
    bind_emulator_input(*this);
}

bool InputService::startTask()
{
    if (task_handle_)
        return true;
    return xTaskCreatePinnedToCore(
               taskEntry,
               "input_task",
               2048,
               this,
               1,
               &task_handle_,
               1) == pdPASS;
}

bool InputService::suspendTask()
{
    return handoff_.pause(task_handle_ != nullptr);
}

void InputService::resumeTask()
{
    // Idle ownership includes the edge history. A held exit chord is not
    // a new clock/alarm press when normal polling resumes.
    previous_clock = digitalRead(GPIO_CLOCK) == LOW;
    previous_alarm = digitalRead(GPIO_ALARM) == LOW;
    previous_touch = touch_.update();
    portENTER_CRITICAL(&state_mux_);
    state_ = InputSnapshot{};
    touch_pressed_ = previous_touch;
    portEXIT_CRITICAL(&state_mux_);
    handoff_.resume();
}

InputSnapshot InputService::read()
{
    if (!task_handle_)
        sample();
    portENTER_CRITICAL(&state_mux_);
    const InputSnapshot snapshot = state_;
    state_.alarm = false;
    state_.clock = false;
    state_.touch = false;
    portEXIT_CRITICAL(&state_mux_);
    return snapshot;
}

int InputService::encoderPosition() const
{
    return static_cast<int>(
        const_cast<ESP32Encoder &>(encoder_).getCount());
}

void InputService::setEncoderPosition(int value)
{
    encoder_.setCount(value);
}

bool InputService::discreteTouchPressed() const
{
    // The debounce filter belongs to the polling task. Reading the level
    // must not consume the rising edge used by the UI loop.
    portENTER_CRITICAL(&state_mux_);
    const bool pressed = touch_pressed_;
    portEXIT_CRITICAL(&state_mux_);
    return pressed;
}

bool InputService::readEmulatorMouseButton()
{
    if (maclock_hal_installed() &&
        maclock_hal().isLocal())
    {
        return digitalRead(GPIO_TOUCH) == LOW;
    }
    return touch_.update();
}

ESP32Encoder &InputService::emulatorEncoder()
{
    return encoder_;
}

void InputService::taskEntry(void *context)
{
    static_cast<InputService *>(context)->runTask();
}

void InputService::runTask()
{
    for (;;)
    {
        if (handoff_.acknowledge())
        {
            vTaskDelay(1);
            continue;
        }
        runtime_metrics::sampleStack(runtime_metrics::Task::Input);
        sample();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void InputService::sample()
{
    const bool floppy = digitalRead(GPIO_FLOPPY) == LOW;
    const bool alarm = digitalRead(GPIO_ALARM) == LOW;
    const bool clock = digitalRead(GPIO_CLOCK) == LOW;
    const bool touched = touch_.update();
    portENTER_CRITICAL(&state_mux_);
    if (!state_.alarm && !state_.clock && !state_.touch &&
        ((alarm && !previous_alarm) || (clock && !previous_clock) ||
         (touched && !previous_touch)))
        state_.edge_us = micros();
    state_.floppy = floppy;
    touch_pressed_ = touched;
    if (alarm && !previous_alarm)
        state_.alarm = true;
    if (clock && !previous_clock)
        state_.clock = true;
    if (touched && !previous_touch)
        state_.touch = true;
    portEXIT_CRITICAL(&state_mux_);
    previous_alarm = alarm;
    previous_clock = clock;
    previous_touch = touched;
}

void bind_emulator_input(InputService &input)
{
    g_emulator_input = &input;
}

ESP32Encoder &emulator_encoder()
{
    return g_emulator_input->emulatorEncoder();
}

bool emulator_mouse_button_read()
{
    return g_emulator_input &&
           g_emulator_input->readEmulatorMouseButton();
}
