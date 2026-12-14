// topics.h: compile-time MQTT topics and exact topic matching.

#pragma once

#include <stddef.h>
#include <string.h>
#include "config.h"

#define TOPIC_AVAILABILITY TOPIC_BASE "/availability"
#define TOPIC_LIGHT_SET    TOPIC_BASE "/light/set"
#define TOPIC_LIGHT_STATE  TOPIC_BASE "/light/state"
#define TOPIC_POWER_SET    TOPIC_BASE "/power/set"
#define TOPIC_POWER_STATE  TOPIC_BASE "/power/state"

// Fixed Home Assistant MQTT discovery and birth topics
#define HA_DISCOVERY_TOPIC "homeassistant/device/" DEVICE_ID "/config"
#define HA_STATUS_TOPIC    "homeassistant/status"

// Exact match against a non-NUL-terminated topic or payload slice.
static inline bool topicEquals(const char *expected, const char *topic, size_t length)
{
    return strlen(expected) == length && strncmp(expected, topic, length) == 0;
}
