// Shared build-time configuration for the UWB anchors, tag and display node.
//
// Every value guarded by #ifndef can be overridden per environment with a
// -D flag in platformio.ini. The role and ID always come from the env.
#pragma once

// ---------------------------------------------------------------------------
// Role / ID (set per env in platformio.ini)
// ---------------------------------------------------------------------------
// ROLE_ANCHOR  - DW3000 anchor (ANCHOR_ID)
// ROLE_TAG     - DW3000 tag (TAG_ID)
// ROLE_DISPLAY - no UWB; shows a tag's results received over ESP-NOW
#if (defined(ROLE_ANCHOR) + defined(ROLE_TAG) + defined(ROLE_DISPLAY)) != 1
#error "Define exactly one of ROLE_ANCHOR / ROLE_TAG / ROLE_DISPLAY"
#else
#define UWB_ROLE_OK
#endif

// ---------------------------------------------------------------------------
// Anchor list — the ONE place to change when adding anchors.
// Anchor IDs are 1..UWB_NUM_ANCHORS. The tag listens for exactly this many
// responses, so reflash the tag after changing it.
// ---------------------------------------------------------------------------
#ifndef UWB_NUM_ANCHORS
#define UWB_NUM_ANCHORS 4
#endif

// Fixed by the report frame format (mask byte + 8 x int16 ranges).
#define UWB_MAX_ANCHORS 8

#if UWB_NUM_ANCHORS < 1 || UWB_NUM_ANCHORS > UWB_MAX_ANCHORS
#error "UWB_NUM_ANCHORS must be 1..8"
#endif

// On-air short address of anchor n (1-based). Upstream uses 0xA0..0xA7.
// Anchor 1 (0xA0) is the master that broadcasts the TDMA beacon.
#define UWB_ANCHOR_ADDR_BASE  0xA0
#define UWB_ANCHOR_ADDR(n)    (UWB_ANCHOR_ADDR_BASE + ((n) - 1))
#define UWB_MASTER_ANCHOR_ADDR UWB_ANCHOR_ADDR(1)

// Delay (UWB microseconds) between the tag's poll and the response of the
// anchor with 0-based index idx. Shared by anchor and tag so their timing
// cannot drift apart. Same values as upstream: 2000, 7000, 12000, ...
#define UWB_RESP_DLY_UUS(idx) (2000UL + (uint32_t)(idx) * 5000UL)

#if defined(ROLE_ANCHOR) && defined(UWB_ROLE_OK)
#if !defined(ANCHOR_ID)
#error "ROLE_ANCHOR needs -DANCHOR_ID=<1..UWB_NUM_ANCHORS>"
#elif ANCHOR_ID < 1 || ANCHOR_ID > UWB_NUM_ANCHORS
#error "ANCHOR_ID out of range: raise UWB_NUM_ANCHORS in config.h when adding anchors"
#endif
#define UWB_ANCHOR_INDEX (ANCHOR_ID - 1)
#define UWB_SELF_ADDR    UWB_ANCHOR_ADDR(ANCHOR_ID)
#endif

// ---------------------------------------------------------------------------
// TDMA (beacon from the master anchor; one slot per tag)
// ---------------------------------------------------------------------------
#ifndef UWB_TDMA_FRAME_MS
#define UWB_TDMA_FRAME_MS 1400
#endif
#ifndef UWB_SLOT_MS
#define UWB_SLOT_MS 150
#endif
#define UWB_BEACON_GUARD_MS 20
#define UWB_MAX_TAGS ((UWB_TDMA_FRAME_MS - UWB_BEACON_GUARD_MS) / UWB_SLOT_MS)

#if defined(ROLE_TAG) && defined(UWB_ROLE_OK)
#if !defined(TAG_ID)
#error "ROLE_TAG needs -DTAG_ID=<1..UWB_MAX_TAGS>"
#elif TAG_ID < 1 || TAG_ID > UWB_MAX_TAGS
#error "TAG_ID out of range for the TDMA frame"
#endif
// On-air address and slot index are 0-based like upstream (TAG_ID 1 -> 0).
#define UWB_TAG_SLOT  (TAG_ID - 1)
#define UWB_SELF_ADDR UWB_TAG_SLOT
#endif

// ---------------------------------------------------------------------------
// Radio
// ---------------------------------------------------------------------------
#ifndef UWB_PAN_ID
#define UWB_PAN_ID 0xDECA
#endif
#ifndef UWB_CHANNEL
#define UWB_CHANNEL 5
#endif

// Antenna delays, in DW3000 time units (~15.65 ps each).
//
// They cancel the signal's internal path through the chip and antenna. If
// they are wrong, every distance gets a constant offset (16385 is the
// uncalibrated upstream default, so expect a few tens of cm).
// To calibrate:
//   1. Put the tag and one anchor at a measured distance, e.g. 3.00 m, with
//      clear line of sight, and average 50+ readings.
//   2. Raising BOTH values below by 1 on all boards shortens every measured
//      distance by about 0.94 cm (4 timestamps x 15.65 ps x c / 2). So add
//      (measured_cm - true_cm) / 0.94 to both values: too long -> increase,
//      too short -> decrease.
//   3. Rebuild, flash all boards, and repeat until the error is within a
//      few cm.
// To give one board its own value, override it per env with
// -DUWB_TX_ANT_DLY=... / -DUWB_RX_ANT_DLY=...
#ifndef UWB_TX_ANT_DLY
#define UWB_TX_ANT_DLY 16385
#endif
#ifndef UWB_RX_ANT_DLY
#define UWB_RX_ANT_DLY 16385
#endif

// ---------------------------------------------------------------------------
// ESP-NOW link (tag -> display node). Both sides must use the same channel.
// ---------------------------------------------------------------------------
#ifndef ESPNOW_CHANNEL
#define ESPNOW_CHANNEL 1
#endif
// Tag sends a status packet this often while it has no beacon sync.
#define ESPNOW_STATUS_MS 1000
// The OLED shows this tag. The display node forwards every tag over serial;
// a tag with its own OLED shows itself.
#ifndef DISPLAY_TAG_ID
#ifdef TAG_ID
#define DISPLAY_TAG_ID TAG_ID
#else
#define DISPLAY_TAG_ID 1
#endif
#endif

// ---------------------------------------------------------------------------
// Position (display node): anchor coordinates in cm, one {x, y, z} per
// anchor in ANCHOR_ID order. z is the antenna height above the floor.
// PLACEHOLDER until the anchors are placed and measured: the corners of a
// 3 m x 3 m square, all at 0 cm. Replace with the real values, then
// reflash only the display node.
// ---------------------------------------------------------------------------
#ifndef UWB_ANCHOR_POSITIONS_CM
#define UWB_ANCHOR_POSITIONS_CM {{0, 0, 0}, {300, 0, 0}, {300, 300, 0}, {0, 300, 0}}
#endif
// Assumed antenna height of the tags. Ranges are projected onto the
// horizontal plane with it before the 2D solve.
#ifndef UWB_TAG_HEIGHT_CM
#define UWB_TAG_HEIGHT_CM 0
#endif

// ---------------------------------------------------------------------------
// OLED (-DHAS_DISPLAY): SSD1306 128x64 over I2C.
// Defaults match the Makerfabs "ESP32 UWB Pro with Display" (DWM1000) board,
// verified with the hw_probe env: OLED at 0x3C on SDA=4 / SCL=5.
// ---------------------------------------------------------------------------
#ifndef OLED_SDA
#define OLED_SDA 4
#endif
#ifndef OLED_SCL
#define OLED_SCL 5
#endif
#ifndef OLED_ADDR
#define OLED_ADDR 0x3C
#endif
#ifndef OLED_REFRESH_MS
#define OLED_REFRESH_MS 150
#endif
// A reading older than this is shown as "---".
#ifndef OLED_STALE_MS
#define OLED_STALE_MS (3 * UWB_TDMA_FRAME_MS)
#endif
