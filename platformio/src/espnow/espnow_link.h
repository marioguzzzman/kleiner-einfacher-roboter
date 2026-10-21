#pragma once

#include <stdint.h>

// Start WiFi in station mode (no access point needed), fix the radio to
// ESPNOW_CHANNEL, initialise ESP-NOW and add the broadcast peer.
// Returns false and prints a '#' message on failure.
bool espnow_link_begin(void);

// Broadcast address used by the tag.
extern const uint8_t ESPNOW_BROADCAST_ADDR[6];
