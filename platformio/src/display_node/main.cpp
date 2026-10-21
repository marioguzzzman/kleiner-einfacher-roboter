/*
  Display node: no UWB. Receives the tag's ranging results over ESP-NOW and
  shows them on the OLED. Built for the Makerfabs "ESP32 UWB Pro with
  Display" (DWM1000) board, whose UWB chip cannot range with the DW3000
  boards, but any ESP32 with an SSD1306 works.

  Received results are also printed as the same JSON lines the tag prints.
*/
#include <Arduino.h>
#include <esp_now.h>

#include "../espnow/espnow_link.h"
#include "config.h"
#include "espnow_protocol.h"
#include "ranging_result.h"

#ifndef HAS_DISPLAY
#error "display_node needs -DHAS_DISPLAY"
#endif

// The receive callback runs in the WiFi task; it only copies the packet.
static portMUX_TYPE rx_lock = portMUX_INITIALIZER_UNLOCKED;
static EspNowPacket rx_packet;
static volatile bool rx_pending = false;

static uint32_t last_rx_ms = 0;
static bool ever_rx = false;
static bool tag_synced = false;
static uint8_t last_beacon = 0;

static void on_receive(const uint8_t *mac, const uint8_t *data, int len)
{
    (void)mac;

    if (len != (int)sizeof(EspNowPacket))
    {
        return;
    }

    const EspNowPacket *p = (const EspNowPacket *)data;

    if (p->magic != ESPNOW_MAGIC || p->version != ESPNOW_VERSION || p->tag_id != DISPLAY_TAG_ID)
    {
        return;
    }

    portENTER_CRITICAL(&rx_lock);
    rx_packet = *p;
    rx_pending = true;
    portEXIT_CRITICAL(&rx_lock);
}

static void handle_packet(const EspNowPacket &p, uint32_t now_ms)
{
    last_rx_ms = now_ms;
    ever_rx = true;
    tag_synced = p.flags & ESPNOW_FLAG_SYNCED;

    if (p.type != ESPNOW_TYPE_RESULT)
    {
        return;
    }

    RangingResult r = {};
    r.time_ms = now_ms;
    r.tag_id = p.tag_id;
    r.sequence = p.sequence;
    r.beacon_seq = p.beacon_seq;
    r.mask = p.mask;
    r.num_anchors = p.num_anchors > UWB_MAX_ANCHORS ? UWB_MAX_ANCHORS : p.num_anchors;

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        r.range_cm[i] = p.range_cm[i];
    }

    last_beacon = p.beacon_seq;
    result_publish(r);
}

static void update_header(uint32_t now_ms)
{
    char text[24];

    if (!ever_rx || now_ms - last_rx_ms > OLED_STALE_MS)
    {
        snprintf(text, sizeof(text), "TAG %d  no signal", DISPLAY_TAG_ID);
    }
    else if (!tag_synced)
    {
        snprintf(text, sizeof(text), "TAG %d  no beacon", DISPLAY_TAG_ID);
    }
    else
    {
        snprintf(text, sizeof(text), "TAG %d  b%u  %lu.%lus", DISPLAY_TAG_ID, last_beacon,
                 (unsigned long)((now_ms - last_rx_ms) / 1000),
                 (unsigned long)((now_ms - last_rx_ms) % 1000 / 100));
    }

    display_set_header(text);
}

void setup()
{
    Serial.begin(115200);

    serial_sink_init();
    display_sink_init();

    if (espnow_link_begin())
    {
        esp_now_register_recv_cb(on_receive);
    }

    Serial.printf("# display node ready, showing tag %d\r\n", DISPLAY_TAG_ID);
}

void loop()
{
    if (rx_pending)
    {
        EspNowPacket p;
        portENTER_CRITICAL(&rx_lock);
        p = rx_packet;
        rx_pending = false;
        portEXIT_CRITICAL(&rx_lock);
        handle_packet(p, millis());
    }

    uint32_t now_ms = millis();
    update_header(now_ms);
    display_tick(now_ms, true);
    delay(5);
}
