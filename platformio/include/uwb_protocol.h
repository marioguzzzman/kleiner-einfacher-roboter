// Frame layout and function codes of the Makerfabs multi-anchor/multi-tag
// protocol, shared by anchor and tag (values unchanged from upstream).
//
// Every frame starts with an IEEE 802.15.4 data header:
//   [0..1] 0x41 0x88  frame control
//   [2]    sequence number
//   [3..4] PAN ID (LE)
//   [5..6] destination address (LE, 0xFFFF = broadcast)
//   [7..8] source address (LE)
//   [9]    function code
#pragma once

#include <stdint.h>

#define FUNC_POLL     0xE0
#define FUNC_RESPONSE 0xE1
#define FUNC_REPORT   0xE2
#define FUNC_BEACON   0xE3

#define FRAME_SEQ_IDX  2
#define FRAME_PAN_IDX  3
#define FRAME_DST_IDX  5
#define FRAME_SRC_IDX  7
#define FRAME_FUNC_IDX 9

// Response: anchor's poll RX and response TX timestamps (32-bit each).
#define RESP_POLL_RX_TS_IDX 10
#define RESP_TX_TS_IDX      14

// Beacon: sequence, TDMA frame length and slot length (ms, LE).
#define BEACON_SEQ_IDX   10
#define BEACON_FRAME_IDX 11
#define BEACON_SLOT_IDX  13

// Report: response mask, then UWB_MAX_ANCHORS x int16 range in cm (LE).
#define REPORT_MASK_IDX  10
#define REPORT_RANGE_IDX 11

#define RX_BUF_LEN 32

static inline uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static inline void write_u16_le(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
}
