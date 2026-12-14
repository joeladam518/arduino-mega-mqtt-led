// commands.cpp: parses incoming Home Assistant MQTT JSON commands and formats status.

#include "commands.h"

#include <stdio.h>
#include <string.h>

#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

#include <ArduinoJson.h>

// Maximum transition of 1 hour keeps fade interpolation inside 32-bit signed math
#define TRANSITION_MAX_SECONDS 3600.0f

static bool parseState(JsonVariantConst value, bool *on)
{
    const char *state = value.as<const char *>();
    if (state == NULL) {
        return false;
    }

    return parseOnOff(state, strlen(state), on);
}

static bool parseColor(JsonVariantConst value, RGB_t *color)
{
    JsonVariantConst r = value["r"];
    JsonVariantConst g = value["g"];
    JsonVariantConst b = value["b"];

    if (!r.is<uint8_t>() || !g.is<uint8_t>() || !b.is<uint8_t>()) {
        return false;
    }

    color->r = r.as<uint8_t>();
    color->g = g.as<uint8_t>();
    color->b = b.as<uint8_t>();

    return true;
}

static bool parseTransition(JsonVariantConst value, uint32_t *transitionMs)
{
    if (!value.is<float>()) {
        return false;
    }

    float seconds = value.as<float>();
    if (!(seconds >= 0.0f && seconds <= TRANSITION_MAX_SECONDS)) {
        return false;
    }

    *transitionMs = (uint32_t)(seconds * 1000.0f + 0.5f);

    return true;
}

static bool parseEffect(JsonVariantConst value, LightEffect_t *effect)
{
    const char *name = value.as<const char *>();
    if (name == NULL) {
        return false;
    }

    if (strcmp(name, "colorloop") == 0) {
        *effect = EFFECT_COLORLOOP;
        return true;
    }

    if (strcmp(name, "solid") == 0) {
        *effect = EFFECT_SOLID;
        return true;
    }

    return false;
}

bool parseLightCommand(const char *payload, size_t length, LightCommand_t *command)
{
    if (payload == NULL || command == NULL || length > COMMAND_PAYLOAD_MAX) {
        return false;
    }

    JsonDocument doc;
    if (deserializeJson(doc, payload, length) || !doc.is<JsonObjectConst>()) {
        return false;
    }

    memset(command, 0, sizeof(*command));
    JsonObjectConst root = doc.as<JsonObjectConst>();

    if (root["state"].is<JsonVariantConst>()) {
        command->hasState = true;
        if (!parseState(root["state"], &command->on)) {
            return false;
        }
    }

    if (root["color"].is<JsonVariantConst>()) {
        command->hasColor = true;
        if (!parseColor(root["color"], &command->color)) {
            return false;
        }
    }

    if (root["brightness"].is<JsonVariantConst>()) {
        if (!root["brightness"].is<uint8_t>()) {
            return false;
        }
        command->hasBrightness = true;
        command->brightness = root["brightness"].as<uint8_t>();
    }

    if (root["transition"].is<JsonVariantConst>()) {
        command->hasTransition = true;
        if (!parseTransition(root["transition"], &command->transitionMs)) {
            return false;
        }
    }

    if (root["effect"].is<JsonVariantConst>()) {
        command->hasEffect = true;
        if (!parseEffect(root["effect"], &command->effect)) {
            return false;
        }
    }

    return true;
}

bool parseOnOff(const char *payload, size_t length, bool *on)
{
    if (payload == NULL || on == NULL) {
        return false;
    }

    if (length == 2 && strncmp(payload, "ON", 2) == 0) {
        *on = true;
        return true;
    }

    if (length == 3 && strncmp(payload, "OFF", 3) == 0) {
        *on = false;
        return true;
    }

    return false;
}

size_t serializeLightStatus(const LightStatus_t *status, char *output, size_t size)
{
    if (status == NULL || output == NULL || size == 0) {
        return 0;
    }

    const char *stateStr = status->on ? "ON" : "OFF";
    const char *effectStr = status->effect == EFFECT_COLORLOOP ? "colorloop" : "solid";

#ifdef __AVR__
    int written = snprintf_P(
        output,
        size,
        PSTR("{\"state\":\"%s\",\"color_mode\":\"rgb\",\"brightness\":%u,"
             "\"effect\":\"%s\",\"color\":{\"r\":%u,\"g\":%u,\"b\":%u}}"),
        stateStr,
        (unsigned int)status->brightness,
        effectStr,
        (unsigned int)status->color.r,
        (unsigned int)status->color.g,
        (unsigned int)status->color.b
    );
#else
    int written = snprintf(
        output,
        size,
        "{\"state\":\"%s\",\"color_mode\":\"rgb\",\"brightness\":%u,"
        "\"effect\":\"%s\",\"color\":{\"r\":%u,\"g\":%u,\"b\":%u}}",
        stateStr,
        (unsigned int)status->brightness,
        effectStr,
        (unsigned int)status->color.r,
        (unsigned int)status->color.g,
        (unsigned int)status->color.b
    );
#endif

    if (written < 0 || (size_t)written >= size) {
        output[0] = '\0';
        return 0;
    }

    return (size_t)written;
}
