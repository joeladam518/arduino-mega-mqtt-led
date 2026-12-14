---
paths:
  - "arduino_mega_mqtt_led/**"
---

# AVR Firmware Rules (Arduino Mega 2560)

- **Respect 8 KB SRAM**: Avoid permanent heap allocations, large static buffers, and Arduino `String` in hot paths. Store constant strings in flash (`F("...")`, `PSTR(...)`, `PROGMEM`) and keep `LightState`/command payloads compact.
- **Never block `loop()`**: Do not call `delay()` in `loop()`, animations, or reconnect logic. Drive fades, `colorloop`, and reconnect backoff from `millis()` using unsigned subtraction (`nowMs - startMs`) so 49.7-day rollover is safe.
- **Use AVR-friendly math in the render path**: Keep `LightState::render()` free of floating-point arithmetic and 64-bit integer division (`uint16_t` for channel scaling, `int32_t` for fade blending, `uint32_t` for hue position).
- **Avoid redundant PWM writes**: Only call `analogWrite()` when the rendered RGB values actually change.
- **Keep portable core hardware-free**: `led.h`, `topics.h`, `commands.*`, `LightState.*`, and `discovery.*` must not include `<Arduino.h>`, `<Ethernet.h>`, or `<ArduinoMqttClient.h>` so host tests compile natively.
- **Stay C++11 compatible**: `arduino:avr` compiles with `avr-gcc 7.3.0` (`-std=gnu++11`). Avoid C++14/17-only syntax in sketch files.
- **Follow standard C++ formatting**: 4-space indentation, K&R braces, blank lines between functions, no single-line `if`/loop bodies.
