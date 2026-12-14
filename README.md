# arduino-mega-mqtt-led

MQTT-controlled RGB LED strip and power switch firmware for an **Arduino Mega 2560** with an **Ethernet shield**, built with **Arduino CLI**.

It does three things:

1. Switches a digital power output on and off.
2. Sets the RGB strip color, brightness, and smooth transition fades.
3. Runs a rainbow `colorloop` that drifts smoothly through the hue wheel.

A new color breaks the loop immediately. Switching power never interrupts a fade or the color loop.

## Hardware

| Component | Pin | Setting in `config.h` |
| --- | --- | --- |
| Red channel (PWM) | `5` | `RED_PIN` |
| Green channel (PWM) | `7` | `GREEN_PIN` |
| Blue channel (PWM) | `6` | `BLUE_PIN` |
| Power switch (digital) | `30` | `POWER_PIN` |
| Network | SPI | Ethernet shield (DHCP with static IP fallback) |

Everything starts off after a power cycle or reset.

## Quick Start (Arduino CLI)

1. Install [Arduino CLI](https://arduino.github.io/arduino-cli/).
2. Create your local config and fill in your Ethernet, MQTT, and device settings (`config.h` is gitignored):

   ```sh
   cp arduino_mega_mqtt_led/config_example.h arduino_mega_mqtt_led/config.h
   ```

3. Compile the sketch (`sketch.yaml` pins the `arduino:avr` core and `Ethernet`, `ArduinoMqttClient`, and `ArduinoJson` libraries):

   ```sh
   make compile
   ```

4. Find your Mega's USB port and upload:

   ```sh
   arduino-cli board list
   make upload PORT=/dev/cu.usbmodemXXXX
   ```

5. Watch serial logs at `115200` baud:

   ```sh
   make monitor PORT=/dev/cu.usbmodemXXXX
   ```

## Tests

The light state machine, JSON command parser, status serializer, topic matcher, and Home Assistant discovery generator have no hardware dependencies and run natively on your computer:

```sh
make test
```

The test suite lives in [test/host/tests.cpp](test/host/tests.cpp) and compiles with AddressSanitizer and UndefinedBehaviorSanitizer enabled.

## How It Works

- **Non-blocking animations**: `LightState` computes the color directly from `millis()` at 50 FPS (`FRAME_MS = 20`) instead of looping with `delay()`. Commands interrupt fades or `colorloop` immediately, and late frames never stretch a fade.
- **AVR-friendly math**: Uses 16-bit brightness scaling and 32-bit integer interpolation (no floating point or 64-bit division in the render loop), and skips redundant `analogWrite()` calls when the RGB output has not changed.
- **Low-SRAM MQTT (`ArduinoMqttClient`)**: Uses sized streaming publishes (`beginMessage` with exact length) so the Home Assistant discovery JSON streams directly from `PROGMEM` (flash) to the Ethernet shield with zero static payload buffer in SRAM.
- **Non-blocking reconnects**: If the broker drops or the Ethernet cable is unplugged, the board retries every 5 seconds without blocking `loop()`, so running animations keep going.

## MQTT Reference

`<base>` is `TOPIC_BASE` from `config.h`.

| Topic | Direction | Payload |
| --- | --- | --- |
| `<base>/light/set` | To device | JSON (see below) |
| `<base>/light/state` | From device, retained | JSON (see below) |
| `<base>/power/set` | To device | `ON` or `OFF` |
| `<base>/power/state` | From device, retained | `ON` or `OFF` |
| `<base>/availability` | From device, retained | `online` or `offline` (LWT) |
| `homeassistant/device/<DEVICE_ID>/config` | From device | Home Assistant device discovery |
| `homeassistant/status` | To device | `online` triggers re-announcing discovery and state |

### Light Command (`<base>/light/set`)

Every key is optional; a message only changes what it mentions (256-byte limit). Invalid payloads are ignored.

```json
{"state": "ON", "color": {"r": 255, "g": 0, "b": 0}, "brightness": 255, "transition": 2, "effect": "colorloop"}
```

| Key | Values | Notes |
| --- | --- | --- |
| `state` | `"ON"`, `"OFF"` | Turning off remembers color and effect |
| `color` | `{"r", "g", "b"}`, `0–255` | All three required; stops `colorloop` and turns light on |
| `brightness` | `0–255` | Scales color or loop without changing stored color |
| `transition` | `0–3600` | Fade time in seconds (decimals supported) |
| `effect` | `"colorloop"`, `"solid"` | `colorloop` eases in over 1s if no transition is given |

### Light State (`<base>/light/state`)

```json
{"state": "ON", "color_mode": "rgb", "brightness": 255, "effect": "solid", "color": {"r": 255, "g": 0, "b": 0}}
```

### Examples

```sh
# Set color immediately
mosquitto_pub -h <broker> -t mega_rgb/light/set -m '{"color":{"r":255,"g":0,"b":0}}'

# Fade to blue over 2 seconds
mosquitto_pub -h <broker> -t mega_rgb/light/set -m '{"color":{"r":0,"g":0,"b":255},"transition":2}'

# Start the rainbow color loop
mosquitto_pub -h <broker> -t mega_rgb/light/set -m '{"effect":"colorloop"}'

# Toggle the power switch without disturbing the loop
mosquitto_pub -h <broker> -t mega_rgb/power/set -m ON
mosquitto_pub -h <broker> -t mega_rgb/power/set -m OFF

# Watch everything the device publishes
mosquitto_sub -h <broker> -v -t 'mega_rgb/#'
```

## Home Assistant

The board announces itself automatically via MQTT device discovery under **Settings > Devices & services > MQTT** using `DEVICE_NAME`, exposing two entities:

| Entity | Type | Controls |
| --- | --- | --- |
| RGB | Light | On/off, RGB color, brightness, transition, and `colorloop`/`solid` effects |
| Power | Switch | Digital power switch (`POWER_PIN`) |

Both entities go unavailable via MQTT Last Will if the board loses power or disconnects, and re-announce automatically whenever Home Assistant restarts.

### Manual YAML (if discovery is disabled)

```yaml
mqtt:
  - light:
      schema: json
      name: Mega RGB
      unique_id: mega_rgb_rgb
      command_topic: mega_rgb/light/set
      state_topic: mega_rgb/light/state
      availability_topic: mega_rgb/availability
      brightness: true
      flash: false
      supported_color_modes: ["rgb"]
      effect: true
      effect_list: ["colorloop", "solid"]
  - switch:
      name: Mega Power
      unique_id: mega_rgb_power
      command_topic: mega_rgb/power/set
      state_topic: mega_rgb/power/state
      availability_topic: mega_rgb/availability
```

## Documentation & Agent Config

- [AGENTS.md](AGENTS.md) — Project conventions, commands, and rules/skills index for AI coding agents
- [CLAUDE.md](CLAUDE.md) — Imports `@AGENTS.md` for Claude Code (`.claude/rules` and `.claude/skills` symlink into `.agents/`)

## License

GPL-3.0 — see [LICENSE](LICENSE).
