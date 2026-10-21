// Tag -> display node: broadcast each ranging result over ESP-NOW.
// esp_now_send() only queues the frame, so this never blocks ranging.
#ifdef ENABLE_ESPNOW

#include <Arduino.h>
#include <esp_now.h>

#include "../espnow/espnow_link.h"
#include "espnow_protocol.h"
#include "ranging_result.h"

static bool link_ok = false;
static uint32_t last_status_ms = 0;

static EspNowPacket make_packet(uint8_t type, bool synced)
{
    EspNowPacket p = {};
    p.magic = ESPNOW_MAGIC;
    p.version = ESPNOW_VERSION;
    p.type = type;
    p.flags = synced ? ESPNOW_FLAG_SYNCED : 0;
    p.tag_id = TAG_ID;
    return p;
}

static void espnow_sink(const RangingResult &r)
{
    if (!link_ok)
    {
        return;
    }

    EspNowPacket p = make_packet(ESPNOW_TYPE_RESULT, true);
    p.sequence = r.sequence;
    p.beacon_seq = r.beacon_seq;
    p.mask = r.mask;
    p.num_anchors = r.num_anchors;

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        p.range_cm[i] = r.range_cm[i];
    }

    esp_now_send(ESPNOW_BROADCAST_ADDR, (const uint8_t *)&p, sizeof(p));
}

void espnow_sink_init(void)
{
    link_ok = espnow_link_begin();

    if (link_ok)
    {
        result_sink_add(espnow_sink);
    }
}

void espnow_sink_tick(uint32_t now_ms, bool synced)
{
    if (!link_ok || synced || now_ms - last_status_ms < ESPNOW_STATUS_MS)
    {
        return;
    }

    last_status_ms = now_ms;
    EspNowPacket p = make_packet(ESPNOW_TYPE_STATUS, false);
    esp_now_send(ESPNOW_BROADCAST_ADDR, (const uint8_t *)&p, sizeof(p));
}

#endif // ENABLE_ESPNOW
