// ESP-NOW packet the tag broadcasts and the display node receives.
// Bump ESPNOW_VERSION when the layout changes; receivers drop other versions.
#pragma once

#include <stdint.h>

#include "config.h"

#define ESPNOW_MAGIC   0x5755 // "UW"
#define ESPNOW_VERSION 1

#define ESPNOW_TYPE_RESULT 1 // one ranging cycle
#define ESPNOW_TYPE_STATUS 2 // no ranging data, only flags

#define ESPNOW_FLAG_SYNCED 0x01 // tag is synced to the master beacon

struct __attribute__((packed)) EspNowPacket
{
    uint16_t magic;
    uint8_t version;
    uint8_t type;
    uint8_t flags;
    uint8_t tag_id;      // 1-based TAG_ID
    uint8_t sequence;
    uint8_t beacon_seq;
    uint8_t mask;
    uint8_t num_anchors;
    int16_t range_cm[UWB_MAX_ANCHORS];
};
