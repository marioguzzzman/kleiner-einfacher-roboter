/*
  UWB tag — ported from Makerfabs_Multi_Anchor_Multi_Tag_Tag.ino
  (Makerfabs-ESP32-UWB-DW3000 @ 9d449b8). The ranging logic is unchanged.
  Differences from upstream:
    - TAG_ID comes from -DTAG_ID (1-based; on-air ID / slot = TAG_ID - 1)
    - listens for UWB_NUM_ANCHORS responses instead of a hard-coded 8
    - results go to sinks (JSON-line serial, optional OLED, optional ESP-NOW
      broadcast to the display node) instead of the upstream "T0,mask:..." line

  Before sync it only listens for the master anchor's beacon. After sync it
  polls once per TDMA frame in its own slot (SS-TWR): send a Poll, collect
  one Response per anchor, compute distances, broadcast a Report.
*/
#include "uwb_dw3000.h"

#include "config.h"
#include "ranging_result.h"
#include "uwb_protocol.h"
#include "../common/uwb_radio.h"

#define BEACON_TIMEOUT_MS (UWB_TDMA_FRAME_MS * 3)

static uint8_t tx_poll_msg[] = {
    0x41, 0x88, 0,
    0, 0, 0xFF, 0xFF, 0, 0,
    FUNC_POLL, 0, 0
};

static uint8_t tx_report_msg[] = {
    0x41, 0x88, 0,
    0, 0, 0xFF, 0xFF, 0, 0,
    FUNC_REPORT,
    0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static uint8_t  rx_buffer[RX_BUF_LEN];
static int16_t  ranges_cm[UWB_MAX_ANCHORS];
static uint8_t  response_mask;
static uint8_t  sequence_number = 0;
static uint32_t status_reg = 0;
static uint32_t synced_epoch_ms = 0;
static uint32_t last_beacon_ms = 0;
static uint8_t  last_beacon_sequence = 0;
static bool     is_time_synced = false;
static bool     is_slot_completed = false;

static void listen_for_beacon(uint16_t timeout_ms);
static void perform_ranging(void);
static void handle_response_frame(uint32_t poll_tx_ts_32);
static void publish_ranging_result(void);
static void send_report(void);

static inline int get_anchor_index(uint16_t anchor_addr)
{
    if (anchor_addr >= UWB_ANCHOR_ADDR(1) && anchor_addr <= UWB_ANCHOR_ADDR(UWB_NUM_ANCHORS))
    {
        return anchor_addr - UWB_ANCHOR_ADDR(1);
    }

    return -1;
}

void setup()
{
    UART_init();

    write_u16_le(&tx_poll_msg[FRAME_PAN_IDX], UWB_PAN_ID);
    write_u16_le(&tx_poll_msg[FRAME_SRC_IDX], UWB_SELF_ADDR);

    write_u16_le(&tx_report_msg[FRAME_PAN_IDX], UWB_PAN_ID);
    write_u16_le(&tx_report_msg[FRAME_SRC_IDX], UWB_SELF_ADDR);

    serial_sink_init();
#ifdef HAS_DISPLAY
    display_sink_init();
#endif
#ifdef ENABLE_ESPNOW
    espnow_sink_init();
#endif

    uwb_radio_init();

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        ranges_cm[i] = 0;
    }

    Serial.printf("# tag %d ready, %d anchors\r\n", TAG_ID, UWB_NUM_ANCHORS);
}

// Receive the master Beacon and synchronize the local TDMA epoch.
static void listen_for_beacon(uint16_t timeout_ms)
{
    dwt_setrxtimeout(timeout_ms * 1000UL);
    dwt_rxenable(DWT_START_RX_IMMEDIATE);

    while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) &
             (SYS_STATUS_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR)))
    {
    }

    if (status_reg & SYS_STATUS_RXFCG_BIT_MASK)
    {
        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_RXFCG_BIT_MASK);

        uint32_t frame_len = dwt_read32bitreg(RX_FINFO_ID) & RXFLEN_MASK;
        uint16_t data_len = frame_len - FCS_LEN;

        if (data_len <= sizeof(rx_buffer) && data_len >= BEACON_SLOT_IDX + 2)
        {
            dwt_readrxdata(rx_buffer, data_len, 0);

            uint16_t rx_pan_id = read_u16_le(&rx_buffer[FRAME_PAN_IDX]);
            uint16_t rx_src = read_u16_le(&rx_buffer[FRAME_SRC_IDX]);
            uint8_t function_code = rx_buffer[FRAME_FUNC_IDX];

            if (rx_pan_id == UWB_PAN_ID && rx_src == UWB_MASTER_ANCHOR_ADDR && function_code == FUNC_BEACON)
            {
                uint16_t beacon_frame_ms = read_u16_le(&rx_buffer[BEACON_FRAME_IDX]);
                uint16_t beacon_slot_ms = read_u16_le(&rx_buffer[BEACON_SLOT_IDX]);

                if (beacon_frame_ms == UWB_TDMA_FRAME_MS && beacon_slot_ms == UWB_SLOT_MS)
                {
                    synced_epoch_ms = millis();
                    last_beacon_ms = synced_epoch_ms;
                    last_beacon_sequence = rx_buffer[BEACON_SEQ_IDX];
                    is_time_synced = true;
                    is_slot_completed = false;
                }
            }
        }
    }
    else
    {
        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);
    }
}

// Before synchronization, only listen for Beacon; after synchronization, use the Beacon epoch to divide TDMA slots.
void loop()
{
    if (!is_time_synced)
    {
        listen_for_beacon(200);
#ifdef ENABLE_ESPNOW
        espnow_sink_tick(millis(), is_time_synced);
#endif
#ifdef HAS_DISPLAY
        char header[24];
        snprintf(header, sizeof(header), "TAG %d  no beacon", TAG_ID);
        display_set_header(header);
        display_tick(millis(), true);
#endif
        return;
    }

    uint32_t now_ms = millis();

    if (now_ms - last_beacon_ms > BEACON_TIMEOUT_MS)
    {
        is_time_synced = false;
        is_slot_completed = false;
        Serial.println("# beacon lost");
        return;
    }

    uint32_t elapsed_ms = millis() - synced_epoch_ms;
    uint32_t frame_offset_ms = elapsed_ms % UWB_TDMA_FRAME_MS;
    uint32_t slot_start_ms = UWB_BEACON_GUARD_MS + UWB_TAG_SLOT * UWB_SLOT_MS;
    uint32_t slot_end_ms = slot_start_ms + UWB_SLOT_MS;

    if (frame_offset_ms >= slot_start_ms && frame_offset_ms < slot_end_ms && !is_slot_completed)
    {
        perform_ranging();
        is_slot_completed = true;
    }

    if (frame_offset_ms < slot_start_ms || frame_offset_ms >= slot_end_ms)
    {
        is_slot_completed = false;
    }

#ifdef HAS_DISPLAY
    char header[24];
    snprintf(header, sizeof(header), "TAG %d  beacon %u", TAG_ID, last_beacon_sequence);
    display_set_header(header);
    uint32_t ms_to_slot = (slot_start_ms + UWB_TDMA_FRAME_MS - frame_offset_ms) % UWB_TDMA_FRAME_MS;
    display_tick(millis(), ms_to_slot > DISPLAY_SLOT_GUARD_MS);
#endif

    delay(1);
}

// Run one ranging cycle: send Poll, receive Anchor Responses, then send Report.
static void perform_ranging()
{
    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        ranges_cm[i] = 0;
    }

    response_mask = 0;

    dwt_setrxaftertxdelay(100);
    dwt_setrxtimeout(UWB_RESP_DLY_UUS(0) + 2000);
    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);

    tx_poll_msg[FRAME_SEQ_IDX] = sequence_number;
    dwt_writetxdata(sizeof(tx_poll_msg), tx_poll_msg, 0);
    dwt_writetxfctrl(sizeof(tx_poll_msg), 0, 0);
    dwt_starttx(DWT_START_TX_IMMEDIATE | DWT_RESPONSE_EXPECTED);
    sequence_number++;

    while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) &
             (SYS_STATUS_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR)))
    {
    }

    uint32_t poll_tx_ts_32 = dwt_readtxtimestamplo32();

    if (status_reg & SYS_STATUS_RXFCG_BIT_MASK)
    {
        handle_response_frame(poll_tx_ts_32);
    }

    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);

    uint32_t previous_delay = UWB_RESP_DLY_UUS(0);

    for (int i = 1; i < UWB_NUM_ANCHORS; i++)
    {
        uint32_t timeout = (UWB_RESP_DLY_UUS(i) - previous_delay) + 2000;

        dwt_setrxtimeout(timeout);
        dwt_rxenable(DWT_START_RX_IMMEDIATE);

        while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) &
                 (SYS_STATUS_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR)))
        {
        }

        if (status_reg & SYS_STATUS_RXFCG_BIT_MASK)
        {
            handle_response_frame(poll_tx_ts_32);
        }
        else
        {
            dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);
        }

        previous_delay = UWB_RESP_DLY_UUS(i);
    }

    // Report first so serial/OLED output never delays the radio.
    send_report();
    publish_ranging_result();
}

// Handle a received Anchor Response frame.
static void handle_response_frame(uint32_t poll_tx_ts_32)
{
    uint32_t resp_rx_ts_32 = dwt_readrxtimestamplo32();
    int32_t raw_clock_offset = dwt_readclockoffset();

    if (raw_clock_offset & 0x00000400)
    {
        raw_clock_offset |= 0xFFFFF800;
    }

    float clock_offset = ((float)raw_clock_offset) / (uint32_t)(1 << 26);

    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_RXFCG_BIT_MASK);

    uint32_t frame_len = dwt_read32bitreg(RX_FINFO_ID) & RXFLEN_MASK;
    uint16_t data_len = frame_len - FCS_LEN;

    if (data_len > sizeof(rx_buffer) || data_len == 0)
    {
        return;
    }

    dwt_readrxdata(rx_buffer, data_len, 0);

    if (rx_buffer[FRAME_FUNC_IDX] != FUNC_RESPONSE)
    {
        return;
    }

    if (read_u16_le(&rx_buffer[FRAME_PAN_IDX]) != UWB_PAN_ID || read_u16_le(&rx_buffer[FRAME_DST_IDX]) != UWB_SELF_ADDR)
    {
        return;
    }

    int anchor_idx = get_anchor_index(read_u16_le(&rx_buffer[FRAME_SRC_IDX]));

    if (anchor_idx < 0)
    {
        return;
    }

    uint32_t anchor_rx_ts;
    uint32_t anchor_tx_ts;
    resp_msg_get_ts(&rx_buffer[RESP_POLL_RX_TS_IDX], &anchor_rx_ts);
    resp_msg_get_ts(&rx_buffer[RESP_TX_TS_IDX], &anchor_tx_ts);

    uint32_t round_trip_time_32 = resp_rx_ts_32 - poll_tx_ts_32;
    uint32_t reply_delay_time_32 = anchor_tx_ts - anchor_rx_ts;
    double round_trip_time = (double)round_trip_time_32;
    double reply_delay_time = (double)reply_delay_time_32;

    if ((UWB_RESP_DLY_UUS(anchor_idx) * 63898ULL) > 4294967295ULL)
    {
        round_trip_time += 4294967296.0;
        reply_delay_time += 4294967296.0;
    }

    double time_of_flight = ((round_trip_time - reply_delay_time * (1.0 - clock_offset)) / 2.0) * DWT_TIME_UNITS;
    int16_t distance_cm = (int16_t)(time_of_flight * SPEED_OF_LIGHT * 100 + 0.5);

    if (distance_cm < 0)
    {
        distance_cm = 0;
    }

    ranges_cm[anchor_idx] = distance_cm;
    response_mask |= (1 << anchor_idx);
}

static void publish_ranging_result()
{
    RangingResult result;
    result.time_ms = millis();
    result.tag_id = TAG_ID;
    result.num_anchors = UWB_NUM_ANCHORS;
    result.sequence = (uint8_t)(sequence_number - 1);
    result.beacon_seq = last_beacon_sequence;
    result.mask = response_mask;

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        result.range_cm[i] = ranges_cm[i];
    }

    result_publish(result);
}

// Broadcast 8 distance values (unused anchor slots stay 0).
static void send_report()
{
    tx_report_msg[REPORT_MASK_IDX] = response_mask;

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        write_u16_le(&tx_report_msg[REPORT_RANGE_IDX + i * 2], (uint16_t)ranges_cm[i]);
    }

    tx_report_msg[FRAME_SEQ_IDX] = tx_poll_msg[FRAME_SEQ_IDX];

    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_TXFRS_BIT_MASK);
    dwt_writetxdata(sizeof(tx_report_msg), tx_report_msg, 0);
    dwt_writetxfctrl(sizeof(tx_report_msg), 0, 0);
    dwt_starttx(DWT_START_TX_IMMEDIATE);

    uint32_t report_tx_start_time = millis();

    while (!(dwt_read32bitreg(SYS_STATUS_ID) & SYS_STATUS_TXFRS_BIT_MASK))
    {
        if (millis() - report_tx_start_time > 50)
        {
            break;
        }
    }

    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_TXFRS_BIT_MASK);
}
