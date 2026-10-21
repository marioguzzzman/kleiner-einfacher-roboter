/*
  UWB anchor — ported from Makerfabs_Multi_Anchor_Multi_Tag_Anchor.ino
  (Makerfabs-ESP32-UWB-DW3000 @ 9d449b8). Ranging logic is unchanged; the
  anchor ID comes from -DANCHOR_ID (see include/config.h).

  Anchor 1 is the master: it broadcasts the TDMA beacon all tags sync to.
  Every anchor answers tag polls after a delay derived from its index and
  prints the range reports tags broadcast.
*/
#include "uwb_dw3000.h"

#include "config.h"
#include "uwb_protocol.h"
#include "../common/uwb_radio.h"

#define BEACON_ENABLE         1
#define BEACON_START_DELAY_MS 5000
#define BEACON_TX_TIMEOUT_MS  20

#define RESP_DLY UWB_RESP_DLY_UUS(UWB_ANCHOR_INDEX)

static uint8_t tx_resp_msg[] = {
    0x41, 0x88, 0,
    0, 0, 0, 0, 0, 0,
    FUNC_RESPONSE,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0
};

static uint8_t tx_beacon_msg[] = {
    0x41, 0x88, 0,
    0, 0, 0xFF, 0xFF, 0, 0,
    FUNC_BEACON,
    0,
    0, 0,
    0, 0,
    0, 0
};

static uint8_t rx_buffer[RX_BUF_LEN];
static uint32_t status_reg = 0;
static uint64_t poll_rx_ts;
static uint64_t resp_tx_ts;
static uint64_t last_rx_ts;
static uint32_t delayed_tx_fail_count = 0;
static uint32_t beacon_tx_fail_count = 0;
static uint32_t last_beacon_tx_ms = 0;
static uint8_t beacon_sequence = 0;

static void send_beacon(void);
static void handle_poll(void);
static void handle_report(uint16_t data_len);

void setup()
{
    UART_init();

    tx_resp_msg[FRAME_SRC_IDX] = (uint8_t)(UWB_SELF_ADDR);
    tx_resp_msg[FRAME_SRC_IDX + 1] = (uint8_t)(UWB_SELF_ADDR >> 8);

    write_u16_le(&tx_beacon_msg[FRAME_PAN_IDX], UWB_PAN_ID);
    tx_beacon_msg[FRAME_SRC_IDX] = (uint8_t)(UWB_SELF_ADDR);
    tx_beacon_msg[FRAME_SRC_IDX + 1] = (uint8_t)(UWB_SELF_ADDR >> 8);
    write_u16_le(&tx_beacon_msg[BEACON_FRAME_IDX], UWB_TDMA_FRAME_MS);
    write_u16_le(&tx_beacon_msg[BEACON_SLOT_IDX], UWB_SLOT_MS);

    uwb_radio_init();

    Serial.printf("# anchor %d (0x%02X)%s ready\r\n", ANCHOR_ID, UWB_SELF_ADDR,
                  UWB_SELF_ADDR == UWB_MASTER_ANCHOR_ADDR ? " master" : "");
}

void loop()
{
    if (BEACON_ENABLE && UWB_SELF_ADDR == UWB_MASTER_ANCHOR_ADDR && millis() > BEACON_START_DELAY_MS && millis() - last_beacon_tx_ms >= UWB_TDMA_FRAME_MS)
    {
        send_beacon();
    }

    dwt_setrxtimeout(20 * 1000UL);
    dwt_rxenable(DWT_START_RX_IMMEDIATE);

    while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) &
             (SYS_STATUS_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR)))
    {
    }

    if (status_reg & SYS_STATUS_RXFCG_BIT_MASK)
    {
        last_rx_ts = get_rx_timestamp_u64();
        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_RXFCG_BIT_MASK);

        uint32_t frame_len = dwt_read32bitreg(RX_FINFO_ID) & RXFLEN_MASK;
        uint16_t data_len = frame_len - FCS_LEN;

        if (data_len <= sizeof(rx_buffer) && data_len > 0)
        {
            dwt_readrxdata(rx_buffer, data_len, 0);
            uint16_t rx_pan_id = read_u16_le(&rx_buffer[FRAME_PAN_IDX]);

            if (rx_pan_id != UWB_PAN_ID)
            {
                return;
            }

            uint8_t function_code = rx_buffer[FRAME_FUNC_IDX];

            if (function_code == FUNC_POLL)
            {
                handle_poll();
            }
            else if (function_code == FUNC_REPORT)
            {
                handle_report(data_len);
            }
        }
    }
    else
    {
        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);
    }
}

// The master broadcasts Beacon frames to provide the TDMA epoch for all tags.
static void send_beacon()
{
    tx_beacon_msg[BEACON_SEQ_IDX] = beacon_sequence++;

    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_TXFRS_BIT_MASK | SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);
    dwt_writetxdata(sizeof(tx_beacon_msg), tx_beacon_msg, 0);
    dwt_writetxfctrl(sizeof(tx_beacon_msg), 0, 0);

    if (dwt_starttx(DWT_START_TX_IMMEDIATE) == DWT_SUCCESS)
    {
        uint32_t beacon_tx_start_time = millis();

        while (!(dwt_read32bitreg(SYS_STATUS_ID) & SYS_STATUS_TXFRS_BIT_MASK))
        {
            if (millis() - beacon_tx_start_time > BEACON_TX_TIMEOUT_MS)
            {
                beacon_tx_fail_count++;
                break;
            }

            delay(1);
        }

        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_TXFRS_BIT_MASK);
    }
    else
    {
        beacon_tx_fail_count++;
    }

    last_beacon_tx_ms = millis();
}

// Handle Tag Poll and reply with Response after the delay derived from Anchor ID.
static void handle_poll()
{
    poll_rx_ts = last_rx_ts;

    uint32_t resp_tx_time = (poll_rx_ts + ((uint64_t)RESP_DLY * UUS_TO_DWT_TIME)) >> 8;
    dwt_setdelayedtrxtime(resp_tx_time);

    resp_tx_ts = (((uint64_t)(resp_tx_time & 0xFFFFFFFEUL)) << 8) + UWB_TX_ANT_DLY;

    tx_resp_msg[FRAME_SEQ_IDX] = rx_buffer[FRAME_SEQ_IDX];
    tx_resp_msg[FRAME_PAN_IDX] = rx_buffer[FRAME_PAN_IDX];
    tx_resp_msg[FRAME_PAN_IDX + 1] = rx_buffer[FRAME_PAN_IDX + 1];
    tx_resp_msg[FRAME_DST_IDX] = rx_buffer[FRAME_SRC_IDX];
    tx_resp_msg[FRAME_DST_IDX + 1] = rx_buffer[FRAME_SRC_IDX + 1];

    resp_msg_set_ts(&tx_resp_msg[RESP_POLL_RX_TS_IDX], poll_rx_ts);
    resp_msg_set_ts(&tx_resp_msg[RESP_TX_TS_IDX], resp_tx_ts);

    dwt_writetxdata(sizeof(tx_resp_msg), tx_resp_msg, 0);
    dwt_writetxfctrl(sizeof(tx_resp_msg), 0, 1);

    int ret = dwt_starttx(DWT_START_TX_DELAYED);

    if (ret == DWT_SUCCESS)
    {
        while (!(dwt_read32bitreg(SYS_STATUS_ID) & SYS_STATUS_TXFRS_BIT_MASK))
        {
        }

        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_TXFRS_BIT_MASK);
    }
    else
    {
        delayed_tx_fail_count++;
        dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR | SYS_STATUS_TXFRS_BIT_MASK);
    }
}

// Handle Tag Report and print the unified ranging result (upstream format).
static void handle_report(uint16_t data_len)
{
    if (data_len < REPORT_RANGE_IDX + UWB_MAX_ANCHORS * 2)
    {
        return;
    }

    uint16_t tag_id = read_u16_le(&rx_buffer[FRAME_SRC_IDX]);
    uint8_t report_mask = rx_buffer[REPORT_MASK_IDX];

    Serial.print("T");
    Serial.print(tag_id);
    Serial.print(",mask:");
    Serial.print(report_mask, HEX);
    Serial.print(",seq:");
    Serial.print(rx_buffer[FRAME_SEQ_IDX]);
    Serial.print(",fail:");
    Serial.print(delayed_tx_fail_count);
    Serial.print(",range:(");

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        if (i > 0)
        {
            Serial.print(",");
        }

        int16_t distance_cm = (int16_t)read_u16_le(&rx_buffer[REPORT_RANGE_IDX + i * 2]);
        Serial.print(distance_cm);
    }

    Serial.print("),ancid:(");

    for (int i = 0; i < UWB_MAX_ANCHORS; i++)
    {
        if (i > 0)
        {
            Serial.print(",");
        }

        Serial.print((report_mask & (1 << i)) ? i : -1);
    }

    Serial.println(")");
}
