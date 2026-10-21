# DW3000 driver API reference

Generated from the doc comments of the vendored driver in `lib/Dw3000/src/` (*DW3000 C0 Device Driver 04.00.00*, Makerfabs repo @ `9d449b8`) by `scripts/gen_dw3000_api_md.py`. **Don't edit by hand**: rerun the script after re-vendoring the library or changing which functions `src/` calls.

- **195 functions** and **18 macros**; 132 functions have a description in the source.
- **29** are called by this project, marked ✅. See [Used by this project](#used-by-this-project).
- **5** declared functions have **no implementation** in the library, mostly leftovers of the DW1000 Arduino port. They're marked ⚠; calling them fails to link.
- Descriptions are shortened to their first sentences; see the header for the full text.
- Register and bit names are in `dw3000_regs.h`, and `DWT_*` constants are in `dw3000_device_api.h`. For register details, see the DW3000 User Manual (Qorvo).

## Contents

- [Device driver API (`dwt_*`)](#device-driver-api-dwt_) — `dw3000_device_api.h`, 127 functions
- [Shared helper functions](#shared-helper-functions) — `dw3000_shared_functions.h`, 12 functions
- [Arduino port: SPI, reset, IRQ](#arduino-port-spi-reset-irq) — `dw3000_port.h`, 39 functions
- [Serial output helpers](#serial-output-helpers) — `dw3000_uart.h`, 4 functions
- [IEEE 802.15.4 MAC helpers](#ieee-802154-mac-helpers) — `dw3000_mac_802_15_4.h`, 13 functions
- [Register access macros](#register-access-macros) — `dw3000_device_api.h`, 18 macros
- [Used by this project](#used-by-this-project)

## Device driver API (`dwt_*`)

Header: `dw3000_device_api.h`

| Function | Description | Used |
|---|---|:---:|
| [`dwt_apiversion`](#dwt_apiversion) | This function returns the version of the API as defined by DW3000_DRIVER_VERSION |  |
| [`dwt_setlocaldataptr`](#dwt_setlocaldataptr) | ⚠ *not implemented.* This function sets the local data structure pointer to point to the element in the local array as given by the index. |  |
| [`dwt_readpgdelay`](#dwt_readpgdelay) | Returns the PG delay value of the TX |  |
| [`dwt_geticrefvolt`](#dwt_geticrefvolt) | This is used to return the read V measured @ 3.3 V value recorded in OTP address 0x8 (VBAT_ADDRESS) |  |
| [`dwt_geticreftemp`](#dwt_geticreftemp) | This is used to return the read T measured @ 23 C value recorded in OTP address 0x9 (VTEMP_ADDRESS) |  |
| [`dwt_getpartid`](#dwt_getpartid) | This is used to return the read part ID of the device |  |
| [`dwt_getlotid`](#dwt_getlotid) | This is used to return the read lot ID of the device |  |
| [`dwt_readdevid`](#dwt_readdevid) | This is used to return the read device type and revision information of the DW3000 device (MP part is 0xDECA0130) |  |
| [`dwt_otprevision`](#dwt_otprevision) | This is used to return the read OTP revision |  |
| [`dwt_setfinegraintxseq`](#dwt_setfinegraintxseq) | This function enables/disables the fine grain TX sequencing (enabled by default). |  |
| [`dwt_setlnapamode`](#dwt_setlnapamode) | This is used to enable GPIO for external LNA or PA functionality - HW dependent, consult the DW3000 User Manual. This can also be used for debug as enabling TX and RX GPIOs is quite handy to monitor DW3000's activity. | ✅ |
| [`dwt_initialise`](#dwt_initialise) | This function initialises the DW3000 transceiver: it reads its DEV_ID register (address 0x00) to verify the IC is one supported by this software (e.g. DW3000 32-bit device ID value is 0xDECA03xx). | ✅ |
| [`dwt_setdwstate`](#dwt_setdwstate) | This function can place DW3000 into IDLE/IDLE_PLL or IDLE_RC mode when it is not actively in TX or RX. |  |
| [`dwt_enablegpioclocks`](#dwt_enablegpioclocks) | This is used to enable GPIO clocks. The clocks are needed to ensure correct GPIO operation |  |
| [`dwt_restoreconfig`](#dwt_restoreconfig) | This function needs to be called after device is woken up from DEEPSLEEP/SLEEP state, to restore the configuration which has not been automatically restored from AON |  |
| [`dwt_configurestsmode`](#dwt_configurestsmode) | This function configures STS mode: e.g. DWT_STS_MODE_OFF, DWT_STS_MODE_1 etc The dwt_configure should be called prior to this to configure other parameters |  |
| [`dwt_configure`](#dwt_configure) | This function provides the main API for the configuration of the DW3000 and this low-level driver. The input is a pointer to the data structure of type dwt_config_t that holds all the configurable items. | ✅ |
| [`dwt_configuretxrf`](#dwt_configuretxrf) | This function provides the API for the configuration of the TX spectrum including the power and pulse generator delay. The input is a pointer to the data structure of type dwt_txconfig_t that holds all the configurable items. | ✅ |
| [`dwt_configurestsloadiv`](#dwt_configurestsloadiv) | This function re-loads the STS AES initial value |  |
| [`dwt_configmrxlut`](#dwt_configmrxlut) | This function sets the default values of the lookup tables depending on the channel selected. |  |
| [`dwt_configurestskey`](#dwt_configurestskey) | This function configures the STS AES 128 bit key value. the default value is [31:00]c9a375fa,                      [63:32]8df43a20,                      [95:64]b5e5a4ed,                     [127:96]0738123b |  |
| [`dwt_configurestsiv`](#dwt_configurestsiv) | This function configures the STS AES 128 bit initial value, the default value is 1, i.e. DW3000 reset value is 1. |  |
| [`dwt_setrxantennadelay`](#dwt_setrxantennadelay) | This API function writes the antenna delay (in time units) to RX registers | ✅ |
| [`dwt_settxantennadelay`](#dwt_settxantennadelay) | This API function writes the antenna delay (in time units) to TX registers | ✅ |
| [`dwt_writetxdata`](#dwt_writetxdata) | This API function writes the supplied TX data into the DW3000's TX buffer. The input parameters are the data length in bytes and a pointer to those data bytes. | ✅ |
| [`dwt_writetxfctrl`](#dwt_writetxfctrl) | This API function configures the TX frame control register before the transmission of a frame | ✅ |
| [`dwt_setplenfine`](#dwt_setplenfine) | This API function is used to configure frame preamble length, the frame premable length can be configured in steps of 8, from 16 to 2048 symbols. If a non-zero value is configured, then the TXPSR_PE setting is ignored. |  |
| [`dwt_starttx`](#dwt_starttx) | This call initiates the transmission, input parameter indicates which TX mode is used see below | ✅ |
| [`dwt_setreferencetrxtime`](#dwt_setreferencetrxtime) | This API function configures the reference time used for relative timing of delayed sending and reception. The value is at a 8ns resolution. |  |
| [`dwt_setdelayedtrxtime`](#dwt_setdelayedtrxtime) | This API function configures the delayed transmit time or the delayed RX on time | ✅ |
| [`dwt_readtxtimestamp`](#dwt_readtxtimestamp) | This is used to read the TX timestamp (adjusted with the programmed antenna delay) |  |
| [`dwt_readtxtimestamphi32`](#dwt_readtxtimestamphi32) | This is used to read the high 32-bits of the TX timestamp (adjusted with the programmed antenna delay) |  |
| [`dwt_readtxtimestamplo32`](#dwt_readtxtimestamplo32) | This is used to read the low 32-bits of the TX timestamp (adjusted with the programmed antenna delay) | ✅ |
| [`dwt_readpdoa`](#dwt_readpdoa) | This is used to read the PDOA result, it is the phase difference between either the Ipatov and STS POA, or the two STS POAs, depending on the PDOA mode of operation. (POA - Phase Of Arrival) |  |
| [`dwt_readtdoa`](#dwt_readtdoa) | This function is used to read the TDOA (Time Difference On Arrival). The TDOA value that is read from the register is 41-bits in length. |  |
| [`dwt_readrxtimestamp`](#dwt_readrxtimestamp) | This is used to read the RX timestamp (adjusted time of arrival) |  |
| [`dwt_readrxtimestampunadj`](#dwt_readrxtimestampunadj) | *(no description in source)* |  |
| [`dwt_readrxtimestamp_ipatov`](#dwt_readrxtimestamp_ipatov) | This is used to read the RX timestamp (adjusted time of arrival) w.r.t. Ipatov CIR |  |
| [`dwt_readrxtimestamp_sts`](#dwt_readrxtimestamp_sts) | This is used to read the RX timestamp (adjusted time of arrival) w.r.t. STS CIR |  |
| [`dwt_readrxtimestamphi32`](#dwt_readrxtimestamphi32) | This is used to read the high 32-bits of the RX timestamp (adjusted with the programmed antenna delay) |  |
| [`dwt_readrxtimestamplo32`](#dwt_readrxtimestamplo32) | This is used to read the low 32-bits of the RX timestamp (adjusted with the programmed antenna delay) | ✅ |
| [`dwt_readsystimestamphi32`](#dwt_readsystimestamphi32) | This is used to read the high 32-bits of the system time |  |
| [`dwt_forcetrxoff`](#dwt_forcetrxoff) | This is used to turn off the transceiver |  |
| [`dwt_rxenable`](#dwt_rxenable) | This call turns on the receiver, can be immediate or delayed (depending on the mode parameter). In the case of a "late" error the receiver will only be turned on if the DWT_IDLE_ON_DLY_ERR is not set. | ✅ |
| [`dwt_setsniffmode`](#dwt_setsniffmode) | enable/disable and configure SNIFF mode. |  |
| [`dwt_setdblrxbuffmode`](#dwt_setdblrxbuffmode) | This call enables the double receive buffer mode |  |
| [`dwt_signal_rx_buff_free`](#dwt_signal_rx_buff_free) | This call signal to the chip that the specific RX buff is free for fill |  |
| [`dwt_setrxtimeout`](#dwt_setrxtimeout) | This call enables RX timeout (SY_STAT_RFTO event) | ✅ |
| [`dwt_setpreambledetecttimeout`](#dwt_setpreambledetecttimeout) | This call enables preamble timeout (SY_STAT_RXPTO event) |  |
| [`dwt_calibratesleepcnt`](#dwt_calibratesleepcnt) | calibrates the local oscillator as its frequency can vary between 15 and 34kHz depending on temp and voltage |  |
| [`dwt_configuresleep`](#dwt_configuresleep) | sets the sleep counter to new value, this function programs the high 16-bits of the 28-bit counter configures the device for both DEEP_SLEEP and SLEEP modes, and on-wake mode i.e. before entering the sleep, the device should be programmed for TX or RX, then upon "waking up" the TX/RX settings will be preserved and the device can immediately perform the desired action TX/RX |  |
| [`dwt_clearaonconfig`](#dwt_clearaonconfig) | this function clears the AON configuration in DW3000 |  |
| [`dwt_entersleep`](#dwt_entersleep) | This function puts the device into deep sleep or sleep. dwt_configuresleep() should be called first to configure the sleep and on-wake/wake-up parameters |  |
| [`dwt_entersleepaftertx`](#dwt_entersleepaftertx) | sets the auto TX to sleep bit. This means that after a frame transmission the device will enter deep sleep mode. |  |
| [`dwt_setcallbacks`](#dwt_setcallbacks) | This function is used to register the different callbacks called when one of the corresponding event occurs. |  |
| [`dwt_checkirq`](#dwt_checkirq) | This function checks if the IRQ line is active - this is used instead of interrupt handler |  |
| [`dwt_checkidlerc`](#dwt_checkidlerc) | This function checks if the DW3000 is in IDLE_RC state | ✅ |
| [`dwt_isr`](#dwt_isr) | This is the DW3000's general Interrupt Service Routine. It will process/report the following events:          - RXFCG (through cbRxOk callback)          - TXFRS (through cbTxDone callback)          - RXRFTO/RXPTO (through cbRxTo callback)          - RXPHE/RXFCE/RXRFSL/RXSFDTO/AFFREJ/LDEERR (through cbRxErr callback)        For all events, corresponding interrupts are cleared and necessary resets are performed. |  |
| [`dwt_setinterrupt`](#dwt_setinterrupt) | This function enables the specified events to trigger an interrupt. The following events can be found in SYS_ENABLE_LO and SYS_ENABLE_HI registers. |  |
| [`dwt_setpanid`](#dwt_setpanid) | This is used to set the PAN ID |  |
| [`dwt_setaddress16`](#dwt_setaddress16) | This is used to set 16-bit (short) address |  |
| [`dwt_seteui`](#dwt_seteui) | This is used to set the EUI 64-bit (long) address |  |
| [`dwt_geteui`](#dwt_geteui) | This is used to get the EUI 64-bit from the DW3000 |  |
| [`dwt_aon_read`](#dwt_aon_read) | This is used to read from AON memory |  |
| [`dwt_aon_write`](#dwt_aon_write) | This is used to write to AON memory |  |
| [`dwt_otpread`](#dwt_otpread) | This is used to read the OTP data from given address into provided array |  |
| [`dwt_configureframefilter`](#dwt_configureframefilter) | This is used to enable the frame filtering - (the default option is to accept any data and ACK frames with correct destination address |  |
| [`dwt_generatecrc8`](#dwt_generatecrc8) | this function is used to calculate 8-bit CRC, it uses 100000111 polynomial (i.e. P(x) = x^8+ x^2+ x^1+ x^0) |  |
| [`dwt_enablespicrccheck`](#dwt_enablespicrccheck) | This is used to enable SPI CRC check in DW3000 |  |
| [`dwt_enableautoack`](#dwt_enableautoack) | This call enables the auto-ACK feature. If the responseDelayTime (parameter) is 0, the ACK will be sent a.s.a.p. |  |
| [`dwt_setrxaftertxdelay`](#dwt_setrxaftertxdelay) | This sets the receiver turn on delay time after a transmission of a frame | ✅ |
| [`dwt_softreset`](#dwt_softreset) | this function resets the DW3000 | ✅ |
| [`dwt_readrxdata`](#dwt_readrxdata) | This is used to read the data from the RX buffer, from an offset location give by offset parameter | ✅ |
| [`dwt_read_rx_scratch_data`](#dwt_read_rx_scratch_data) | This is used to read the data from the RX scratch buffer, from an offset location given by offset parameter. |  |
| [`dwt_readaccdata`](#dwt_readaccdata) | This is used to read the 18 bit data from the Accumulator buffer, from an offset location give by offset parameter        for 18 bit complex samples, each sample is 6 bytes (3 real and 3 imaginary) |  |
| [`dwt_readclockoffset`](#dwt_readclockoffset) | This is used to read the crystal offset (relating to the frequency offset of the far DW3000 device compared to this one)        Note: the returned signed 16-bit number shoudl be divided by 16 to get ppm offset. | ✅ |
| [`dwt_readcarrierintegrator`](#dwt_readcarrierintegrator) | This is used to read the RX carrier integrator value (relating to the frequency offset of the TX node) |  |
| [`dwt_configciadiag`](#dwt_configciadiag) | this function enables CIA diagnostic data. When turned on the following registers will be logged: IP_TOA_LO, IP_TOA_HI, STS_TOA_LO, STS_TOA_HI, STS1_TOA_LO, STS1_TOA_HI, CIA_TDOA_0, CIA_TDOA_1_PDOA, CIA_DIAG_0, CIA_DIAG_1 |  |
| [`dwt_readstsquality`](#dwt_readstsquality) | this function reads the STS signal quality index |  |
| [`dwt_readstsstatus`](#dwt_readstsstatus) | this function reads the STS status |  |
| [`dwt_readdiagnostics`](#dwt_readdiagnostics) | this function reads the RX signal quality diagnostic data |  |
| [`dwt_configeventcounters`](#dwt_configeventcounters) | This is used to enable/disable the event counter in the IC |  |
| [`dwt_readeventcounters`](#dwt_readeventcounters) | This is used to read the event counters in the IC |  |
| [`dwt_otpwriteandverify`](#dwt_otpwriteandverify) | This is used to program 32-bit value into the DW3000 OTP memory. |  |
| [`dwt_otpverify`](#dwt_otpverify) | *(no description in source)* |  |
| [`dwt_setleds`](#dwt_setleds) | This is used to set up Tx/Rx GPIOs which could be used to control LEDs Note: not completely IC dependent, also needs board with LEDS fitted on right I/O lines       this function enables GPIOs 2 and 3 which are connected to LED3 and LED4 on EVB1000 | ✅ |
| [`dwt_setxtaltrim`](#dwt_setxtaltrim) | This is used to adjust the crystal frequency |  |
| [`dwt_getxtaltrim`](#dwt_getxtaltrim) | This function returns the value of XTAL trim that has been applied during initialisation (dwt_init). This can        be either the value read in OTP memory or a default value. |  |
| [`dwt_repeated_frames`](#dwt_repeated_frames) | This function enables repeated frames to be generated given a frame repetition rate. |  |
| [`dwt_repeated_cw`](#dwt_repeated_cw) | This function will enable a repeated continuous waveform on the device |  |
| [`dwt_configcwmode`](#dwt_configcwmode) | this function sets the DW3000 to transmit cw signal at specific channel frequency |  |
| [`dwt_configcontinuousframemode`](#dwt_configcontinuousframemode) | this function sets the DW3000 to continuous tx frame mode for regulatory approvals testing. |  |
| [`dwt_readtempvbat`](#dwt_readtempvbat) | this function reads the raw battery voltage and temperature values of the DW IC. The values read here will be the current values sampled by DW IC AtoD converters. |  |
| [`dwt_convertrawtemperature`](#dwt_convertrawtemperature) | this function takes in a raw temperature value and applies the conversion factor to give true temperature. The dwt_initialise needs to be called before call to this to ensure pdw3000local->tempP contains the SAR_LTEMP value from OTP. |  |
| [`dwt_convertrawvoltage`](#dwt_convertrawvoltage) | this function takes in a raw voltage value and applies the conversion factor to give true voltage. The dwt_initialise needs to be called before call to this to ensure pdw3000local->vBatP contains the SAR_LVBAT value from OTP |  |
| [`dwt_readwakeuptemp`](#dwt_readwakeuptemp) | this function reads the temperature of the DW3000 that was sampled on waking from Sleep/Deepsleep. They are not current values, but read on last wakeup if DWT_TANDV bit is set in mode parameter of dwt_configuresleep |  |
| [`dwt_readwakeupvbat`](#dwt_readwakeupvbat) | this function reads the battery voltage of the DW3000 that was sampled on waking from Sleep/Deepsleep. They are not current values, but read on last wakeup if DWT_TANDV bit is set in mode parameter of dwt_configuresleep |  |
| [`dwt_calcbandwidthadj`](#dwt_calcbandwidthadj) | this function determines the adjusted bandwidth setting (PG_DELAY bitfield setting) of the DW3000. The adjustemnt is a result of DW3000 internal PG cal routine, given a target count value it will try to find the PG delay which gives the closest count value. |  |
| [`dwt_calcpgcount`](#dwt_calcpgcount) | This is used to take a reference measurement, and the value recorded as the reference is used to adjust the bandwidth of the device when the temperature changes. This function presumes that the PLL is already in the IDLE state. |  |
| [`dwt_writetodevice`](#dwt_writetodevice) | this function is used to write to the DW3000 device registers Notes:        1. Firstly we create a header (the first byte is a header byte)        a. |  |
| [`dwt_readfromdevice`](#dwt_readfromdevice) | this function is used to read from the DW3000 device registers Notes:        1. Firstly we create a header (the first byte is a header byte)        a. |  |
| [`dwt_read32bitoffsetreg`](#dwt_read32bitoffsetreg) | this function is used to read 32-bit value from the DW3000 device registers |  |
| [`dwt_write32bitoffsetreg`](#dwt_write32bitoffsetreg) | this function is used to write 32-bit value to the DW3000 device registers |  |
| [`dwt_read16bitoffsetreg`](#dwt_read16bitoffsetreg) | this function is used to read 16-bit value from the DW3000 device registers |  |
| [`dwt_write16bitoffsetreg`](#dwt_write16bitoffsetreg) | this function is used to write 16-bit value to the DW3000 device registers |  |
| [`dwt_read8bitoffsetreg`](#dwt_read8bitoffsetreg) | this function is used to read an 8-bit value from the DW3000 device registers |  |
| [`dwt_write8bitoffsetreg`](#dwt_write8bitoffsetreg) | this function is used to write an 8-bit value to the DW3000 device registers |  |
| [`dwt_modify32bitoffsetreg`](#dwt_modify32bitoffsetreg) | this function can be used to modify a 32-bit register of DW3000         Used to optimize SPI transaction when only clear or set of know         bits in the register is requierd |  |
| [`dwt_modify8bitoffsetreg`](#dwt_modify8bitoffsetreg) | this function can be used to modify a 16-bit register of DW3000         Used to optimize SPI transaction when only clear or set of know         bits in the register is requierd this function can be used to modify a 8-bit register of DW3000         Used to optimize SPI transaction when only clear or set of know         bits in the register is requierd |  |
| [`dwt_set_keyreg_128`](#dwt_set_keyreg_128) | This function provides the API for the configuration of the AES key before first usage. |  |
| [`dwt_configure_aes`](#dwt_configure_aes) | This function provides the API for the configuration of the AES block before its first usage. |  |
| [`dwt_mic_size_from_bytes`](#dwt_mic_size_from_bytes) | This Gets mic size in bytes and convert it to value to write in AES_CFG |  |
| [`dwt_do_aes`](#dwt_do_aes) | This function provides the API for the job of encript/decript the data block |  |
| [`wakeup_device_with_io`](#wakeup_device_with_io) | *(no description in source)* |  |
| [`dwt_wakeup_ic`](#dwt_wakeup_ic) | This function wakeup device by an IO pin |  |
| [`writetospiwithcrc`](#writetospiwithcrc) | ⚠ *not implemented.* NB: In porting this to a particular microprocessor, the implementer needs to define the two low level abstract functions to write to and read from the SPI the definitions should be in deca_spi.c file. Low level abstract function to write to the SPI, this should be used when DW3000 SPI CRC mode is used Takes two separate byte buffers for write header and write data returns 0 for success, or -1 for error |  |
| [`writetospi`](#writetospi) | NB: In porting this to a particular microprocessor, the implementer needs to define the two low level abstract functions to write to and read from the SPI the definitions should be in deca_spi.c file. Low level abstract function to write to the SPI Takes two separate byte buffers for write header and write data returns 0 for success, or -1 for error |  |
| [`readfromspi`](#readfromspi) | NB: In porting this to a particular microprocessor, the implementer needs to define the two low level abstract functions to write to and read from the SPI the definitions should be in deca_spi.c file. Low level abstract function to write to the SPI Takes two separate byte buffers for write header and write data returns 0 for success, or -1 for error |  |
| [`decamutexon`](#decamutexon) | This function should disable interrupts. This is called at the start of a critical section It returns the IRQ state before disable, this value is used to re-enable in decamutexoff call |  |
| [`decamutexoff`](#decamutexoff) | This is called at the end of a critical section |  |
| [`deca_sleep`](#deca_sleep) | Wait for a given amount of time. NB: The body of this function is defined in deca_sleep.c and is platform specific |  |
| [`deca_usleep`](#deca_usleep) | Wait for a given amount of time. NB: The body of this function is defined in deca_sleep.c and is platform specific |  |
| [`dwt_check_dev_id`](#dwt_check_dev_id) | this reads the device ID and checks if it is the right one |  |
| [`dwt_run_pgfcal`](#dwt_run_pgfcal) | This function runs the PGF calibration. This is needed prior to reception. |  |
| [`dwt_pgf_cal`](#dwt_pgf_cal) | This function runs the PGF calibration. This is needed prior to reception. |  |
| [`dwt_configure_le_address`](#dwt_configure_le_address) | This function is used to write a 16 bit address to a desired Low-Energy device (LE) address. For frame pending to function when the correct bits are set in the frame filtering configuration via the dwt_configureframefilter. |  |
| [`dwt_configuresfdtype`](#dwt_configuresfdtype) | This function configures SFD type only: e.g. IEEE 4a - 8, DW-8, DW-16, or IEEE 4z -8 (binary) The dwt_configure should be called prior to this to configure other parameters |  |

### `dwt_apiversion`

```c
int32_t dwt_apiversion(void);
```

This function returns the version of the API as defined by DW3000_DRIVER_VERSION

### `dwt_setlocaldataptr`

```c
int dwt_setlocaldataptr();
```

> ⚠ Declared in the header, but the library has no implementation. Calling it fails to link.

This function sets the local data structure pointer to point to the element in the local array as given by the index.

**Parameters:**

- `index` — selects the array element to point to. Must be within the array bounds, i.e. < DWT_NUM_DW_DEV

### `dwt_readpgdelay`

```c
uint8_t dwt_readpgdelay(void);
```

Returns the PG delay value of the TX

### `dwt_geticrefvolt`

```c
uint8_t dwt_geticrefvolt(void);
```

This is used to return the read V measured @ 3.3 V value recorded in OTP address 0x8 (VBAT_ADDRESS)

### `dwt_geticreftemp`

```c
uint8_t dwt_geticreftemp(void);
```

This is used to return the read T measured @ 23 C value recorded in OTP address 0x9 (VTEMP_ADDRESS)

### `dwt_getpartid`

```c
uint32_t dwt_getpartid(void);
```

This is used to return the read part ID of the device

### `dwt_getlotid`

```c
uint32_t dwt_getlotid(void);
```

This is used to return the read lot ID of the device

### `dwt_readdevid`

```c
uint32_t dwt_readdevid(void);
```

This is used to return the read device type and revision information of the DW3000 device (MP part is 0xDECA0130)

### `dwt_otprevision`

```c
uint8_t dwt_otprevision(void);
```

This is used to return the read OTP revision

### `dwt_setfinegraintxseq`

```c
void dwt_setfinegraintxseq(uint8_t enable);
```

This function enables/disables the fine grain TX sequencing (enabled by default).

**Parameters:**

- `enable` — 1 to enable fine grain TX sequencing, 0 to disable it.
  - output parameters none
  - no return value

### `dwt_setlnapamode`

```c
void dwt_setlnapamode(uint8_t lna_pa);
```

✅ Used by this project.

This is used to enable GPIO for external LNA or PA functionality - HW dependent, consult the DW3000 User Manual. This can also be used for debug as enabling TX and RX GPIOs is quite handy to monitor DW3000's activity.

**Parameters:**

- `lna_pa` — bit field: bit 0 if set will enable LNA functionality,
  - : bit 1 if set will enable PA functionality,
  - : to disable LNA/PA set the bits to 0 (

### `dwt_initialise`

```c
int dwt_initialise(uint8_t mode);
```

✅ Used by this project.

This function initialises the DW3000 transceiver: it reads its DEV_ID register (address 0x00) to verify the IC is one supported by this software (e.g. DW3000 32-bit device ID value is 0xDECA03xx). Then it does any initial once only device configurations needed for use and initialises as necessary any static data items belonging to this low-level driver.

**Parameters:**

- `mode` — mask which defines which OTP values to read.

### `dwt_setdwstate`

```c
void dwt_setdwstate(uint8_t state);
```

This function can place DW3000 into IDLE/IDLE_PLL or IDLE_RC mode when it is not actively in TX or RX.

**Parameters:**

- `state` — DWT_DW_IDLE (1) to put DW3000 into IDLE/IDLE_PLL state; DWT_DW_INIT (0) to put DW3000 into INIT_RC state;
  - DWT_DE_IDLE_RC (2) to put DW3000 into IDLE_RC state.
  - output parameters none
  - no return value

### `dwt_enablegpioclocks`

```c
void dwt_enablegpioclocks(void);
```

This is used to enable GPIO clocks. The clocks are needed to ensure correct GPIO operation

### `dwt_restoreconfig`

```c
void dwt_restoreconfig(void);
```

This function needs to be called after device is woken up from DEEPSLEEP/SLEEP state, to restore the configuration which has not been automatically restored from AON

**Returns:** DWT_SUCCESS

### `dwt_configurestsmode`

```c
void dwt_configurestsmode(uint8_t stsMode);
```

This function configures STS mode: e.g. DWT_STS_MODE_OFF, DWT_STS_MODE_1 etc The dwt_configure should be called prior to this to configure other parameters

**Parameters:**

- `stsMode` — e.g. DWT_STS_MODE_OFF, DWT_STS_MODE_1 etc.

**Returns:** DWT_SUCCESS

### `dwt_configure`

```c
int dwt_configure(dwt_config_t *config);
```

✅ Used by this project.

This function provides the main API for the configuration of the DW3000 and this low-level driver. The input is a pointer to the data structure of type dwt_config_t that holds all the configurable items. The dwt_config_t structure shows which ones are supported

**Parameters:**

- `config` — pointer to the configuration structure, which contains the device configuration data.

**Returns:** DWT_SUCCESS or DWT_ERROR (e.g. when PLL CAL fails / PLL fails to lock)

### `dwt_configuretxrf`

```c
void dwt_configuretxrf(dwt_txconfig_t *config);
```

✅ Used by this project.

This function provides the API for the configuration of the TX spectrum including the power and pulse generator delay. The input is a pointer to the data structure of type dwt_txconfig_t that holds all the configurable items.

**Parameters:**

- `config` — pointer to the txrf configuration structure, which contains the tx rf config data

### `dwt_configurestsloadiv`

```c
void dwt_configurestsloadiv(void);
```

This function re-loads the STS AES initial value

### `dwt_configmrxlut`

```c
void dwt_configmrxlut(uint8_t channel);
```

This function sets the default values of the lookup tables depending on the channel selected.

**Parameters:**

- `[in]` channel — Channel that the device will be transmitting/receiving on.
  - no return value

### `dwt_configurestskey`

```c
void dwt_configurestskey(dwt_sts_cp_key_t* pStsKey);
```

This function configures the STS AES 128 bit key value. the default value is [31:00]c9a375fa,                      [63:32]8df43a20,                      [95:64]b5e5a4ed,                     [127:96]0738123b

**Parameters:**

- `pStsKey` — the pointer to the structure of dwt_sts_cp_key_t type, which holds the AES128 key value to generate STS

### `dwt_configurestsiv`

```c
void dwt_configurestsiv(dwt_sts_cp_iv_t* pStsIv);
```

This function configures the STS AES 128 bit initial value, the default value is 1, i.e. DW3000 reset value is 1.

**Parameters:**

- `pStsIv` — the pointer to the structure of dwt_sts_cp_iv_t type, which holds the IV value to generate STS

### `dwt_setrxantennadelay`

```c
void dwt_setrxantennadelay(uint16_t antennaDly);
```

✅ Used by this project.

This API function writes the antenna delay (in time units) to RX registers

**Parameters:**

- `rxDelay` — this is the total (RX) antenna delay value, which
  - will be programmed into the RX register

### `dwt_settxantennadelay`

```c
void dwt_settxantennadelay(uint16_t antennaDly);
```

✅ Used by this project.

This API function writes the antenna delay (in time units) to TX registers

**Parameters:**

- `txDelay` — this is the total (TX) antenna delay value, which
  - will be programmed into the TX delay register

### `dwt_writetxdata`

```c
int dwt_writetxdata(uint16_t txDataLength, uint8_t *txDataBytes, uint16_t txBufferOffset);
```

✅ Used by this project.

This API function writes the supplied TX data into the DW3000's TX buffer. The input parameters are the data length in bytes and a pointer to those data bytes.

**Parameters:**

- `txDataLength` — This is the total length of data (in bytes) to write to the tx buffer.
  - Note: the size of tx buffer is 1024 bytes.
  - The standard PHR mode allows to transmit frames of up to 127 bytes (including 2 byte CRC)
  - The extended PHR mode allows to transmit frames of up to 1023 bytes (including 2 byte CRC)
  - if > 127 is programmed, DWT_PHRMODE_EXT needs to be set in the phrMode configuration
  - see dwt_configure function
- `txDataBytes` — Pointer to the user's buffer containing the data to send.
- `txBufferOffset` — This specifies an offset in the DW IC's TX Buffer at which to start writing data.

### `dwt_writetxfctrl`

```c
void dwt_writetxfctrl(uint16_t txFrameLength, uint16_t txBufferOffset, uint8_t ranging);
```

✅ Used by this project.

This API function configures the TX frame control register before the transmission of a frame

**Parameters:**

- `txFrameLength` — this is the length of TX message (including the 2 byte CRC) - max is 1023
  - NOTE: standard PHR mode allows up to 127 bytes
  - if > 127 is programmed, DWT_PHRMODE_EXT needs to be set in the phrMode configuration
  - see dwt_configure function
- `txBufferOffset` — the offset in the tx buffer to start writing the data
- `ranging` — 1 if this is a ranging frame, else 0

### `dwt_setplenfine`

```c
void dwt_setplenfine(uint8_t preambleLength);
```

This API function is used to configure frame preamble length, the frame premable length can be configured in steps of 8, from 16 to 2048 symbols. If a non-zero value is configured, then the TXPSR_PE setting is ignored.

**Parameters:**

- `preambleLength` — sets the length of the preamble, value of 0 disables this setting and the length of the
  - frame will be dependent on the TXPSR_PE setting as configured by dwt_configure function

### `dwt_starttx`

```c
int dwt_starttx(uint8_t mode);
```

✅ Used by this project.

This call initiates the transmission, input parameter indicates which TX mode is used see below

**Parameters:**

- `mode` — if mode = DWT_START_TX_IMMEDIATE - immediate TX (no response expected)
  - if mode = DWT_START_TX_DELAYED - delayed TX (no response expected) at specified time (time in DX_TIME register)
  - if mode = DWT_START_TX_DLY_REF - delayed TX (no response expected) at specified time (time in DREF_TIME register + any time in DX_TIME register)
  - if mode = DWT_START_TX_DLY_RS - delayed TX (no response expected) at specified time (time in RX_TIME_0 register + any time in DX_TIME register)
  - if mode = DWT_START_TX_DLY_TS - delayed TX (no response expected) at specified time (time in TX_TIME_LO register + any time in DX_TIME register)
  - if mode = DWT_START_TX_IMMEDIATE | DWT_RESPONSE_EXPECTED - immediate TX (response expected - so the receiver will be automatically turned on after TX is done)
  - if mode = DWT_START_TX_DELAYED | DWT_RESPONSE_EXPECTED - delayed TX (response expected - so the receiver will be automatically turned on after TX is done)
  - if mode = DWT_START_TX_CCA - Send the frame if no preamble detected within PTO time
  - if mode = DWT_START_TX_CCA | DWT_RESPONSE_EXPECTED - Send the frame if no preamble detected within PTO time and then enable RX

### `dwt_setreferencetrxtime`

```c
void dwt_setreferencetrxtime(uint32_t reftime);
```

This API function configures the reference time used for relative timing of delayed sending and reception. The value is at a 8ns resolution.

**Parameters:**

- `reftime` — the reference time (which together with DX_TIME or TX timestamp or RX timestamp time is used to define a
  - transmission time or delayed RX on time)
  - output parameters none
  - no return value

### `dwt_setdelayedtrxtime`

```c
void dwt_setdelayedtrxtime(uint32_t starttime);
```

✅ Used by this project.

This API function configures the delayed transmit time or the delayed RX on time

**Parameters:**

- `starttime` — the TX/RX start time (the 32 bits should be the high 32 bits of the system time at which to send the message,
  - or at which to turn on the receiver)
  - output parameters none
  - no return value

### `dwt_readtxtimestamp`

```c
void dwt_readtxtimestamp(uint8_t * timestamp);
```

This is used to read the TX timestamp (adjusted with the programmed antenna delay)

**Parameters:**

- `timestamp` — a pointer to a 5-byte buffer which will store the read TX timestamp time
  - output parameters - the timestamp buffer will contain the value after the function call
  - no return value

### `dwt_readtxtimestamphi32`

```c
uint32_t dwt_readtxtimestamphi32(void);
```

This is used to read the high 32-bits of the TX timestamp (adjusted with the programmed antenna delay)

### `dwt_readtxtimestamplo32`

```c
uint32_t dwt_readtxtimestamplo32(void);
```

✅ Used by this project.

This is used to read the low 32-bits of the TX timestamp (adjusted with the programmed antenna delay)

### `dwt_readpdoa`

```c
int16_t dwt_readpdoa(void);
```

This is used to read the PDOA result, it is the phase difference between either the Ipatov and STS POA, or the two STS POAs, depending on the PDOA mode of operation. (POA - Phase Of Arrival)

### `dwt_readtdoa`

```c
void dwt_readtdoa(uint8_t * tdoa);
```

This function is used to read the TDOA (Time Difference On Arrival). The TDOA value that is read from the register is 41-bits in length. However, 6 bytes (or 48 bits) are read from the register.

**Parameters:**

- `tdoa` — time difference on arrival — buffer of 6 bytes that will be filled with TDOA value by calling this function
  - no return value

### `dwt_readrxtimestamp`

```c
void dwt_readrxtimestamp(uint8_t * timestamp);
```

This is used to read the RX timestamp (adjusted time of arrival)

**Parameters:**

- `timestamp` — a pointer to a 5-byte buffer which will store the read RX timestamp time
  - output parameters - the timestamp buffer will contain the value after the function call
  - no return value

### `dwt_readrxtimestampunadj`

```c
void dwt_readrxtimestampunadj(uint8_t * timestamp);
```

*No description in source.*

### `dwt_readrxtimestamp_ipatov`

```c
void dwt_readrxtimestamp_ipatov(uint8_t * timestamp);
```

This is used to read the RX timestamp (adjusted time of arrival) w.r.t. Ipatov CIR

**Parameters:**

- `timestamp` — a pointer to a 5-byte buffer which will store the read RX timestamp time
  - output parameters - the timestamp buffer will contain the value after the function call
  - no return value

### `dwt_readrxtimestamp_sts`

```c
void dwt_readrxtimestamp_sts(uint8_t * timestamp);
```

This is used to read the RX timestamp (adjusted time of arrival) w.r.t. STS CIR

**Parameters:**

- `timestamp` — a pointer to a 5-byte buffer which will store the read RX timestamp time
  - output parameters - the timestamp buffer will contain the value after the function call
  - no return value

### `dwt_readrxtimestamphi32`

```c
uint32_t dwt_readrxtimestamphi32(void);
```

This is used to read the high 32-bits of the RX timestamp (adjusted with the programmed antenna delay)

### `dwt_readrxtimestamplo32`

```c
uint32_t dwt_readrxtimestamplo32(void);
```

✅ Used by this project.

This is used to read the low 32-bits of the RX timestamp (adjusted with the programmed antenna delay)

### `dwt_readsystimestamphi32`

```c
uint32_t dwt_readsystimestamphi32(void);
```

This is used to read the high 32-bits of the system time

### `dwt_forcetrxoff`

```c
void dwt_forcetrxoff(void);
```

This is used to turn off the transceiver

### `dwt_rxenable`

```c
int dwt_rxenable(int mode);
```

✅ Used by this project.

This call turns on the receiver, can be immediate or delayed (depending on the mode parameter). In the case of a "late" error the receiver will only be turned on if the DWT_IDLE_ON_DLY_ERR is not set. The receiver will stay turned on, listening to any messages until it either receives a good frame, an error (CRC, PHY header, Reed Solomon) or  it times out (SFD, Preamble or Frame).

**Parameters:**

- `mode` — this can be one of the following allowed values:
  - DWT_START_RX_IMMEDIATE 0x00 Enable the receiver immediately
  - DWT_START_RX_DELAYED 0x01 Set up delayed RX, if "late" error triggers, then the RX will be enabled immediately
  - DWT_IDLE_ON_DLY_ERR 0x02 If delayed RX failed due to "late" error then if this
  - flag is set the RX will not be re-enabled immediately, and device will be in IDLE when function exits
  - DWT_START_RX_DLY_REF 0x04 Enable the receiver at specified time (time in DREF_TIME register + any time in DX_TIME register)
  - DWT_START_RX_DLY_RS 0x08 Enable the receiver at specified time (time in RX_TIME_0 register + any time in DX_TIME register)
  - DWT_START_RX_DLY_TS 0x10 Enable the receiver at specified time (time in TX_TIME_LO register + any time in DX_TIME register)
  - e.g.
  - (DWT_START_RX_DELAYED | DWT_IDLE_ON_DLY_ERR) 0x03 used to disable re-enabling of receiver if delayed RX failed due to "late" error
  - returns DWT_SUCCESS for success, or DWT_ERROR for error (e.g. a delayed receive enable will be too far in the future if delayed time has passed)

### `dwt_setsniffmode`

```c
void dwt_setsniffmode(uint8_t enable, uint8_t timeOn, uint8_t timeOff);
```

enable/disable and configure SNIFF mode.

**Parameters:**

- `enable` — 1 to enable SNIFF mode, 0 to disable. When 0, all other parameters are not taken into account.
- `timeOn` — duration of receiver ON phase, expressed in multiples of PAC size. The counter automatically adds 1 PAC
  - size to the value set. Min value that can be set is 1 (i.e. an ON time of 2 PAC size), max value is 15.
- `timeOff` — duration of receiver OFF phase, expressed in multiples of 128/125 μs (~1 μs). Max value is 255.

### `dwt_setdblrxbuffmode`

```c
void dwt_setdblrxbuffmode(dwt_dbl_buff_state_e dbl_buff_state, dwt_dbl_buff_mode_e dbl_buff_mode);
```

This call enables the double receive buffer mode

**Parameters:**

- `dbl_buff_state` — enum variable for enabling/disabling double buffering mode
- `dbl_buff_mode` — enum variable for Receiver Auto-Re-enable

### `dwt_signal_rx_buff_free`

```c
void dwt_signal_rx_buff_free(void);
```

This call signal to the chip that the specific RX buff is free for fill

**Parameters:**

- `None`

### `dwt_setrxtimeout`

```c
void dwt_setrxtimeout(uint32_t time);
```

✅ Used by this project.

This call enables RX timeout (SY_STAT_RFTO event)

**Parameters:**

- `time` — how long the receiver remains on from the RX enable command
  - The time parameter used here is in 1.0256 us (512/499.2MHz) units
  - If set to 0 the timeout is disabled.

### `dwt_setpreambledetecttimeout`

```c
void dwt_setpreambledetecttimeout(uint16_t timeout);
```

This call enables preamble timeout (SY_STAT_RXPTO event)

**Parameters:**

- `timeout` — Preamble detection timeout, expressed in multiples of PAC size. The counter automatically adds 1 PAC
  - size to the value set. Min value that can be set is 1 (i.e. a timeout of 2 PAC size).

### `dwt_calibratesleepcnt`

```c
uint16_t dwt_calibratesleepcnt(void);
```

calibrates the local oscillator as its frequency can vary between 15 and 34kHz depending on temp and voltage

### `dwt_configuresleep`

```c
void dwt_configuresleep(uint16_t mode, uint8_t wake);
```

sets the sleep counter to new value, this function programs the high 16-bits of the 28-bit counter configures the device for both DEEP_SLEEP and SLEEP modes, and on-wake mode i.e. before entering the sleep, the device should be programmed for TX or RX, then upon "waking up" the TX/RX settings will be preserved and the device can immediately perform the desired action TX/RX

**Parameters:**

- `sleepcnt` — this it value of the sleep counter to program
- `mode` — config on-wake parameters
- `wake` — config wake up parameters

### `dwt_clearaonconfig`

```c
void dwt_clearaonconfig(void);
```

this function clears the AON configuration in DW3000

### `dwt_entersleep`

```c
void dwt_entersleep(uint8_t idle_rc);
```

This function puts the device into deep sleep or sleep. dwt_configuresleep() should be called first to configure the sleep and on-wake/wake-up parameters

**Parameters:**

- `idle_rc` — if this is set to DWT_DW_IDLE_RC, the auto INIT2IDLE bit will be cleared prior to going to sleep
  - thus after wakeup device will stay in IDLE_RC state

### `dwt_entersleepaftertx`

```c
void dwt_entersleepaftertx(uint8_t enable);
```

sets the auto TX to sleep bit. This means that after a frame transmission the device will enter deep sleep mode. The dwt_configuresleep() function needs to be called before this to configure the on-wake settings

**Parameters:**

- `enable` — 1 to configure the device to enter deep sleep after TX, 0 - disables the configuration

### `dwt_setcallbacks`

```c
void dwt_setcallbacks(dwt_cb_t cbTxDone, dwt_cb_t cbRxOk, dwt_cb_t cbRxTo, dwt_cb_t cbRxErr, dwt_cb_t cbSPIErr, dwt_cb_t cbSPIRdy);
```

This function is used to register the different callbacks called when one of the corresponding event occurs.

**Parameters:**

- `cbTxDone` — the pointer to the TX confirmation event callback function
- `cbRxOk` — the pointer to the RX good frame event callback function
- `cbRxTo` — the pointer to the RX timeout events callback function
- `cbRxErr` — the pointer to the RX error events callback function
- `cbSPIErr` — the pointer to the SPI error events callback function
- `cbSPIRdy` — the pointer to the SPI ready events callback function

### `dwt_checkirq`

```c
uint8_t dwt_checkirq(void);
```

This function checks if the IRQ line is active - this is used instead of interrupt handler

**Returns:** value is 1 if the IRQS bit is set and 0 otherwise

### `dwt_checkidlerc`

```c
uint8_t dwt_checkidlerc(void);
```

✅ Used by this project.

This function checks if the DW3000 is in IDLE_RC state

**Returns:** value is 1 if the IDLE_RC bit is set and 0 otherwise

### `dwt_isr`

```c
void dwt_isr(void);
```

This is the DW3000's general Interrupt Service Routine. It will process/report the following events:          - RXFCG (through cbRxOk callback)          - TXFRS (through cbTxDone callback)          - RXRFTO/RXPTO (through cbRxTo callback)          - RXPHE/RXFCE/RXRFSL/RXSFDTO/AFFREJ/LDEERR (through cbRxErr callback)        For all events, corresponding interrupts are cleared and necessary resets are performed. In addition, in the RXFCG case,        received frame information and frame control are read before calling the callback.

### `dwt_setinterrupt`

```c
void dwt_setinterrupt(uint32_t bitmask_lo, uint32_t bitmask_hi, dwt_INT_options_e INT_options);
```

This function enables the specified events to trigger an interrupt. The following events can be found in SYS_ENABLE_LO and SYS_ENABLE_HI registers.

**Parameters:**

- `bitmask_lo` — sets the events in SYS_ENABLE_LO_ID register which will generate interrupt
- `bitmask_hi` — sets the events in SYS_ENABLE_HI_ID register which will generate interrupt
- `operation` — if set to DWT_ENABLE_INT additional interrupts as selected in the bitmask are enabled
  - - if set to DWT_ENABLE_INT_ONLY the interrupts in the bitmask are forced to selected state -
  - i.e. the mask is written to the register directly.
  - - otherwise (if set to DWT_DISABLE_INT) clear the interrupts as selected in the bitmask

### `dwt_setpanid`

```c
void dwt_setpanid(uint16_t panID);
```

This is used to set the PAN ID

**Parameters:**

- `panID` — this is the PAN ID

### `dwt_setaddress16`

```c
void dwt_setaddress16(uint16_t shortAddress);
```

This is used to set 16-bit (short) address

**Parameters:**

- `shortAddress` — this sets the 16 bit short address

### `dwt_seteui`

```c
void dwt_seteui(uint8_t *eui64);
```

This is used to set the EUI 64-bit (long) address

**Parameters:**

- `eui64` — this is the pointer to a buffer that contains the 64bit address

### `dwt_geteui`

```c
void dwt_geteui(uint8_t *eui64);
```

This is used to get the EUI 64-bit from the DW3000

**Parameters:**

- `eui64` — this is the pointer to a buffer that will contain the read 64-bit EUI value

### `dwt_aon_read`

```c
uint8_t dwt_aon_read(uint16_t aon_address);
```

This is used to read from AON memory

**Parameters:**

- `aon_address` — this is the address of the memory location to read
  - output parameters - None
  - returns 8-bits read from given AON memory address

### `dwt_aon_write`

```c
void dwt_aon_write(uint16_t aon_address, uint8_t aon_write_data);
```

This is used to write to AON memory

**Parameters:**

- `aon_address` — this is the address of the memory location to write
- `aon_write_data` — this is the data to write
  - output parameters - None
  - no return value

### `dwt_otpread`

```c
void dwt_otpread(uint16_t address, uint32_t *array, uint8_t length);
```

This is used to read the OTP data from given address into provided array

**Parameters:**

- `address` — this is the OTP address to read from
- `array` — this is the pointer to the array into which to read the data
- `length` — this is the number of 32 bit words to read (array needs to be at least this length)

### `dwt_configureframefilter`

```c
void dwt_configureframefilter(uint16_t enabletype, uint16_t filtermode);
```

This is used to enable the frame filtering - (the default option is to accept any data and ACK frames with correct destination address

**Parameters:**

- `enabletype` (bitmask) — enables/disables the frame filtering and configures 802.15.4 type
  - DWT_FF_ENABLE_802_15_4 0x2 // use 802.15.4 filtering rules
  - DWT_FF_DISABLE 0x0 // disable FF
- `filtermode` (bitmask) — configures the frame filtering options according to
  - DWT_FF_BEACON_EN 0x001 // beacon frames allowed
  - DWT_FF_DATA_EN 0x002 // data frames allowed
  - DWT_FF_ACK_EN 0x004 // ack frames allowed
  - DWT_FF_MAC_EN 0x008 // mac control frames allowed
  - DWT_FF_RSVD_EN 0x010 // reserved frame types allowed
  - DWT_FF_MULTI_EN 0x020 // multipurpose frames allowed
  - DWT_FF_FRAG_EN 0x040 // fragmented frame types allowed
  - DWT_FF_EXTEND_EN 0x080 // extended frame types allowed
  - DWT_FF_COORD_EN 0x100 // behave as coordinator (can receive frames with no dest address (PAN ID has to match))
  - DWT_FF_IMPBRCAST_EN 0x200 // allow MAC implicit broadcast

### `dwt_generatecrc8`

```c
uint8_t dwt_generatecrc8(const uint8_t* byteArray, uint8_t flen, uint8_t crcInit);
```

this function is used to calculate 8-bit CRC, it uses 100000111 polynomial (i.e. P(x) = x^8+ x^2+ x^1+ x^0)

**Parameters:**

- `byteArray` — data to calculate CRC for
- `flen` — length of byteArray
- `crcInit` — initialisation value for CRC calculation

### `dwt_enablespicrccheck`

```c
void dwt_enablespicrccheck(dwt_spi_crc_mode_e crc_mode, dwt_spierrcb_t spireaderr_cb);
```

This is used to enable SPI CRC check in DW3000

**Parameters:**

- `crc_mode` — if set to DWT_SPI_CRC_MODE_WR then SPI CRC checking will be performed in DW3000 on each SPI write
  - last byte of the SPI write transaction needs to be the 8-bit CRC, if it does not match
  - the one calculated by DW3000 SPI CRC ERROR event will be set in the status register (SYS_STATUS_SPICRC)
- `spireaderr_cb` — this needs to contain the callback function pointer which will be called when SPI read error
  - is detected (when the DW3000 generated CRC does not match the one calculated by dwt_generatecrc8
  - following the SPI read transaction)

### `dwt_enableautoack`

```c
void dwt_enableautoack(uint8_t responseDelayTime, uint8_t enable);
```

This call enables the auto-ACK feature. If the responseDelayTime (parameter) is 0, the ACK will be sent a.s.a.p. otherwise it will be sent with a programmed delay (in symbols), max is 255.

**Parameters:**

- `responseDelayTime` — if non-zero the ACK is sent after this delay, max is 255.
- `enable` — enables or disables the auto-ACK feature

### `dwt_setrxaftertxdelay`

```c
void dwt_setrxaftertxdelay(uint32_t rxDelayTime);
```

✅ Used by this project.

This sets the receiver turn on delay time after a transmission of a frame

**Parameters:**

- `rxDelayTime` — (20 bits) - the delay is in UWB microseconds

### `dwt_softreset`

```c
void dwt_softreset(void);
```

✅ Used by this project.

this function resets the DW3000

### `dwt_readrxdata`

```c
void dwt_readrxdata(uint8_t *buffer, uint16_t length, uint16_t rxBufferOffset);
```

✅ Used by this project.

This is used to read the data from the RX buffer, from an offset location give by offset parameter

**Parameters:**

- `buffer` — the buffer into which the data will be read
- `length` — the length of data to read (in bytes)
- `rxBufferOffset` — the offset in the rx buffer from which to read the data

### `dwt_read_rx_scratch_data`

```c
void dwt_read_rx_scratch_data(uint8_t *buffer, uint16_t length, uint16_t rxBufferOffset);
```

This is used to read the data from the RX scratch buffer, from an offset location given by offset parameter.

**Parameters:**

- `buffer` — the buffer into which the data will be read
- `length` — the length of data to read (in bytes)
- `rxBufferOffset` — the offset in the rx buffer from which to read the data

### `dwt_readaccdata`

```c
void dwt_readaccdata(uint8_t *buffer, uint16_t len, uint16_t accOffset);
```

This is used to read the 18 bit data from the Accumulator buffer, from an offset location give by offset parameter        for 18 bit complex samples, each sample is 6 bytes (3 real and 3 imaginary)

**Parameters:**

- `buffer` — the buffer into which the data will be read
- `length` — the length of data to read (in bytes)
- `accOffset` — the offset in the acc buffer from which to read the data, this is a complex sample index
  - e.g. to read 10 samples starting at sample 100
  - buffer would need to be >= 10*6 + 1, length is 61 (1 is for dummy), accOffset is 100

### `dwt_readclockoffset`

```c
int16_t dwt_readclockoffset(void);
```

✅ Used by this project.

This is used to read the crystal offset (relating to the frequency offset of the far DW3000 device compared to this one)        Note: the returned signed 16-bit number shoudl be divided by 16 to get ppm offset.

**Returns:** value - the (int12) signed offset value. (s[6:-4])                A positive value means the local RX clock is running faster than the remote TX device.

### `dwt_readcarrierintegrator`

```c
int32_t dwt_readcarrierintegrator(void);
```

This is used to read the RX carrier integrator value (relating to the frequency offset of the TX node)

**Returns:** value - the (int32_t) signed carrier integrator value.                A positive value means the local RX clock is running faster than the remote TX device.

### `dwt_configciadiag`

```c
void dwt_configciadiag(uint8_t enable_mask);
```

this function enables CIA diagnostic data. When turned on the following registers will be logged: IP_TOA_LO, IP_TOA_HI, STS_TOA_LO, STS_TOA_HI, STS1_TOA_LO, STS1_TOA_HI, CIA_TDOA_0, CIA_TDOA_1_PDOA, CIA_DIAG_0, CIA_DIAG_1

**Parameters:**

- `enable_mask` : DW_CIA_DIAG_LOG_MAX (0x8) //CIA to copy to swinging set a maximum set of diagnostic registers in Double Buffer mode
  - DW_CIA_DIAG_LOG_MID (0x4) //CIA to copy to swinging set a medium set of diagnostic registers in Double Buffer mode
  - DW_CIA_DIAG_LOG_MIN (0x2) //CIA to copy to swinging set a minimal set of diagnostic registers in Double Buffer mode
  - DW_CIA_DIAG_LOG_ALL (0x1) //CIA to log all diagnostic registers
  - DW_CIA_DIAG_LOG_MIN (0x0) //CIA to log reduced set of diagnostic registers

### `dwt_readstsquality`

```c
int dwt_readstsquality(int16_t* rxStsQualityIndex);
```

this function reads the STS signal quality index

**Parameters:**

- `rxStsQualityIndex` — the (int16_t) signed STS quality index value.

**Returns:** value - >=0 for good and < 0 if bad STS quality. Note: For the 64 MHz PRF if value is >= 90% of the STS length then we can assume good STS reception.       Otherwise the STS timestamp may not be accurate.

### `dwt_readstsstatus`

```c
int dwt_readstsstatus(uint16_t* stsStatus, uint8_t sts_num);
```

this function reads the STS status

**Parameters:**

- `stsstatus` — the (uint8_t) STS status value.
- `sts_num` — 0 for 1st STS, 1 for 2nd STS (2nd only valid when PDOA Mode 3 is used)

**Returns:** value 0 for good/valid STS < 0 if bad STS quality.

### `dwt_readdiagnostics`

```c
void dwt_readdiagnostics(dwt_rxdiag_t * diagnostics);
```

this function reads the RX signal quality diagnostic data

**Parameters:**

- `diagnostics` — diagnostic structure pointer, this will contain the diagnostic data read from the DW3000

### `dwt_configeventcounters`

```c
void dwt_configeventcounters(uint8_t enable);
```

This is used to enable/disable the event counter in the IC

**Parameters:**

- `-` enable — 1 enables (and reset), 0 disables the event counters

### `dwt_readeventcounters`

```c
void dwt_readeventcounters(dwt_deviceentcnts_t *counters);
```

This is used to read the event counters in the IC

**Parameters:**

- `counters` — pointer to the dwt_deviceentcnts_t structure which will hold the read data

### `dwt_otpwriteandverify`

```c
int dwt_otpwriteandverify(uint32_t value, uint16_t address);
```

This is used to program 32-bit value into the DW3000 OTP memory.

**Parameters:**

- `value` — this is the 32-bit value to be programmed into OTP
- `address` — this is the 16-bit OTP address into which the 32-bit value is programmed

### `dwt_otpverify`

```c
int dwt_otpverify(uint32_t value, uint16_t address);
```

*No description in source.*

### `dwt_setleds`

```c
void dwt_setleds(uint8_t mode);
```

✅ Used by this project.

This is used to set up Tx/Rx GPIOs which could be used to control LEDs Note: not completely IC dependent, also needs board with LEDS fitted on right I/O lines       this function enables GPIOs 2 and 3 which are connected to LED3 and LED4 on EVB1000

**Parameters:**

- `mode` — this is a bit field interpreted as follows:
  - - bit 0: 1 to enable LEDs, 0 to disable them
  - - bit 1: 1 to make LEDs blink once on init. Only valid if bit 0 is set (enable LEDs)
  - - bit 2 to 7: reserved
  - output parameters none
  - no return value

### `dwt_setxtaltrim`

```c
void dwt_setxtaltrim(uint8_t value);
```

This is used to adjust the crystal frequency

**Parameters:**

- `value` — crystal trim value (in range 0x0 to 0x3F) 64 steps (~1.65ppm per step)

### `dwt_getxtaltrim`

```c
uint8_t dwt_getxtaltrim(void);
```

This function returns the value of XTAL trim that has been applied during initialisation (dwt_init). This can        be either the value read in OTP memory or a default value.

### `dwt_repeated_frames`

```c
void dwt_repeated_frames(uint32_t framerepetitionrate);
```

This function enables repeated frames to be generated given a frame repetition rate.

**Parameters:**

- `framerepetitionrate` — Value specifying the rate at which frames will be repeated.
  - If the value is less than the frame duration, the frames are sent
  - back-to-back.

### `dwt_repeated_cw`

```c
void dwt_repeated_cw(uint8_t cw_enable, uint8_t cw_mode_config);
```

This function will enable a repeated continuous waveform on the device

**Parameters:**

- `cw_enable` — CW mode enable
- `cw_mode_config` — CW configuration mode.

### `dwt_configcwmode`

```c
void dwt_configcwmode(uint8_t channel);
```

this function sets the DW3000 to transmit cw signal at specific channel frequency

### `dwt_configcontinuousframemode`

```c
void dwt_configcontinuousframemode(uint32_t framerepetitionrate, uint8_t channel);
```

this function sets the DW3000 to continuous tx frame mode for regulatory approvals testing.

**Parameters:**

- `framerepetitionrate` — This is a 32-bit value that is used to set the interval between transmissions.
  - The minimum value is 4. The units are approximately 8 ns. (or more precisely 512/(499.2e6*128) seconds)).
- `channel` — 5 or 9

### `dwt_readtempvbat`

```c
uint16_t dwt_readtempvbat(void);
```

this function reads the raw battery voltage and temperature values of the DW IC. The values read here will be the current values sampled by DW IC AtoD converters.

### `dwt_convertrawtemperature`

```c
float dwt_convertrawtemperature(uint8_t raw_temp);
```

this function takes in a raw temperature value and applies the conversion factor to give true temperature. The dwt_initialise needs to be called before call to this to ensure pdw3000local->tempP contains the SAR_LTEMP value from OTP.

**Parameters:**

- `raw_temp` — this is the 8-bit raw temperature value as read by dwt_readtempvbat

### `dwt_convertrawvoltage`

```c
float dwt_convertrawvoltage(uint8_t raw_voltage);
```

this function takes in a raw voltage value and applies the conversion factor to give true voltage. The dwt_initialise needs to be called before call to this to ensure pdw3000local->vBatP contains the SAR_LVBAT value from OTP

**Parameters:**

- `raw_voltage` — this is the 8-bit raw voltage value as read by dwt_readtempvbat

### `dwt_readwakeuptemp`

```c
uint8_t dwt_readwakeuptemp(void);
```

this function reads the temperature of the DW3000 that was sampled on waking from Sleep/Deepsleep. They are not current values, but read on last wakeup if DWT_TANDV bit is set in mode parameter of dwt_configuresleep

### `dwt_readwakeupvbat`

```c
uint8_t dwt_readwakeupvbat(void);
```

this function reads the battery voltage of the DW3000 that was sampled on waking from Sleep/Deepsleep. They are not current values, but read on last wakeup if DWT_TANDV bit is set in mode parameter of dwt_configuresleep

### `dwt_calcbandwidthadj`

```c
uint8_t dwt_calcbandwidthadj(uint16_t target_count, uint8_t channel);
```

this function determines the adjusted bandwidth setting (PG_DELAY bitfield setting) of the DW3000. The adjustemnt is a result of DW3000 internal PG cal routine, given a target count value it will try to find the PG delay which gives the closest count value. Manual sequencing of TX blocks and TX clocks need to be enabled for either channel 5 or 9.

**Parameters:**

- `target_count` — uint16_t - the PG count target to reach in order to correct the bandwidth
- `channel` — int - The channel to configure for the corrected bandwith (5 or 9)

### `dwt_calcpgcount`

```c
uint16_t dwt_calcpgcount(uint8_t pgdly, uint8_t channel);
```

This is used to take a reference measurement, and the value recorded as the reference is used to adjust the bandwidth of the device when the temperature changes. This function presumes that the PLL is already in the IDLE state.

**Parameters:**

- `pgdly` — uint8_t - the PG_DELAY (max value 63) to set (to control bandwidth), and to find the corresponding count value for
- `channel` — int - The channel to configure for the corrected bandwith (5 or 9)

### `dwt_writetodevice`

```c
void dwt_writetodevice ( uint32_t recordNumber, // input parameter - ID of register file or buffer being accessed uint16_t index, // input parameter - byte index into register file or buffer being accessed uint16_t length, // input parameter - number of bytes being written uint8_t *buffer // input parameter - pointer to buffer containing the 'length' bytes to be written );
```

this function is used to write to the DW3000 device registers Notes:        1. Firstly we create a header (the first byte is a header byte)        a. check if sub index is used, if subindexing is used - set bit-6 to 1 to signify that the sub-index address follows the register index byte        b.

**Parameters:**

- `recordNumber` — ID of register file or buffer being accessed
- `index` — byte index into register file or buffer being accessed
- `length` — number of bytes being written
- `buffer` — pointer to buffer containing the 'length' bytes to be written

### `dwt_readfromdevice`

```c
void dwt_readfromdevice ( uint32_t recordNumber, // input parameter - ID of register file or buffer being accessed uint16_t index, // input parameter - byte index into register file or buffer being accessed uint16_t length, // input parameter - number of bytes being read uint8_t *buffer // input parameter - pointer to buffer in which to return the read data. );
```

this function is used to read from the DW3000 device registers Notes:        1. Firstly we create a header (the first byte is a header byte)        a. check if sub index is used, if subindexing is used - set bit-6 to 1 to signify that the sub-index address follows the register index byte        b.

**Parameters:**

- `recordNumber` — ID of register file or buffer being accessed
- `index` — byte index into register file or buffer being accessed
- `length` — number of bytes being read
- `buffer` — pointer to buffer in which to return the read data.

### `dwt_read32bitoffsetreg`

```c
uint32_t dwt_read32bitoffsetreg(uint32_t regFileID, uint16_t regOffset);
```

this function is used to read 32-bit value from the DW3000 device registers

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed

### `dwt_write32bitoffsetreg`

```c
void dwt_write32bitoffsetreg(uint32_t regFileID, uint16_t regOffset, uint32_t regval);
```

this function is used to write 32-bit value to the DW3000 device registers

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed
- `regval` — the value to write

### `dwt_read16bitoffsetreg`

```c
uint16_t dwt_read16bitoffsetreg(uint32_t regFileID, uint16_t regOffset);
```

this function is used to read 16-bit value from the DW3000 device registers

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed

### `dwt_write16bitoffsetreg`

```c
void dwt_write16bitoffsetreg(uint32_t regFileID, uint16_t regOffset, uint16_t regval);
```

this function is used to write 16-bit value to the DW3000 device registers

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed
- `regval` — the value to write

### `dwt_read8bitoffsetreg`

```c
uint8_t dwt_read8bitoffsetreg(uint32_t regFileID, uint16_t regOffset);
```

this function is used to read an 8-bit value from the DW3000 device registers

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed

### `dwt_write8bitoffsetreg`

```c
void dwt_write8bitoffsetreg(uint32_t regFileID, uint16_t regOffset, uint8_t regval);
```

this function is used to write an 8-bit value to the DW3000 device registers

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed
- `regval` — the value to write

### `dwt_modify32bitoffsetreg`

```c
void dwt_modify32bitoffsetreg(const uint32_t regFileID, const uint16_t regOffset, const uint32_t _and, const uint32_t _or);
```

this function can be used to modify a 32-bit register of DW3000         Used to optimize SPI transaction when only clear or set of know         bits in the register is requierd

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed
- `_and` — the 32-bit value to logically AND register
- `_or` — the 32-bit value to logically OR register after AND operation

### `dwt_modify8bitoffsetreg`

```c
void dwt_modify8bitoffsetreg(const uint32_t regFileID, const uint16_t regOffset, const uint8_t _and, const uint8_t _or);
```

this function can be used to modify a 16-bit register of DW3000         Used to optimize SPI transaction when only clear or set of know         bits in the register is requierd this function can be used to modify a 8-bit register of DW3000         Used to optimize SPI transaction when only clear or set of know         bits in the register is requierd

**Parameters:**

- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed
- `_and` — the 16-bit value to logically AND register
- `_or` — the 16-bit value to logically OR register after AND operation
- `regFileID` — ID of register file or buffer being accessed
- `regOffset` — the index into register file or buffer being accessed
- `_and` — the 8-bit value to logically AND register
- `_or` — the 8-bit value to logically OR register after AND operation

### `dwt_set_keyreg_128`

```c
void dwt_set_keyreg_128(const dwt_aes_key_t *key);
```

This function provides the API for the configuration of the AES key before first usage.

**Parameters:**

- `key` — pointer to the key which will be programmed to the Key register
  - Note, key register supports only 128-bit keys.

### `dwt_configure_aes`

```c
void dwt_configure_aes(const dwt_aes_config_t *pCfg);
```

This function provides the API for the configuration of the AES block before its first usage.

**Parameters:**

- `pCfg` — pointer to the configuration structure, which contains the AES configuration data.

### `dwt_mic_size_from_bytes`

```c
dwt_mic_size_e dwt_mic_size_from_bytes(uint8_t mic_size_in_bytes);
```

This Gets mic size in bytes and convert it to value to write in AES_CFG

**Parameters:**

- `mic_size_in_bytes` — mic size in bytes.
  - @Return dwt_mic_size_e - reg value number

### `dwt_do_aes`

```c
int8_t dwt_do_aes(dwt_aes_job_t *job, dwt_aes_core_type_e core_type);
```

This function provides the API for the job of encript/decript the data block

**Parameters:**

- `job` — pointer to AES job, contains data info and encryption info.
- `core_type` — Core type

**Returns:** AES_STS_ID status bits

### `wakeup_device_with_io`

```c
extern void wakeup_device_with_io(void);
```

*No description in source.*

### `dwt_wakeup_ic`

```c
void dwt_wakeup_ic(void);
```

This function wakeup device by an IO pin

**Parameters:**

- `None`

### `writetospiwithcrc`

```c
extern int writetospiwithcrc(uint16_t headerLength, const uint8_t *headerBuffer, uint16_t bodylength, const uint8_t *bodyBuffer, uint8_t crc8);
```

> ⚠ Declared in the header, but the library has no implementation. Calling it fails to link.

NB: In porting this to a particular microprocessor, the implementer needs to define the two low level abstract functions to write to and read from the SPI the definitions should be in deca_spi.c file. Low level abstract function to write to the SPI, this should be used when DW3000 SPI CRC mode is used Takes two separate byte buffers for write header and write data returns 0 for success, or -1 for error

**Parameters:**

- `headerLength` — number of bytes header being written
- `headerBuffer` — pointer to buffer containing the 'headerLength' bytes of header to be written
- `bodylength` — number of bytes data being written
- `bodyBuffer` — pointer to buffer containing the 'bodylength' bytes od data to be written
- `crc8` — 8-bit crc, calculated on the header and data bytes

### `writetospi`

```c
extern int writetospi(uint16_t headerLength, uint8_t *headerBuffer, uint16_t bodylength, uint8_t *bodyBuffer);
```

NB: In porting this to a particular microprocessor, the implementer needs to define the two low level abstract functions to write to and read from the SPI the definitions should be in deca_spi.c file. Low level abstract function to write to the SPI Takes two separate byte buffers for write header and write data returns 0 for success, or -1 for error

**Parameters:**

- `headerLength` — number of bytes header being written
- `headerBuffer` — pointer to buffer containing the 'headerLength' bytes of header to be written
- `bodylength` — number of bytes data being written
- `bodyBuffer` — pointer to buffer containing the 'bodylength' bytes od data to be written

### `readfromspi`

```c
extern int readfromspi(uint16_t headerLength, uint8_t *headerBuffer, uint16_t readlength, uint8_t *readBuffer);
```

NB: In porting this to a particular microprocessor, the implementer needs to define the two low level abstract functions to write to and read from the SPI the definitions should be in deca_spi.c file. Low level abstract function to write to the SPI Takes two separate byte buffers for write header and write data returns 0 for success, or -1 for error

**Parameters:**

- `headerLength` — number of bytes header to write
- `headerBuffer` — pointer to buffer containing the 'headerLength' bytes of header to write
- `readlength` — number of bytes data being read
- `readBuffer` — pointer to buffer containing to return the data (NB: size required = headerLength + readlength)

### `decamutexon`

```c
decaIrqStatus_t decamutexon(void);
```

This function should disable interrupts. This is called at the start of a critical section It returns the IRQ state before disable, this value is used to re-enable in decamutexoff call

### `decamutexoff`

```c
void decamutexoff(decaIrqStatus_t s);
```

This is called at the end of a critical section

**Parameters:**

- `s` — the state of the DW3000 interrupt as returned by decamutexon

### `deca_sleep`

```c
void deca_sleep(uint8_t time_ms);
```

Wait for a given amount of time. NB: The body of this function is defined in deca_sleep.c and is platform specific

**Parameters:**

- `time_ms` — time to wait in milliseconds

### `deca_usleep`

```c
void deca_usleep(uint8_t time_us);
```

Wait for a given amount of time. NB: The body of this function is defined in deca_sleep.c and is platform specific

**Parameters:**

- `time_us` — time to wait in microseconds

### `dwt_check_dev_id`

```c
int dwt_check_dev_id(void);
```

this reads the device ID and checks if it is the right one

### `dwt_run_pgfcal`

```c
int dwt_run_pgfcal(void);
```

This function runs the PGF calibration. This is needed prior to reception. Note: If the RX calibration routine fails the device receiver performance will be severely affected, the application should reset and try again

**Parameters:**

- `ldoen` — if set to 1 the function will enable LDOs prior to calibration and disable afterwards.

**Returns:** result of PGF calibration (DWT_ERROR/-1 = error)

### `dwt_pgf_cal`

```c
int dwt_pgf_cal(uint8_t ldoen);
```

This function runs the PGF calibration. This is needed prior to reception.

**Parameters:**

- `ldoen` — if set to 1 the function will enable LDOs prior to calibration and disable afterwards.

**Returns:** result of PGF calibration (0 = error)

### `dwt_configure_le_address`

```c
void dwt_configure_le_address(uint16_t addr, uint8_t leIndex);
```

This function is used to write a 16 bit address to a desired Low-Energy device (LE) address. For frame pending to function when the correct bits are set in the frame filtering configuration via the dwt_configureframefilter. See dwt_configureframefilter for more details.

**Parameters:**

- `addr` — the address value to be written to the selected LE register
- `leIndex` — Low-Energy device (LE) address to write to
  - no return value

### `dwt_configuresfdtype`

```c
void dwt_configuresfdtype(uint8_t sfdType);
```

This function configures SFD type only: e.g. IEEE 4a - 8, DW-8, DW-16, or IEEE 4z -8 (binary) The dwt_configure should be called prior to this to configure other parameters

**Parameters:**

- `sfdType` — e.g. DWT_SFD_IEEE_4A, DWT_SFD_DW_8, DWT_SFD_DW_16, DWT_SFD_IEEE_4Z

**Returns:** none


## Shared helper functions

Header: `dw3000_shared_functions.h`

| Function | Description | Used |
|---|---|:---:|
| [`check_for_status_errors`](#check_for_status_errors) | This function is used to get a value to increase the delay timer by dependent on the current TX preamble length set. |  |
| [`get_rx_delay_time_txpreamble`](#get_rx_delay_time_txpreamble) | This function is used to get a value to increase the delay timer by dependent on the current TX preamble length set. |  |
| [`get_rx_delay_time_data_rate`](#get_rx_delay_time_data_rate) | This function is used to get a value to increase the delay timer by dependent on the current data rate set. |  |
| [`set_delayed_rx_time`](#set_delayed_rx_time) | This function is used to set the delayed RX time before running dwt_rxenable() |  |
| [`set_resp_rx_timeout`](#set_resp_rx_timeout) | This function is used to set the RX timeout value |  |
| [`resync_sts`](#resync_sts) | Resync the current device's STS value the given value |  |
| [`resp_msg_get_ts`](#resp_msg_get_ts) | Read a given timestamp value from the response message. In the timestamp fields of the response message, the        least significant byte is at the lower address. | ✅ |
| [`get_tx_timestamp_u64`](#get_tx_timestamp_u64) | *(no description in source)* |  |
| [`get_rx_timestamp_u64`](#get_rx_timestamp_u64) | *(no description in source)* | ✅ |
| [`final_msg_get_ts`](#final_msg_get_ts) | *(no description in source)* |  |
| [`final_msg_set_ts`](#final_msg_set_ts) | *(no description in source)* |  |
| [`resp_msg_set_ts`](#resp_msg_set_ts) | *(no description in source)* | ✅ |

### `check_for_status_errors`

```c
void check_for_status_errors(uint32_t reg, uint32_t * errors);
```

This function is used to get a value to increase the delay timer by dependent on the current TX preamble length set.

**Parameters:**

- `reg` — uint32_t value representing the current status register value.
- `errors` — pointer to a uint32_t buffer that contains the sum of different errors logged during program operation.

**Returns:** none

### `get_rx_delay_time_txpreamble`

```c
uint32_t get_rx_delay_time_txpreamble(void);
```

This function is used to get a value to increase the delay timer by dependent on the current TX preamble length set.

**Parameters:**

- `None`

**Returns:** delay_time - a uint32_t value indicating the required increase needed to delay the time by.

### `get_rx_delay_time_data_rate`

```c
uint32_t get_rx_delay_time_data_rate(void);
```

This function is used to get a value to increase the delay timer by dependent on the current data rate set.

**Parameters:**

- `None`

**Returns:** delay_time - a uint32_t value indicating the required increase needed to delay the time by.

### `set_delayed_rx_time`

```c
void set_delayed_rx_time(uint32_t delay, dwt_config_t *config_options);
```

This function is used to set the delayed RX time before running dwt_rxenable()

**Parameters:**

- `delay` — This is a defined delay value (usually POLL_TX_TO_RESP_RX_DLY_UUS)
- `config_options` — pointer to dwt_config_t configuration structure that is in use at the time this function
  - is called.

**Returns:** None

### `set_resp_rx_timeout`

```c
void set_resp_rx_timeout(uint32_t delay, dwt_config_t *config_options);
```

This function is used to set the RX timeout value

**Parameters:**

- `delay` — This is a defined delay value (usually RESP_RX_TIMEOUT_UUS)
- `config_options` — pointer to dwt_config_t configuration structure that is in use at the time this function
  - is called.

**Returns:** None

### `resync_sts`

```c
void resync_sts(uint32_t newCount);
```

Resync the current device's STS value the given value

**Parameters:**

- `newCount` — The 32 bit value to set the STS to.

**Returns:** None

### `resp_msg_get_ts`

```c
void resp_msg_get_ts(uint8_t *ts_field, uint32_t *ts);
```

✅ Used by this project.

Read a given timestamp value from the response message. In the timestamp fields of the response message, the        least significant byte is at the lower address.

**Parameters:**

- `ts_field` pointer on the first byte of the timestamp field to get
  - ts timestamp value

**Returns:** none

### `get_tx_timestamp_u64`

```c
uint64_t get_tx_timestamp_u64(void);
```

*No description in source.*

### `get_rx_timestamp_u64`

```c
uint64_t get_rx_timestamp_u64(void);
```

✅ Used by this project.

*No description in source.*

### `final_msg_get_ts`

```c
void final_msg_get_ts(const uint8_t *ts_field, uint32_t *ts);
```

*No description in source.*

### `final_msg_set_ts`

```c
void final_msg_set_ts(uint8_t *ts_field, uint64_t ts);
```

*No description in source.*

### `resp_msg_set_ts`

```c
void resp_msg_set_ts(uint8_t *ts_field, const uint64_t ts);
```

✅ Used by this project.

*No description in source.*


## Arduino port: SPI, reset, IRQ

Header: `dw3000_port.h`

| Function | Description | Used |
|---|---|:---:|
| [`readBytes`](#readbytes) | *(no description in source)* |  |
| [`readSystemEventStatusRegister`](#readsystemeventstatusregister) | *(no description in source)* |  |
| [`readSystemConfigurationRegister`](#readsystemconfigurationregister) | *(no description in source)* |  |
| [`writeSystemConfigurationRegister`](#writesystemconfigurationregister) | *(no description in source)* |  |
| [`readNetworkIdAndDeviceAddress`](#readnetworkidanddeviceaddress) | *(no description in source)* |  |
| [`writeNetworkIdAndDeviceAddress`](#writenetworkidanddeviceaddress) | *(no description in source)* |  |
| [`readSystemEventMaskRegister`](#readsystemeventmaskregister) | *(no description in source)* |  |
| [`writeSystemEventMaskRegister`](#writesystemeventmaskregister) | *(no description in source)* |  |
| [`readChannelControlRegister`](#readchannelcontrolregister) | *(no description in source)* |  |
| [`writeChannelControlRegister`](#writechannelcontrolregister) | *(no description in source)* |  |
| [`readTransmitFrameControlRegister`](#readtransmitframecontrolregister) | *(no description in source)* |  |
| [`writeTransmitFrameControlRegister`](#writetransmitframecontrolregister) | *(no description in source)* |  |
| [`setDoubleBuffering`](#setdoublebuffering) | *(no description in source)* |  |
| [`setBit`](#setbit) | *(no description in source)* |  |
| [`getBit`](#getbit) | *(no description in source)* |  |
| [`writeValueToBytes`](#writevaluetobytes) | *(no description in source)* |  |
| [`writeBytes`](#writebytes) | *(no description in source)* |  |
| [`writeByte`](#writebyte) | *(no description in source)* |  |
| [`reset`](#reset) | *(no description in source)* |  |
| [`softReset`](#softreset) | *(no description in source)* |  |
| [`idle`](#idle) | *(no description in source)* |  |
| [`spiBegin`](#spibegin) | *(no description in source)* | ✅ |
| [`spiSelect`](#spiselect) | *(no description in source)* | ✅ |
| [`enableClock`](#enableclock) | *(no description in source)* |  |
| [`Sleep`](#sleep) | *(no description in source)* |  |
| [`enableDebounceClock`](#enabledebounceclock) | *(no description in source)* |  |
| [`port_set_dw_ic_spi_fastrate`](#port_set_dw_ic_spi_fastrate) | *(no description in source)* |  |
| [`port_GetEXT_IRQStatus`](#port_getext_irqstatus) | *(no description in source)* |  |
| [`port_CheckEXT_IRQ`](#port_checkext_irq) | *(no description in source)* |  |
| [`port_DisableEXT_IRQ`](#port_disableext_irq) | *(no description in source)* |  |
| [`port_EnableEXT_IRQ`](#port_enableext_irq) | *(no description in source)* |  |
| [`port_set_dwic_isr`](#port_set_dwic_isr) | This function is used to install the handling function for DW1000 IRQ. |  |
| [`sleepms`](#sleepms) | *(no description in source)* |  |
| [`sleepus`](#sleepus) | *(no description in source)* |  |
| [`open_spi`](#open_spi) | *(no description in source)* |  |
| [`close_spi`](#close_spi) | *(no description in source)* |  |
| [`port_set_dw_ic_spi_slowrate`](#port_set_dw_ic_spi_slowrate) | *(no description in source)* |  |
| [`reset_DWIC`](#reset_dwic) | *(no description in source)* |  |
| [`spi_tranceiver`](#spi_tranceiver) | *(no description in source)* |  |

### `readBytes`

```c
void readBytes(byte cmd, uint16_t offset, byte data[], uint16_t n);
```

*No description in source.*

### `readSystemEventStatusRegister`

```c
void readSystemEventStatusRegister();
```

*No description in source.*

### `readSystemConfigurationRegister`

```c
void readSystemConfigurationRegister();
```

*No description in source.*

### `writeSystemConfigurationRegister`

```c
void writeSystemConfigurationRegister();
```

*No description in source.*

### `readNetworkIdAndDeviceAddress`

```c
void readNetworkIdAndDeviceAddress();
```

*No description in source.*

### `writeNetworkIdAndDeviceAddress`

```c
void writeNetworkIdAndDeviceAddress();
```

*No description in source.*

### `readSystemEventMaskRegister`

```c
void readSystemEventMaskRegister();
```

*No description in source.*

### `writeSystemEventMaskRegister`

```c
void writeSystemEventMaskRegister();
```

*No description in source.*

### `readChannelControlRegister`

```c
void readChannelControlRegister();
```

*No description in source.*

### `writeChannelControlRegister`

```c
void writeChannelControlRegister();
```

*No description in source.*

### `readTransmitFrameControlRegister`

```c
void readTransmitFrameControlRegister();
```

*No description in source.*

### `writeTransmitFrameControlRegister`

```c
void writeTransmitFrameControlRegister();
```

*No description in source.*

### `setDoubleBuffering`

```c
void setDoubleBuffering(boolean val);
```

*No description in source.*

### `setBit`

```c
void setBit(byte data[], uint16_t n, uint16_t bit, boolean val);
```

*No description in source.*

### `getBit`

```c
boolean getBit(byte data[], uint16_t n, uint16_t bit);
```

*No description in source.*

### `writeValueToBytes`

```c
void writeValueToBytes(byte data[], int32_t val, uint16_t n);
```

*No description in source.*

### `writeBytes`

```c
void writeBytes(byte cmd, uint16_t offset, byte data[], uint16_t data_size);
```

*No description in source.*

### `writeByte`

```c
void writeByte(byte cmd, uint16_t offset, byte data);
```

*No description in source.*

### `reset`

```c
void reset();
```

*No description in source.*

### `softReset`

```c
void softReset();
```

*No description in source.*

### `idle`

```c
void idle();
```

*No description in source.*

### `spiBegin`

```c
void spiBegin(uint8_t irq, uint8_t rst);
```

✅ Used by this project.

*No description in source.*

### `spiSelect`

```c
void spiSelect(uint8_t ss);
```

✅ Used by this project.

*No description in source.*

### `enableClock`

```c
void enableClock(byte clock);
```

*No description in source.*

### `Sleep`

```c
void Sleep(uint32_t d);
```

*No description in source.*

### `enableDebounceClock`

```c
void enableDebounceClock();
```

*No description in source.*

### `port_set_dw_ic_spi_fastrate`

```c
void port_set_dw_ic_spi_fastrate(uint8_t irq = DEFAULT_IRQ, uint8_t rst = DEFAULT_RST, uint8_t ss = DEFAULT_SS);
```

*No description in source.*

### `port_GetEXT_IRQStatus`

```c
uint32_t port_GetEXT_IRQStatus(void);
```

*No description in source.*

### `port_CheckEXT_IRQ`

```c
uint32_t port_CheckEXT_IRQ(void);
```

*No description in source.*

### `port_DisableEXT_IRQ`

```c
void port_DisableEXT_IRQ(void);
```

*No description in source.*

### `port_EnableEXT_IRQ`

```c
void port_EnableEXT_IRQ(void);
```

*No description in source.*

### `port_set_dwic_isr`

```c
void port_set_dwic_isr(port_dwic_isr_t isr);
```

This function is used to install the handling function for DW1000 IRQ.

**Parameters:**

- `deca_isr` function pointer to DW1000 interrupt handler to install

**Returns:** none

### `sleepms`

```c
void sleepms(uint32_t x);
```

*No description in source.*

### `sleepus`

```c
int sleepus(uint32_t x);
```

*No description in source.*

### `open_spi`

```c
void open_spi(void);
```

*No description in source.*

### `close_spi`

```c
void close_spi(void);
```

*No description in source.*

### `port_set_dw_ic_spi_slowrate`

```c
void port_set_dw_ic_spi_slowrate(void);
```

*No description in source.*

### `reset_DWIC`

```c
void reset_DWIC(void);
```

*No description in source.*

### `spi_tranceiver`

```c
int spi_tranceiver (uint8_t *data);
```

*No description in source.*


## Serial output helpers

Header: `dw3000_uart.h`

| Function | Description | Used |
|---|---|:---:|
| [`UART_init`](#uart_init) | *(no description in source)* | ✅ |
| [`UART_putc`](#uart_putc) | *(no description in source)* |  |
| [`UART_puts`](#uart_puts) | *(no description in source)* |  |
| [`test_run_info`](#test_run_info) | *(no description in source)* | ✅ |

### `UART_init`

```c
void UART_init(void);
```

✅ Used by this project.

*No description in source.*

### `UART_putc`

```c
void UART_putc(char data);
```

*No description in source.*

### `UART_puts`

```c
void UART_puts(char* s);
```

*No description in source.*

### `test_run_info`

```c
void test_run_info(unsigned char * s);
```

✅ Used by this project.

*No description in source.*


## IEEE 802.15.4 MAC helpers

Header: `dw3000_mac_802_15_4.h`

| Function | Description | Used |
|---|---|:---:|
| [`mac_frame_init_mac_frame_ctrl`](#mac_frame_init_mac_frame_ctrl) | *(no description in source)* |  |
| [`mac_frame_set_pan_ids_and_addresses_802_15_4`](#mac_frame_set_pan_ids_and_addresses_802_15_4) | *(no description in source)* |  |
| [`mac_frame_update_sequence_number`](#mac_frame_update_sequence_number) | *(no description in source)* |  |
| [`mac_frame_update_aux_frame_cnt`](#mac_frame_update_aux_frame_cnt) | *(no description in source)* |  |
| [`mac_frame_set_aux_key_identifier`](#mac_frame_set_aux_key_identifier) | ⚠ *not implemented.* *(no description in source)* |  |
| [`mac_frame_get_aux_key_identifier`](#mac_frame_get_aux_key_identifier) | ⚠ *not implemented.* *(no description in source)* |  |
| [`mac_frame_get_aux_frame_cnt`](#mac_frame_get_aux_frame_cnt) | *(no description in source)* |  |
| [`mac_frame_get_nonce`](#mac_frame_get_nonce) | *(no description in source)* |  |
| [`mac_frame_set_aux_security_control`](#mac_frame_set_aux_security_control) | ⚠ *not implemented.* *(no description in source)* |  |
| [`mac_frame_get_aux_mic_size`](#mac_frame_get_aux_mic_size) | *(no description in source)* |  |
| [`rx_aes_802_15_4`](#rx_aes_802_15_4) | *(no description in source)* |  |
| [`get_security_state`](#get_security_state) | *(no description in source)* |  |
| [`get_src_and_dst_frame_addr`](#get_src_and_dst_frame_addr) | *(no description in source)* |  |

### `mac_frame_init_mac_frame_ctrl`

```c
void mac_frame_init_mac_frame_ctrl(mac_frame_802_15_4_format_t *mac_frame_ptr);
```

*No description in source.*

### `mac_frame_set_pan_ids_and_addresses_802_15_4`

```c
void mac_frame_set_pan_ids_and_addresses_802_15_4(mac_frame_802_15_4_format_t *mac_frame_ptr,uint16_t dest_pan_id,uint64_t dest_addr/*,uint16_t src_pan_id*/,uint64_t src_addr);
```

*No description in source.*

### `mac_frame_update_sequence_number`

```c
void mac_frame_update_sequence_number(mac_frame_802_15_4_format_t *mac_frame_ptr,uint8_t seq_num);
```

*No description in source.*

### `mac_frame_update_aux_frame_cnt`

```c
void mac_frame_update_aux_frame_cnt(mac_frame_802_15_4_format_t *mac_frame_ptr,uint32_t frame_cnt);
```

*No description in source.*

### `mac_frame_set_aux_key_identifier`

```c
void mac_frame_set_aux_key_identifier(mac_frame_802_15_4_format_t *mac_frame_ptr,uint8_t key_index);
```

> ⚠ Declared in the header, but the library has no implementation. Calling it fails to link.

*No description in source.*

### `mac_frame_get_aux_key_identifier`

```c
uint8_t mac_frame_get_aux_key_identifier(mac_frame_802_15_4_format_t *mac_frame_ptr);
```

> ⚠ Declared in the header, but the library has no implementation. Calling it fails to link.

*No description in source.*

### `mac_frame_get_aux_frame_cnt`

```c
uint32_t mac_frame_get_aux_frame_cnt(mac_frame_802_15_4_format_t *mac_frame_ptr);
```

*No description in source.*

### `mac_frame_get_nonce`

```c
void mac_frame_get_nonce(mac_frame_802_15_4_format_t *mac_frame_ptr, uint8_t* aes_iv);
```

*No description in source.*

### `mac_frame_set_aux_security_control`

```c
void mac_frame_set_aux_security_control(mac_frame_802_15_4_format_t *mac_frame_ptr);
```

> ⚠ Declared in the header, but the library has no implementation. Calling it fails to link.

*No description in source.*

### `mac_frame_get_aux_mic_size`

```c
uint8_t mac_frame_get_aux_mic_size(mac_frame_802_15_4_format_t *mac_frame_ptr);
```

*No description in source.*

### `rx_aes_802_15_4`

```c
aes_results_e rx_aes_802_15_4(mac_frame_802_15_4_format_t *mac_frame_ptr,uint16_t frame_length,dwt_aes_job_t *aes_job,uint16_t max_payload, dwt_aes_key_t *aes_key_ptr,uint64_t exp_src_addr,uint64_t exp_dst_addr,dwt_aes_config_t *aes_config);
```

*No description in source.*

### `get_security_state`

```c
security_state_e get_security_state(mac_frame_802_15_4_format_t *mac_frame_ptr);
```

*No description in source.*

### `get_src_and_dst_frame_addr`

```c
void get_src_and_dst_frame_addr(mac_frame_802_15_4_format_t *mac_frame_ptr,uint64_t *src, uint64_t *dst);
```

*No description in source.*


## Register access macros

Function-like macros in `dw3000_device_api.h`. They expand to the `dwt_*offsetreg` functions above.

| Macro | Expands to | Used |
|---|---|:---:|
| <a id="dwt_write32bitreg"></a>`dwt_write32bitreg(addr,value)` | `dwt_write32bitoffsetreg(addr,0,value)` | ✅ |
| <a id="dwt_read32bitreg"></a>`dwt_read32bitreg(addr)` | `dwt_read32bitoffsetreg(addr,0)` | ✅ |
| <a id="dwt_writefastcmd"></a>`dwt_writefastCMD(cmd)` | `dwt_writetodevice(cmd,0,0,0)` |  |
| <a id="dwt_or8bitoffsetreg"></a>`dwt_or8bitoffsetreg(addr, offset, or_val)` | `dwt_modify8bitoffsetreg(addr, offset, -1, or_val)` |  |
| <a id="dwt_and8bitoffsetreg"></a>`dwt_and8bitoffsetreg(addr, offset, and_val)` | `dwt_modify8bitoffsetreg(addr, offset, and_val, 0)` |  |
| <a id="dwt_and_or8bitoffsetreg"></a>`dwt_and_or8bitoffsetreg(addr,offset, and_val, or_val)` | `dwt_modify8bitoffsetreg(addr,offset,and_val,or_val)` |  |
| <a id="dwt_set_bit_num_8bit_reg"></a>`dwt_set_bit_num_8bit_reg(addr,bit_num)` | `dwt_modify8bitoffsetreg(addr,0,-1,DWT_BIT_MASK(bit_num))` |  |
| <a id="dwt_clr_bit_num_8bit_reg"></a>`dwt_clr_bit_num_8bit_reg(addr,bit_num)` | `dwt_modify8bitoffsetreg(addr,0,~DWT_BIT_MASK(bit_num),0)` |  |
| <a id="dwt_or16bitoffsetreg"></a>`dwt_or16bitoffsetreg(addr, offset, or_val)` | `dwt_modify16bitoffsetreg(addr, offset, -1, or_val)` |  |
| <a id="dwt_and16bitoffsetreg"></a>`dwt_and16bitoffsetreg(addr, offset, and_val)` | `dwt_modify16bitoffsetreg(addr, offset, and_val, 0)` |  |
| <a id="dwt_and_or16bitoffsetreg"></a>`dwt_and_or16bitoffsetreg(addr,offset, and_val, or_val)` | `dwt_modify16bitoffsetreg(addr,offset,and_val,or_val)` |  |
| <a id="dwt_set_bit_num_16bit_reg"></a>`dwt_set_bit_num_16bit_reg(addr,bit_num)` | `dwt_modify16bitoffsetreg(addr,0,-1,DWT_BIT_MASK(bit_num))` |  |
| <a id="dwt_clr_bit_num_16bit_reg"></a>`dwt_clr_bit_num_16bit_reg(addr,bit_num)` | `dwt_modify16bitoffsetreg(addr,0,~DWT_BIT_MASK(bit_num),0)` |  |
| <a id="dwt_or32bitoffsetreg"></a>`dwt_or32bitoffsetreg(addr, offset, or_val)` | `dwt_modify32bitoffsetreg(addr, offset, -1, or_val)` |  |
| <a id="dwt_and32bitoffsetreg"></a>`dwt_and32bitoffsetreg(addr, offset, and_val)` | `dwt_modify32bitoffsetreg(addr, offset, and_val, 0)` |  |
| <a id="dwt_and_or32bitoffsetreg"></a>`dwt_and_or32bitoffsetreg(addr,offset, and_val, or_val)` | `dwt_modify32bitoffsetreg(addr,offset,and_val,or_val)` |  |
| <a id="dwt_set_bit_num_32bit_reg"></a>`dwt_set_bit_num_32bit_reg(addr,bit_num)` | `dwt_modify32bitoffsetreg(addr,0,-1,DWT_BIT_MASK(bit_num))` |  |
| <a id="dwt_clr_bit_num_32bit_reg"></a>`dwt_clr_bit_num_32bit_reg(addr,bit_num)` | `dwt_modify32bitoffsetreg(addr,0,~DWT_BIT_MASK(bit_num),0)` |  |

## Used by this project

Library functions and macros that `src/` calls, in the order a ranging node uses them:

- [`UART_init`](#uart_init)
- [`spiBegin`](#spibegin)
- [`spiSelect`](#spiselect)
- [`dwt_softreset`](#dwt_softreset)
- [`dwt_checkidlerc`](#dwt_checkidlerc)
- [`dwt_initialise`](#dwt_initialise)
- [`dwt_setleds`](#dwt_setleds)
- [`dwt_configure`](#dwt_configure)
- [`dwt_configuretxrf`](#dwt_configuretxrf)
- [`dwt_setrxantennadelay`](#dwt_setrxantennadelay)
- [`dwt_settxantennadelay`](#dwt_settxantennadelay)
- [`dwt_setlnapamode`](#dwt_setlnapamode)
- [`dwt_setrxtimeout`](#dwt_setrxtimeout)
- [`dwt_rxenable`](#dwt_rxenable)
- [`dwt_read32bitreg`](#dwt_read32bitreg)
- [`dwt_write32bitreg`](#dwt_write32bitreg)
- [`dwt_readrxdata`](#dwt_readrxdata)
- [`dwt_writetxdata`](#dwt_writetxdata)
- [`dwt_writetxfctrl`](#dwt_writetxfctrl)
- [`dwt_starttx`](#dwt_starttx)
- [`dwt_setdelayedtrxtime`](#dwt_setdelayedtrxtime)
- [`dwt_setrxaftertxdelay`](#dwt_setrxaftertxdelay)
- [`dwt_readtxtimestamplo32`](#dwt_readtxtimestamplo32)
- [`dwt_readrxtimestamplo32`](#dwt_readrxtimestamplo32)
- [`dwt_readclockoffset`](#dwt_readclockoffset)
- [`get_rx_timestamp_u64`](#get_rx_timestamp_u64)
- [`resp_msg_set_ts`](#resp_msg_set_ts)
- [`resp_msg_get_ts`](#resp_msg_get_ts)
- [`test_run_info`](#test_run_info)
