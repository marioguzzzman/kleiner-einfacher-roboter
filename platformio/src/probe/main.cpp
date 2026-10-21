/*
  Hardware probe for unknown board variants (env: hw_probe).

  1. Scans likely I2C pin pairs for devices (e.g. the OLED at 0x3C).
  2. Tries likely SPI pin sets and CS pins, reading the DW3000 device ID
     register. A DW3000 answers 0xDECA03x2.
  Prints a summary every few seconds. Flash it to a board, read the serial
  output, then put the found pins into that board's env.
*/
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

struct SpiPins
{
    const char *name;
    int sck, miso, mosi;
};

static const SpiPins SPI_SETS[] = {
    {"VSPI 18/19/23", 18, 19, 23},
    {"HSPI 14/12/13", 14, 12, 13},
};

// Output-capable GPIOs that are not flash pins (6..11) or USB serial (1, 3).
static const int CS_CANDIDATES[] = {4, 5, 2, 13, 15, 16, 17, 21, 22, 25, 26, 27, 32, 33};

static const int I2C_PAIRS[][2] = {{4, 5}, {21, 22}, {22, 21}, {5, 4}, {32, 33}, {26, 25}};

static const int RST_PIN = 27; // upstream default; released (input) during the scan

static bool pin_in_set(int pin, const SpiPins &set)
{
    return pin == set.sck || pin == set.miso || pin == set.mosi;
}

static uint32_t read_dev_id(SPIClass &spi, int cs, uint32_t hz = 2000000, uint8_t mode = SPI_MODE0)
{
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    delayMicroseconds(10);

    spi.beginTransaction(SPISettings(hz, MSBFIRST, mode));
    digitalWrite(cs, LOW);
    spi.transfer(0x00); // read, register file 0x00 (DEV_ID), no sub-address
    uint32_t id = 0;
    for (int i = 0; i < 4; i++)
    {
        id |= (uint32_t)spi.transfer(0x00) << (8 * i);
    }
    digitalWrite(cs, HIGH);
    spi.endTransaction();

    pinMode(cs, INPUT);
    return id;
}

static void scan_i2c()
{
    Serial.println("# --- I2C scan ---");
    for (auto &pair : I2C_PAIRS)
    {
        Wire.begin(pair[0], pair[1], 100000);
        Serial.printf("# SDA=%d SCL=%d:", pair[0], pair[1]);
        int found = 0;
        for (uint8_t addr = 0x08; addr < 0x78; addr++)
        {
            Wire.beginTransmission(addr);
            if (Wire.endTransmission() == 0)
            {
                Serial.printf(" 0x%02X", addr);
                found++;
            }
        }
        Serial.println(found ? "" : " none");
        Wire.end();
        pinMode(pair[0], INPUT);
        pinMode(pair[1], INPUT);
    }
}

static void scan_spi()
{
    Serial.println("# --- DW3000 SPI scan (expect 0xDECA03x2) ---");
    for (auto &set : SPI_SETS)
    {
        SPIClass spi(VSPI);
        spi.begin(set.sck, set.miso, set.mosi, -1);
        for (int cs : CS_CANDIDATES)
        {
            if (pin_in_set(cs, set) || cs == RST_PIN)
            {
                continue;
            }
            uint32_t id = read_dev_id(spi, cs);
            bool hit = (id & 0xFFFF0000UL) == 0xDECA0000UL;
            if (hit)
            {
                Serial.printf("FOUND DW3000: %s CS=%d DEV_ID=0x%08lX\r\n", set.name, cs, (unsigned long)id);
            }
            else if (id != 0x00000000UL && id != 0xFFFFFFFFUL)
            {
                Serial.printf("# %s CS=%d -> 0x%08lX, retrying slower in all SPI modes:\r\n", set.name, cs, (unsigned long)id);
                const uint8_t modes[] = {SPI_MODE0, SPI_MODE1, SPI_MODE2, SPI_MODE3};
                for (int m = 0; m < 4; m++)
                {
                    uint32_t slow = read_dev_id(spi, cs, 500000, modes[m]);
                    const char *chip = slow == 0xDECA0130UL                     ? " = DW1000 (DWM1000)"
                                       : (slow & 0xFFFFFF0FUL) == 0xDECA0302UL ? " = DW3000"
                                                                                : "";
                    Serial.printf("#   500 kHz mode %d -> 0x%08lX%s\r\n", m, (unsigned long)slow, chip);
                }
            }
        }
        spi.end();
        pinMode(set.sck, INPUT);
        pinMode(set.mosi, INPUT);
    }
}

void setup()
{
    Serial.begin(115200);
    delay(500);
    pinMode(RST_PIN, INPUT); // let the DW3000 come out of reset
    delay(10);
}

void loop()
{
    Serial.println("# ===== hw_probe =====");
    scan_i2c();
    scan_spi();
    Serial.println("# ===== done =====");
    delay(5000);
}
