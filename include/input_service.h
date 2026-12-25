#pragma once

#include "worker_handoff.h"

#include <ESP32Encoder.h>

#include "TouchSensor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "freertos/task.h"

struct InputSnapshot
{
    uint32_t edge_us = 0;
    bool floppy = false;
    bool alarm = false;
    bool clock = false;
    bool touch = false;
};

class InputService
{
public:
    InputService();

    void begin();
    bool startTask();
    bool suspendTask();
    void resumeTask();

    InputSnapshot read();
    int encoderPosition() const;
    void setEncoderPosition(int value);
    bool discreteTouchPressed() const;
    bool readEmulatorMouseButton();
    ESP32Encoder &emulatorEncoder();

private:
    static void taskEntry(void *context);
    void runTask();
    void sample();
    bool previous_alarm = false;
    bool previous_clock = false;
    bool previous_touch = false;

    TouchSensor touch_;
    ESP32Encoder encoder_;
    InputSnapshot state_;
    bool touch_pressed_ = false;
    mutable portMUX_TYPE state_mux_ = portMUX_INITIALIZER_UNLOCKED;
    WorkerHandoff handoff_;
    TaskHandle_t task_handle_ = nullptr;
};

void bind_emulator_input(InputService &input);
ESP32Encoder &emulator_encoder();
bool emulator_mouse_button_read();
