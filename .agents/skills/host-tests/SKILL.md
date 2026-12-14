---
name: host-tests
description: Run, add, or debug the host-side C++ unit test suite for LightState, command parsing, status serialization, topic matching, and Home Assistant discovery. Use after changing any portable logic in arduino_mega_mqtt_led/.
---

# Host Unit Tests

## Run the suite

```sh
make test
```

`scripts/test-host.sh` copies only the portable headers and `.cpp` files into a temporary directory (excluding any local `config.h`), compiles them against `test/host/config.h` with `-std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined`, and runs `test/host/tests.cpp`.

## Locating ArduinoJson

`scripts/test-host.sh` automatically searches:
1. `ARDUINOJSON_SRC` environment variable (if set)
2. Arduino CLI profile cache (`~/Library/Arduino15/internal/ArduinoJson_7*/ArduinoJson/src` or `~/.arduino15/internal/...`)
3. User Arduino libraries (`~/Documents/Arduino/libraries/ArduinoJson/src` or `~/Arduino/libraries/ArduinoJson/src`)

If headers are not found, run `make compile` once (or `arduino-cli lib install ArduinoJson`) to populate the cache.

## Adding a test

1. Add a `static void test_<behavior>(void)` function in `test/host/tests.cpp` using `CHECK(...)`.
2. Register the new function in `main()` at the bottom of `test/host/tests.cpp`.
3. Use explicit `nowMs` timestamps for time-dependent tests (fades, `colorloop`, rollover) — never `sleep()`.
4. Run `make test` and confirm zero warnings, zero sanitizer errors, and `0 failed`.
