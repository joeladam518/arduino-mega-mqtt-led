// LightState.cpp: non-blocking RGB fade and rainbow colorloop state machine.
//
// Uses pure integer math sized for 8-bit AVR (no floating point or 64-bit division
// during rendering) and computes output directly from millis() so animations are
// immediately interruptible and never drift.

#include "config.h"
#include "LightState.h"

// Ease-in duration when starting colorloop without an explicit transition
#define LOOP_BLEND_MS 1000UL

// 6 segments of 255 steps each around the RGB hue wheel (0..1529)
#define HUE_STEPS (6UL * 255UL)

static RGB_t hueToRgb(uint16_t hue)
{
    uint8_t sector = (uint8_t)(hue / 255U);
    uint8_t rising = (uint8_t)(hue - (uint16_t)sector * 255U);
    uint8_t falling = (uint8_t)(255U - rising);

    switch (sector) {
        case 0:
            return { 255, rising, 0 };
        case 1:
            return { falling, 255, 0 };
        case 2:
            return { 0, 255, rising };
        case 3:
            return { 0, falling, 255 };
        case 4:
            return { rising, 0, 255 };
        default:
            return { 255, 0, falling };
    }
}

// Scales one 8-bit channel by brightness using 16-bit AVR-friendly math.
static uint8_t scaleChannel(uint8_t value, uint8_t brightness)
{
    return (uint8_t)(((uint16_t)value * brightness + 127U) / 255U);
}

// Linear integer interpolation between two channels over [0, duration].
static uint8_t blendChannel(uint8_t from, uint8_t to, uint32_t elapsed, uint32_t duration)
{
    int32_t delta = (int32_t)to - (int32_t)from;
    return (uint8_t)((int32_t)from + (delta * (int32_t)elapsed) / (int32_t)duration);
}

LightState::LightState(void) :
    on(false),
    color{ 255, 255, 255 },
    brightness(255),
    effect(EFFECT_SOLID),
    power(false),
    displayed{ 0, 0, 0 },
    fading(false),
    fadeFrom{ 0, 0, 0 },
    fadeStartMs(0),
    fadeDurationMs(0),
    loopStartMs(0)
{
}

bool LightState::isLoopShowing(void) const
{
    return on && effect == EFFECT_COLORLOOP;
}

RGB_t LightState::target(uint32_t nowMs) const
{
    if (!on) {
        return { 0, 0, 0 };
    }

    RGB_t base = color;
    if (effect == EFFECT_COLORLOOP) {
        uint32_t position = (nowMs - loopStartMs) % LOOP_CYCLE_MS;

        // Avoid 64-bit division on 8-bit AVR for any cycle up to ~46 minutes
#if LOOP_CYCLE_MS <= (0xFFFFFFFFUL / HUE_STEPS)
        uint16_t hue = (uint16_t)((position * HUE_STEPS) / LOOP_CYCLE_MS);
#else
        uint16_t hue = (uint16_t)(((uint64_t)position * HUE_STEPS) / LOOP_CYCLE_MS);
#endif
        base = hueToRgb(hue);
    }

    return {
        scaleChannel(base.r, brightness),
        scaleChannel(base.g, brightness),
        scaleChannel(base.b, brightness)
    };
}

void LightState::apply(const LightCommand_t &command, uint32_t nowMs)
{
    RGB_t from = render(nowMs);
    bool loopWasShowing = isLoopShowing();

    if (command.hasColor) {
        color = command.color;
        effect = EFFECT_SOLID;
        on = true;
    }

    if (command.hasBrightness) {
        brightness = command.brightness;
    }

    if (command.hasEffect) {
        effect = command.effect;
        if (effect == EFFECT_COLORLOOP) {
            on = true;
        }
    }

    // Explicit state always wins
    if (command.hasState) {
        on = command.on;
    }

    bool loopStarting = !loopWasShowing && isLoopShowing();
    if (loopStarting) {
        loopStartMs = nowMs;
    }

    if (command.hasTransition) {
        fadeDurationMs = command.transitionMs;
    } else {
        fadeDurationMs = loopStarting ? LOOP_BLEND_MS : 0;
    }

    fading = fadeDurationMs > 0;
    fadeFrom = from;
    fadeStartMs = nowMs;
}

void LightState::setPower(bool powerOn)
{
    power = powerOn;
}

RGB_t LightState::render(uint32_t nowMs)
{
    RGB_t to = target(nowMs);

    uint32_t elapsed = nowMs - fadeStartMs;
    if (fading && elapsed >= fadeDurationMs) {
        fading = false;
    }

    if (!fading) {
        displayed = to;
        return displayed;
    }

    displayed.r = blendChannel(fadeFrom.r, to.r, elapsed, fadeDurationMs);
    displayed.g = blendChannel(fadeFrom.g, to.g, elapsed, fadeDurationMs);
    displayed.b = blendChannel(fadeFrom.b, to.b, elapsed, fadeDurationMs);

    return displayed;
}

bool LightState::isAnimating(void) const
{
    return fading || isLoopShowing();
}

LightStatus_t LightState::status(void) const
{
    LightStatus_t current = {};
    current.on = on;
    current.color = color;
    current.brightness = brightness;
    current.effect = effect;
    current.power = power;

    return current;
}
