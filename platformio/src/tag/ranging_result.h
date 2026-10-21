// Result of one tag ranging cycle, and the sinks that consume it.
//
// Ranging code only calls result_publish(). Outputs (serial, OLED, and later
// e.g. an -DENABLE_WIFI module) register a sink in setup() and never touch
// the ranging logic.
#pragma once

#include <stdint.h>

#include "config.h"

struct RangingResult
{
    uint32_t time_ms;      // millis() when the cycle finished
    uint8_t sequence;      // poll sequence number
    uint8_t beacon_seq;    // last beacon sequence received
    uint8_t mask;          // bit i set = anchor index i responded
    int16_t range_cm[UWB_NUM_ANCHORS];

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
void display_sink_init(void);
// Redraws at most every OLED_REFRESH_MS, and only when the next ranging slot
// starts more than DISPLAY_SLOT_GUARD_MS from now (ms_to_slot), so an I2C
// flush never delays ranging.
void display_tick(uint32_t now_ms, bool synced, uint32_t ms_to_slot);
#define DISPLAY_SLOT_GUARD_MS 40
#endif
