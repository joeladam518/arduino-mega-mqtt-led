# Agent Instructions — arduino-mega-mqtt-led

MQTT-controlled RGB LED strip and power switch firmware for an **Arduino Mega 2560** with an **Ethernet shield**, built with **Arduino CLI**.

## Hardware Target

- **Board**: Arduino Mega 2560 (`arduino:avr:mega`, ATmega2560 — 253,952 B flash, **8 KB SRAM**, 16 MHz)
- **Network**: Ethernet shield over SPI (`Ethernet` 2.0.2, DHCP with static IP fallback)
- **MQTT**: `ArduinoMqttClient` 0.1.8 + `ArduinoJson` 7.4.3 (pinned in `arduino_mega_mqtt_led/sketch.yaml`)
- **Pins** (configurable in `arduino_mega_mqtt_led/config.h`):
  - Red PWM → Pin `5` · Green PWM → Pin `7` · Blue PWM → Pin `6`
  - Power Switch (digital) → Pin `30`

## Repo Layout

- `arduino_mega_mqtt_led/` — Arduino CLI sketch (`sketch.yaml`, `.ino`, and modular `.h`/`.cpp` files)
  - `LightState.*`, `commands.*`, `discovery.*`, `topics.h`, `led.h` — portable C++11 core (zero Arduino dependencies)
  - `mqtt_handler.*`, `arduino_mega_mqtt_led.ino` — Mega hardware, Ethernet, and MQTT transport
  - `config_example.h` — committed template; copy to gitignored `config.h` for local builds
- `test/host/` — Host-side C++ unit tests (`tests.cpp` and fixed `config.h`)
- `scripts/test-host.sh` — Builds and runs host tests with ASan + UBSan
- `Makefile` — Shortcuts for `compile`, `upload`, `monitor`, `test`, `clean`
- `.agents/` — Shared project rules and skills (`.claude/rules` and `.claude/skills` symlink here)

## Common Commands

```sh
# Run host-side unit tests (no board needed)
make test

# Compile firmware using sketch.yaml profile (requires arduino_mega_mqtt_led/config.h)
make compile

# Flash and monitor Mega 2560
arduino-cli board list
make upload PORT=/dev/cu.usbmodemXXXX
make monitor PORT=/dev/cu.usbmodemXXXX
```

## Rules (`.agents/rules/`)

- `avr-firmware.md` — SRAM discipline, non-blocking `loop()`, AVR integer math, C++11 compatibility
- `mqtt-and-ha.md` — MQTT payload validation, streaming publishes, Home Assistant discovery alignment
- `testing.md` — Host testability, ASan/UBSan hygiene, no weakening failing tests
- `agent-files.md` — Source-of-truth conventions for `AGENTS.md`, `CLAUDE.md`, `.agents/`, and `.claude/`

## Skills (`.agents/skills/`)

- `build-and-flash` — Compile with `arduino-cli`, check flash/SRAM budgets, upload, and monitor
- `host-tests` — Run, add, and debug host-side C++ unit tests
- `mqtt-contract` — Add or change MQTT topics, effects, or Home Assistant discovery entities across all files

## Verification Before Finishing

1. Run `make test` and confirm all checks pass with zero warnings or sanitizer errors.
2. Run `make compile` (using `config.h` or a temporary copy of `config_example.h`) and confirm zero warnings in project files and healthy flash/SRAM usage.
3. Update `README.md` if hardware pins, MQTT topics, or Home Assistant entities change.
