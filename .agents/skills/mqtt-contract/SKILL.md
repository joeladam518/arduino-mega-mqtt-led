---
name: mqtt-contract
description: Add or update an MQTT topic, light effect, command key, or Home Assistant discovery entity cleanly across the firmware, host tests, and documentation. Use whenever changing the MQTT API or Home Assistant entities.
---

# Updating the MQTT & Home Assistant Contract

Keep all layers in sync whenever topics, JSON schemas, effects, or Home Assistant entities change.

## Checklist

1. **Topics (`arduino_mega_mqtt_led/topics.h`)**
   - Define new compile-time topic macros concatenated from `TOPIC_BASE`.

2. **Commands & Status (`arduino_mega_mqtt_led/commands.h`, `commands.cpp`)**
   - Update structs/enums (`LightEffect_t`, `LightCommand_t`, `LightStatus_t`).
   - Validate all new fields strictly in `parseLightCommand()` / `parseOnOff()`.
   - Update `serializeLightStatus()` and check `STATUS_PAYLOAD_MAX` still has room.

3. **State Machine (`arduino_mega_mqtt_led/LightState.h`, `LightState.cpp`)**
   - Implement behavior with pure integer math and `millis()` timestamps (no blocking, no Arduino headers).

4. **Home Assistant Discovery (`arduino_mega_mqtt_led/discovery.h`, `discovery.cpp`)**
   - Update `DISCOVERY_JSON_LITERAL` (kept in `PROGMEM`).
   - Ensure `effect_list` matches `parseEffect()` exactly, and every entity has a unique `unique_id` and `availability_topic`.
   - Confirm `DISCOVERY_PAYLOAD_MAX` remains larger than `measureDiscovery()`.

5. **Transport & Hardware (`arduino_mega_mqtt_led/mqtt_handler.cpp`, `arduino_mega_mqtt_led.ino`)**
   - Subscribe to any new command topics in `subscribeAll()`.
   - Dispatch with exact `topicEquals()` in `onMqttMessage()`.
   - Publish new retained states from `publishStatus()` (never QoS 1 inside `onMqttMessage()`).

6. **Tests & Docs (`test/host/tests.cpp`, `README.md`)**
   - Add positive and negative parser tests, state behavior tests, and discovery JSON assertions.
   - Update the MQTT reference and Home Assistant manual YAML tables in `README.md`.
   - Run `make test` and `make compile`.
