// discovery.cpp: builds the Home Assistant MQTT device discovery payload.
//
// See https://www.home-assistant.io/integrations/mqtt/ (device discovery).
//
// On AVR, the entire JSON string is kept in PROGMEM (flash) and streamed out in small
// chunks, keeping SRAM usage near zero while remaining 100% testable on host.

#include "config.h"
#include "discovery.h"

#include <string.h>

#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

#include "topics.h"

#define DISCOVERY_JSON_LITERAL \
    "{" \
    "\"dev\":{" \
        "\"ids\":\"" DEVICE_ID "\"," \
        "\"name\":\"" DEVICE_NAME "\"," \
        "\"mf\":\"Arduino\"," \
        "\"mdl\":\"Mega 2560\"" \
    "}," \
    "\"o\":{" \
        "\"name\":\"arduino-mega-mqtt-led\"," \
        "\"url\":\"https://github.com/joeladam518/arduino-mega-mqtt-led\"" \
    "}," \
    "\"cmps\":{" \
        "\"rgb\":{" \
            "\"p\":\"light\"," \
            "\"name\":\"RGB\"," \
            "\"unique_id\":\"" DEVICE_ID "_rgb\"," \
            "\"schema\":\"json\"," \
            "\"command_topic\":\"" TOPIC_LIGHT_SET "\"," \
            "\"state_topic\":\"" TOPIC_LIGHT_STATE "\"," \
            "\"availability_topic\":\"" TOPIC_AVAILABILITY "\"," \
            "\"brightness\":true," \
            "\"flash\":false," \
            "\"effect\":true," \
            "\"supported_color_modes\":[\"rgb\"]," \
            "\"effect_list\":[\"colorloop\",\"solid\"]" \
        "}," \
        "\"power\":{" \
            "\"p\":\"switch\"," \
            "\"name\":\"Power\"," \
            "\"unique_id\":\"" DEVICE_ID "_power\"," \
            "\"command_topic\":\"" TOPIC_POWER_SET "\"," \
            "\"state_topic\":\"" TOPIC_POWER_STATE "\"," \
            "\"availability_topic\":\"" TOPIC_AVAILABILITY "\"" \
        "}" \
    "}" \
    "}"

#ifdef __AVR__
static const char DISCOVERY_JSON[] PROGMEM = DISCOVERY_JSON_LITERAL;
#else
static const char DISCOVERY_JSON[] = DISCOVERY_JSON_LITERAL;
#endif

static const size_t DISCOVERY_JSON_LEN = sizeof(DISCOVERY_JSON) - 1;

typedef struct BufferSink {
    char *output;
    size_t capacity;
    size_t written;
} BufferSink_t;

static bool writeToBuffer(const char *data, size_t length, void *context)
{
    BufferSink_t *sink = (BufferSink_t *)context;
    if (length > sink->capacity - sink->written) {
        return false;
    }

    memcpy(sink->output + sink->written, data, length);
    sink->written += length;
    return true;
}

bool writeDiscovery(DiscoveryWriteFn write, void *context)
{
    if (write == NULL) {
        return false;
    }

#ifdef __AVR__
    char chunk[64];
    size_t offset = 0;

    while (offset < DISCOVERY_JSON_LEN) {
        size_t chunkLen = DISCOVERY_JSON_LEN - offset;
        if (chunkLen > sizeof(chunk)) {
            chunkLen = sizeof(chunk);
        }

        memcpy_P(chunk, DISCOVERY_JSON + offset, chunkLen);
        if (!write(chunk, chunkLen, context)) {
            return false;
        }

        offset += chunkLen;
    }

    return true;
#else
    return write(DISCOVERY_JSON, DISCOVERY_JSON_LEN, context);
#endif
}

size_t measureDiscovery(void)
{
    return DISCOVERY_JSON_LEN;
}

size_t serializeDiscovery(char *output, size_t size)
{
    if (output == NULL || size == 0) {
        return 0;
    }

    // Reserve 1 byte for the NUL terminator
    if (DISCOVERY_JSON_LEN >= size) {
        output[0] = '\0';
        return 0;
    }

    BufferSink_t sink = { output, size - 1, 0 };
    if (!writeDiscovery(writeToBuffer, &sink)) {
        output[0] = '\0';
        return 0;
    }

    output[sink.written] = '\0';
    return sink.written;
}
