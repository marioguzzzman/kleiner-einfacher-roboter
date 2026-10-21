// OLED output: one row per anchor with distance (m) and age of the last
// good reading. Only compiled into envs with -DHAS_DISPLAY.
#ifdef HAS_DISPLAY

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "ranging_result.h"

#define OLED_WIDTH  128
#define OLED_HEIGHT 64

// Up to 3 anchors fit with large digits; more fall back to one text line each.
#define BIG_ROWS (UWB_NUM_ANCHORS <= 3)

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
static bool display_ok = false;

static int16_t last_cm[UWB_NUM_ANCHORS];
static uint32_t last_ok_ms[UWB_NUM_ANCHORS];
static bool ever_ok[UWB_NUM_ANCHORS];
static uint8_t last_beacon = 0;
static uint32_t last_draw_ms = 0;

static void display_sink(const RangingResult &r)
{
    last_beacon = r.beacon_seq;

    for (int i = 0; i < UWB_NUM_ANCHORS; i++)
    {
        if (r.ok(i))
        {
            last_cm[i] = r.range_cm[i];
            last_ok_ms[i] = r.time_ms;
            ever_ok[i] = true;
        }
    }
}

static void format_age(char *buf, size_t len, uint32_t age_ms)
{
    if (age_ms < 10000)
    {
        snprintf(buf, len, "%u.%us", (unsigned)(age_ms / 1000), (unsigned)(age_ms % 1000 / 100));
    }
    else if (age_ms < 100000)
    {
        snprintf(buf, len, "%us", (unsigned)(age_ms / 1000));
    }
    else
    {
        snprintf(buf, len, "99+s");
    }
}

static void draw(uint32_t now_ms, bool synced)
{
    char dist[12];
    char age[8];

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);

    if (synced)
    {
        display.printf("TAG %d  beacon %u", TAG_ID, last_beacon);
    }
    else
    {
        display.printf("TAG %d  no beacon", TAG_ID);
    }

    display.drawFastHLine(0, 10, OLED_WIDTH, SSD1306_WHITE);

    for (int i = 0; i < UWB_NUM_ANCHORS; i++)
    {
        bool fresh = ever_ok[i] && (now_ms - last_ok_ms[i]) <= OLED_STALE_MS;

        if (fresh)
        {
            snprintf(dist, sizeof(dist), "%d.%02d", last_cm[i] / 100, last_cm[i] % 100);
        }
        else
        {
            snprintf(dist, sizeof(dist), "---");
        }

        if (ever_ok[i])
        {
            format_age(age, sizeof(age), now_ms - last_ok_ms[i]);
        }
        else
        {
            snprintf(age, sizeof(age), "--");
        }

#if BIG_ROWS
        int y = 14 + i * 17;
        display.setTextSize(1);
        display.setCursor(0, y + 4);
        display.printf("A%d", i + 1);
        display.setTextSize(2);
        display.setCursor(16, y);
        display.print(dist);
        display.setTextSize(1);
        display.setCursor(display.getCursorX() + 2, y + 7);
        display.print("m");
        display.setCursor(OLED_WIDTH - 6 * (int)strlen(age), y + 4);
        display.print(age);
#else
        display.setTextSize(1);
        display.setCursor(0, 13 + i * 8);
        display.printf("A%d %6s m  %s", i + 1, dist, age);
#endif
    }

    display.display();
}

void display_sink_init(void)
{
    Wire.begin(OLED_SDA, OLED_SCL);
    Wire.setClock(400000);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
    {
        Serial.println("# OLED init failed (check OLED_SDA/OLED_SCL/OLED_ADDR)");
        return;
    }

    display_ok = true;
    result_sink_add(display_sink);
    draw(millis(), false);
}

void display_tick(uint32_t now_ms, bool synced, uint32_t ms_to_slot)
{
    if (!display_ok || now_ms - last_draw_ms < OLED_REFRESH_MS)
    {
        return;
    }

    if (synced && ms_to_slot <= DISPLAY_SLOT_GUARD_MS)
    {
        return;
    }

    last_draw_ms = now_ms;
    draw(now_ms, synced);
}

#endif // HAS_DISPLAY
