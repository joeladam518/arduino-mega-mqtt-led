---
name: build-and-flash
description: Compile, inspect flash/SRAM usage, upload, and serial-monitor the Arduino Mega 2560 firmware via Arduino CLI. Use after editing firmware files or changing sketch.yaml.
---

# Build and Flash (Arduino CLI)

## Prerequisites

- `arduino-cli` installed (`brew install arduino-cli`).
- Local `arduino_mega_mqtt_led/config.h` exists. If compiling for verification in a clean repo without one, temporarily copy `arduino_mega_mqtt_led/config_example.h` to `arduino_mega_mqtt_led/config.h` and remove it afterward.

## Steps

1. **Compile with warnings enabled**:
   ```sh
   make compile
   ```
   This runs `arduino-cli compile --warnings all --profile mega arduino_mega_mqtt_led`, automatically resolving `arduino:avr` (1.8.8), `Ethernet` (2.0.2), `ArduinoMqttClient` (0.1.8), and `ArduinoJson` (7.4.3) from `sketch.yaml`.

2. **Verify output**:
   - Zero compiler warnings in any file under `arduino_mega_mqtt_led/` (AVR core warnings in `cores/arduino/new.cpp` are upstream and expected under `--warnings all`).
   - Check flash and SRAM totals printed at the end. Keep global SRAM well under 50% of 8,192 bytes so the stack and transient `ArduinoJson` parse buffers have ample headroom.

3. **Upload to board** (only when requested and board is attached):
   ```sh
   arduino-cli board list
   make upload PORT=/dev/cu.usbmodemXXXX
   ```

4. **Monitor serial logs (115200 baud)**:
   ```sh
   make monitor PORT=/dev/cu.usbmodemXXXX
   ```
