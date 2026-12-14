// discovery.h: Home Assistant MQTT device discovery payload generator.
//
// Streams directly from flash (PROGMEM on AVR) through a write callback so the Mega
// does not need to hold a ~1 KB JSON buffer or DOM in SRAM.

#pragma once

#include <stddef.h>

// Upper bound used by host tests when buffering the full discovery JSON
#define DISCOVERY_PAYLOAD_MAX 1536

// Sink callback invoked with chunks of JSON bytes. Return false to abort.
typedef bool (*DiscoveryWriteFn)(const char *data, size_t length, void *context);

// Streams the discovery JSON into the provided sink. Returns true on success.
bool writeDiscovery(DiscoveryWriteFn write, void *context);

// Returns exact byte length of the discovery JSON (excluding NUL terminator).
size_t measureDiscovery(void);

// Writes NUL-terminated discovery JSON into output. Returns byte length, or 0 if it didn't fit.
size_t serializeDiscovery(char *output, size_t size);
