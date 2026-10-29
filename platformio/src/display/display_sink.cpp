// OLED output: a header line plus one row per anchor with distance (m) and
// age of the last good reading, for tag DISPLAY_TAG_ID only. Used by the display node (results arrive
// over ESP-NOW) and by any DW3000 board built with -DHAS_DISPLAY.
#ifdef HAS_DISPLAY

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "ranging_result.h"

#define OLED_WIDTH  128
#define OLED_HEIGHT 64

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
static bool display_ok = false;

static char header[24] = "waiting...";
static uint8_t num_anchors = UWB_NUM_ANCHORS; // until the first result says otherwise
static int16_t last_cm[UWB_MAX_ANCHORS];
static uint32_t last_ok_ms[UWB_MAX_ANCHORS];
static bool ever_ok[UWB_MAX_ANCHORS];
static uint32_t last_draw_ms = 0;
static bool pos_valid = false;
static float pos_x_m;
static float pos_y_m;
static uint32_t pos_ms;

static void display_sink(const RangingResult &r)
{
    if (r.tag_id != DISPLAY_TAG_ID)
    {
        return;
    }

    num_anchors = r.num_anchors;

    for (int i = 0; i < r.num_anchors; i++)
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

static void draw(uint32_t now_ms)
{
    char dist[12];
    char age[8];
    // Up to 3 anchors fit with large digits; more get one text line each.
    bool big_rows = num_anchors <= 3;

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(header);
    display.drawFastHLine(0, 10, OLED_WIDTH, SSD1306_WHITE);

    for (int i = 0; i < num_anchors; i++)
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

        if (big_rows)
        {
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
        }
        else
        {
            display.setTextSize(1);
            display.setCursor(0, 13 + i * 8);
            display.printf("A%d %6s m  %s", i + 1, dist, age);
        }
    }

    if (!big_rows && num_anchors <= 4)
    {
        display.setCursor(0, 54);

        if (pos_valid && now_ms - pos_ms <= OLED_STALE_MS)
        {
            display.printf("X%6.2f  Y%6.2f m", pos_x_m, pos_y_m);
        }
        else
        {
            display.print("X   ---  Y   ---");
        }
    }

    display.display();
}

bool display_sink_init(void)
{
    Wire.begin(OLED_SDA, OLED_SCL);
    Wire.setClock(400000);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
    {
        Serial.println("# OLED init failed (check OLED_SDA/OLED_SCL/OLED_ADDR)");
        return false;
    }

    display_ok = true;
    result_sink_add(display_sink);
    draw(millis());
    return true;
}

void display_set_position(bool valid, float x_m, float y_m, uint32_t time_ms)
{
    // A failed solve keeps the last good fix; it shows "---" once stale.
    if (valid)
    {
        pos_valid = true;
        pos_x_m = x_m;
        pos_y_m = y_m;
        pos_ms = time_ms;
    }
}

void display_set_header(const char *text)
{
    snprintf(header, sizeof(header), "%s", text);
}

void display_tick(uint32_t now_ms, bool may_draw)
{
    if (!display_ok || !may_draw || now_ms - last_draw_ms < OLED_REFRESH_MS)
    {
        return;
    }

    last_draw_ms = now_ms;
    draw(now_ms);
}

#endif // HAS_DISPLAY
