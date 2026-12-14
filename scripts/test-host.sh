#!/usr/bin/env bash
# Builds and runs the host-side unit tests on this computer (no Arduino board needed).

set -Eeo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
sketch="$root/arduino_mega_mqtt_led"

find_arduinojson() {
    if [ -n "${ARDUINOJSON_SRC:-}" ] && [ -f "$ARDUINOJSON_SRC/ArduinoJson.h" ]; then
        echo "$ARDUINOJSON_SRC"
        return 0
    fi

    local candidates=(
        "$HOME/Library/Arduino15/internal"/ArduinoJson_7*/ArduinoJson/src
        "$HOME/.arduino15/internal"/ArduinoJson_7*/ArduinoJson/src
        "$HOME/Documents/Arduino/libraries/ArduinoJson/src"
        "$HOME/Arduino/libraries/ArduinoJson/src"
    )

    local dir
    for dir in "${candidates[@]}"; do
        if [ -f "$dir/ArduinoJson.h" ]; then
            echo "$dir"
            return 0
        fi
    done

    return 1
}

if ! json="$(find_arduinojson)"; then
    echo "Error: ArduinoJson 7 headers not found." >&2
    echo "Run 'make compile' once (or 'arduino-cli lib install ArduinoJson'), or set ARDUINOJSON_SRC." >&2
    exit 1
fi

output="$(mktemp -d)"
trap 'rm -rf "$output"' EXIT

# Copy portable sources without any local config.h so test/host/config.h is used instead
mkdir "$output/src"
cp "$sketch/led.h" \
   "$sketch/topics.h" \
   "$sketch/commands.h" \
   "$sketch/commands.cpp" \
   "$sketch/LightState.h" \
   "$sketch/LightState.cpp" \
   "$sketch/discovery.h" \
   "$sketch/discovery.cpp" \
   "$output/src/"

c++ -std=c++11 -Wall -Wextra -Werror -g \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -I"$root/test/host" \
    -I"$output/src" \
    -isystem "$json" \
    "$root/test/host/tests.cpp" \
    "$output/src/commands.cpp" \
    "$output/src/discovery.cpp" \
    "$output/src/LightState.cpp" \
    -o "$output/tests"

"$output/tests"
