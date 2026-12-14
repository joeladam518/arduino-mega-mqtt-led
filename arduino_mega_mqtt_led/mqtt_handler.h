// mqtt_handler.h: Ethernet + ArduinoMqttClient transport layer for Arduino Mega.

#pragma once

#include <stdint.h>
#include "LightState.h"

typedef void (*LightCommandHandlerFn)(const LightCommand_t &command, uint32_t nowMs);
typedef void (*PowerCommandHandlerFn)(bool on);

// Initializes Ethernet (DHCP with static IP fallback) and configures MQTT settings.
void mqttBegin(LightCommandHandlerFn onLight, PowerCommandHandlerFn onPower);

// Non-blocking network maintenance, reconnects, incoming dispatch, and pending publishes.
void mqttLoop(const LightState &state, uint32_t nowMs);

// Marks light/power status to be published on the next loop pass.
void mqttMarkStatusDirty(void);
