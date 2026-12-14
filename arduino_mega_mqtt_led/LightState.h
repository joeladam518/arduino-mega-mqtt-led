// LightState.h: non-blocking clock-driven RGB and power switch state machine.
//
// No Arduino or hardware dependencies so host tests can drive it with synthetic timestamps.

#pragma once

#include <stdint.h>
#include "commands.h"
#include "led.h"

// Animation frame interval (20 ms = 50 FPS)
#define FRAME_MS 20UL

class LightState
{
private:
    bool on;
    RGB_t color;
    uint8_t brightness;
    LightEffect_t effect;
    bool power;

    RGB_t displayed;

    bool fading;
    RGB_t fadeFrom;
    uint32_t fadeStartMs;
    uint32_t fadeDurationMs;

    uint32_t loopStartMs;

    bool isLoopShowing(void) const;
    RGB_t target(uint32_t nowMs) const;

public:
    LightState(void);

    void apply(const LightCommand_t &command, uint32_t nowMs);
    void setPower(bool powerOn);
    RGB_t render(uint32_t nowMs);
    bool isAnimating(void) const;
    LightStatus_t status(void) const;
};
