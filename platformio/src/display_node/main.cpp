/*
  Display node: no UWB. Receives the ranging results of every tag over
  ESP-NOW and is the interface to the PC: each result goes out on USB serial
  as the same JSON line the tag prints, followed by the tag's 2D position.
  The OLED shows tag DISPLAY_TAG_ID. Built for the Makerfabs "ESP32 UWB Pro
  with Display" (DWM1000) board, whose UWB chip cannot range with the DW3000
  boards, but any ESP32 with an SSD1306 works.
*/
#include <Arduino.h>
#include <esp_now.h>
#include <freertos/queue.h>

#include "../espnow/espnow_link.h"
#include "config.h"
#include "espnow_protocol.h"
#include "position.h"
#include "ranging_result.h"

#ifndef HAS_DISPLAY
#error "display_node needs -DHAS_DISPLAY"
#endif

// Packets of several tags can arrive within a few ms; the receive callback
// runs in the WiFi task and only queues them.
#define RX_QUEUE_LEN 8

// Tag IDs are 1..UWB_MAX_TAGS; index 0 is unused.
#define TAG_SLOTS (UWB_MAX_TAGS + 1)

static QueueHandle_t rx_queue;
static volatile uint32_t rx_dropped = 0;

struct TagState
{
    uint32_t last_rx_ms;
    bool ever_rx;
    bool synced;
    uint8_t last_beacon;
};

static TagState tags[TAG_SLOTS];

static void on_receive(const uint8_t *mac, const uint8_t *data, int len)
{
    (void)mac;

    if (len != (int)sizeof(EspNowPacket))
    {
        return;
    }

    const EspNowPacket *p = (const EspNowPacket *)data;

    if (p->magic != ESPNOW_MAGIC || p->version != ESPNOW_VERSION || p->tag_id < 1 || p->tag_id >= TAG_SLOTS)
    {
        return;
    }

    if (xQueueSend(rx_queue, p, 0) != pdTRUE)
    {
        rx_dropped++;
    }
}

// Prints the position after the ranges line:
//   {"tag":1,"seq":12,"pos":{"x":1.23,"y":0.45,"anchors":4,"rms":0.05}}
// or "pos":null if fewer than 3 anchors answered.
static void position_sink(const RangingResult &r)
{
    Position pos;
    bool ok = position_solve(r, pos);

    if (ok)
    {
        Serial.printf("{\"tag\":%u,\"seq\":%u,\"pos\":{\"x\":%.2f,\"y\":%.2f,\"anchors\":%u,\"rms\":%.2f}}\r\n",
                      r.tag_id, r.sequence, pos.x_m, pos.y_m, pos.num_anchors, pos.rms_m);
    }
    else
    {
        Serial.printf("{\"tag\":%u,\"seq\":%u,\"pos\":null}\r\n", r.tag_id, r.sequence);
    }

    if (r.tag_id == DISPLAY_TAG_ID)
    {
        display_set_position(ok, pos.x_m, pos.y_m, r.time_ms);
    }
}

static void handle_packet(const EspNowPacket &p, uint32_t now_ms)
{
    TagState &t = tags[p.tag_id];
    bool synced = p.flags & ESPNOW_FLAG_SYNCED;

    if (!t.ever_rx || synced != t.synced)
    {
        Serial.printf("# tag %u %s\r\n", p.tag_id, synced ? "synced" : "no beacon");
    }

    t.last_rx_ms = now_ms;
    t.ever_rx = true;
    t.synced = synced;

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

    t.last_beacon = p.beacon_seq;
    result_publish(r);
}

static void update_header(uint32_t now_ms)
{
    const TagState &t = tags[DISPLAY_TAG_ID];
    char text[24];

    if (!t.ever_rx || now_ms - t.last_rx_ms > OLED_STALE_MS)
    {
        snprintf(text, sizeof(text), "TAG %d  no signal", DISPLAY_TAG_ID);
    }
    else if (!t.synced)
    {
        snprintf(text, sizeof(text), "TAG %d  no beacon", DISPLAY_TAG_ID);
    }
    else
    {
        snprintf(text, sizeof(text), "TAG %d  b%u  %lu.%lus", DISPLAY_TAG_ID, t.last_beacon,
                 (unsigned long)((now_ms - t.last_rx_ms) / 1000),
                 (unsigned long)((now_ms - t.last_rx_ms) % 1000 / 100));
    }

    display_set_header(text);
}

void setup()
{
    Serial.begin(115200);

    rx_queue = xQueueCreate(RX_QUEUE_LEN, sizeof(EspNowPacket));

    serial_sink_init();
    result_sink_add(position_sink);
    display_sink_init();

    if (espnow_link_begin())
    {
        esp_now_register_recv_cb(on_receive);
    }

    Serial.printf("# display node ready, forwarding all tags, OLED shows tag %d\r\n", DISPLAY_TAG_ID);
}

void loop()
{
    EspNowPacket p;
    static uint32_t reported_dropped = 0;

    while (xQueueReceive(rx_queue, &p, 0) == pdTRUE)
    {
        handle_packet(p, millis());
    }

    if (rx_dropped != reported_dropped)
    {
        reported_dropped = rx_dropped;
        Serial.printf("# rx queue full, %lu packets dropped\r\n", (unsigned long)reported_dropped);
    }

    uint32_t now_ms = millis();
    update_header(now_ms);
    display_tick(now_ms, true);
    delay(5);
}
