---
paths:
  - "test/**"
  - "scripts/test-host.sh"
  - "Makefile"
---

# Testing Rules

- **Host tests run without hardware**: `make test` (`scripts/test-host.sh`) compiles the portable core natively with `-std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined`.
- **Use deterministic synthetic timestamps**: Test fades, `colorloop`, late frames, and `uint32_t` rollover by passing explicit `nowMs` values to `LightState` — never `sleep()`.
- **Isolate local config**: `scripts/test-host.sh` must always compile against `test/host/config.h` and never read a developer's local `arduino_mega_mqtt_led/config.h`.
- **Validate outgoing JSON**: Deserialize `serializeLightStatus()` and `serializeDiscovery()` output with `ArduinoJson` in tests to guarantee Home Assistant schema compliance.
- **Never weaken or skip failing tests**: Fix the code, or explain why a test expectation changed and confirm before updating it.
