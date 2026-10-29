// Result of one tag ranging cycle, and the sinks that consume it.
//
// The tag's ranging code only calls result_publish(). Outputs (serial, OLED,
// ESP-NOW) register a sink in setup() and never touch the ranging logic. The
// display node feeds results received over ESP-NOW through the same sinks.
#pragma once

#include <stdint.h>

#include "config.h"

struct RangingResult
{
    uint32_t time_ms;      // millis() when the cycle finished (or was received)
    uint8_t tag_id;        // 1-based TAG_ID
    uint8_t sequence;      // poll sequence number
    uint8_t beacon_seq;    // last beacon sequence received
    uint8_t mask;          // bit i set = anchor index i responded
    uint8_t num_anchors;   // valid entries in range_cm
    int16_t range_cm[UWB_MAX_ANCHORS];

    bool ok(int idx) const { return mask & (1 << idx); }
};

typedef void (*ResultSink)(const RangingResult &result);

#define RESULT_MAX_SINKS 4

// Returns false if all sink slots are taken.
bool result_sink_add(ResultSink sink);
void result_publish(const RangingResult &result);

// Built-in sinks.
void serial_sink_init(void);

#ifdef HAS_DISPLAY
// Starts the OLED and registers its sink. Returns false if the panel does
// not answer (a message is printed, the rest keeps running).
bool display_sink_init(void);
// First line of the screen, e.g. "TAG 1  beacon 23".
void display_set_header(const char *text);
// Position line below the anchor rows (only drawn with 4+ anchors, where
// the rows are small). time_ms is when the result was received.
void display_set_position(bool valid, float x_m, float y_m, uint32_t time_ms);
// Redraws at most every OLED_REFRESH_MS. Pass may_draw = false to skip this
// call, e.g. when the tag's ranging slot is about to start.
void display_tick(uint32_t now_ms, bool may_draw);
// The tag only draws when its next slot is further away than this, so an
// I2C flush (~25 ms) never delays ranging.
#define DISPLAY_SLOT_GUARD_MS 40
#endif

#ifdef ENABLE_ESPNOW
// Tag side: broadcasts every result over ESP-NOW (see espnow_protocol.h).
void espnow_sink_init(void);
// Sends a status packet every ESPNOW_STATUS_MS while not synced, so the
// display can tell "no beacon" from "tag off".
void espnow_sink_tick(uint32_t now_ms, bool synced);
#endif
