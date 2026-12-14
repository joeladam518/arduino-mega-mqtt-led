// commands.h: parsed commands and status serialization.
//
// Decoupled from MQTT transport so parsing and serialization can be tested on host.

#pragma once

#include <stddef.h>
#include <stdint.h>
#include "led.h"

// Longest incoming command payload we accept
#define COMMAND_PAYLOAD_MAX 256

// Maximum serialized JSON status length (including NUL terminator)
#define STATUS_PAYLOAD_MAX 160

typedef enum LightEffect {
    EFFECT_SOLID = 0,
    EFFECT_COLORLOOP = 1,
} LightEffect_t;

// Every field is optional; each has* flag indicates whether the key was present.
typedef struct LightCommand {
    bool hasState;
    bool on;
    bool hasColor;
    RGB_t color;
    bool hasBrightness;
    uint8_t brightness;
    bool hasTransition;
    uint32_t transitionMs;
    bool hasEffect;
    LightEffect_t effect;
} LightCommand_t;

typedef struct LightStatus {
    bool on;
    RGB_t color;
    uint8_t brightness;
    LightEffect_t effect;
    bool power;
} LightStatus_t;

// Payloads do not need to be NUL-terminated. Returns false if invalid.
bool parseLightCommand(const char *payload, size_t length, LightCommand_t *command);
bool parseOnOff(const char *payload, size_t length, bool *on);

// Writes NUL-terminated JSON into output. Returns byte length written, or 0 if it didn't fit.
size_t serializeLightStatus(const LightStatus_t *status, char *output, size_t size);
