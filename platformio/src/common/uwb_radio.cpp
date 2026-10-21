#include "uwb_radio.h"

#include "config.h"
#include "uwb_dw3000.h"

extern dwt_txconfig_t txconfig_options;

static dwt_config_t config = {
    UWB_CHANNEL,      // channel
    DWT_PLEN_128,     // preamble length
    DWT_PAC8,         // preamble acquisition chunk
    9,                // TX preamble code
    9,                // RX preamble code
    1,                // SFD type (non-standard 8 symbol)
    DWT_BR_6M8,       // data rate
    DWT_PHRMODE_STD,  // PHY header mode
    DWT_PHRRATE_STD,  // PHY header rate
    (129 + 8 - 8),    // SFD timeout
    DWT_STS_MODE_OFF, // STS disabled
    DWT_STS_LEN_64,   // STS length
    DWT_PDOA_M0       // PDOA off
};

static void halt(const char *msg)
{
    test_run_info((unsigned char *)msg);
    while (1)
    {
        delay(1000);
    }
}

void uwb_radio_init(void)
{
    spiBegin(DW3000_PIN_IRQ, DW3000_PIN_RST);
    spiSelect(DW3000_PIN_CS);
    delay(2);

    dwt_softreset();
    delay(2);

    if (!dwt_checkidlerc())
    {
        halt("# IDLE FAILED");
    }

    if (dwt_initialise(DWT_DW_INIT) == DWT_ERROR)
    {
        halt("# INIT FAILED");
    }

    dwt_setleds(DWT_LEDS_ENABLE | DWT_LEDS_INIT_BLINK);

    if (dwt_configure(&config))
    {
        halt("# CONFIG FAILED");
    }

    dwt_configuretxrf(&txconfig_options);
    dwt_setrxantennadelay(UWB_RX_ANT_DLY);
    dwt_settxantennadelay(UWB_TX_ANT_DLY);
    dwt_setlnapamode(DWT_LNA_ENABLE | DWT_PA_ENABLE);
}
