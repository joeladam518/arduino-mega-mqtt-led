---
paths:
  - "arduino_mega_mqtt_led/commands.*"
  - "arduino_mega_mqtt_led/discovery.*"
  - "arduino_mega_mqtt_led/topics.h"
  - "arduino_mega_mqtt_led/mqtt_handler.*"
  - "arduino_mega_mqtt_led/config_example.h"
---

# MQTT & Home Assistant Rules

- **Validate every incoming byte**: Treat network payloads as untrusted. Enforce `COMMAND_PAYLOAD_MAX` (256 bytes), reject partial/malformed payloads as a whole, and match topics by exact length (`topicEquals`).
- **Always use sized streaming publishes**: Pass the exact byte length to `mqttClient.beginMessage(topic, length, retain, qos)` so `ArduinoMqttClient` streams directly without allocating its internal TX buffer.
- **Never publish QoS 1 inside `onMqttMessage`**: `endMessage()` for QoS 1 calls `poll()` while waiting for PUBACK. Set dirty/announcement flags in the callback and perform publishes from `mqttLoop()` after `poll()` returns.
- **Keep discovery in PROGMEM**: `discovery.cpp` is the single source of truth via `writeDiscovery()`. Keep `measureDiscovery()`, `serializeDiscovery()`, and MQTT streaming backed by the same writer.
- **Keep topics and effects aligned**: Any change to topic names, `effect_list`, or Home Assistant entities must match across `topics.h`, `commands.cpp`, `discovery.cpp`, `test/host/tests.cpp`, and `README.md`.
- **Never commit secrets**: Real MAC/IP/MQTT credentials live only in gitignored `arduino_mega_mqtt_led/config.h`. Keep `config_example.h` using placeholder values.
