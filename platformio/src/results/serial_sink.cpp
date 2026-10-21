// One JSON object per line per ranging cycle, e.g.
//   {"tag":1,"seq":12,"beacon":5,"t":84210,"ranges":[{"anchor":1,"m":2.34,"ok":true},{"anchor":2,"m":null,"ok":false}]}
// Status lines start with '#' so parsers can skip them.
#include <Arduino.h>

#include "ranging_result.h"

static void serial_sink(const RangingResult &r)
{
    Serial.printf("{\"tag\":%u,\"seq\":%u,\"beacon\":%u,\"t\":%lu,\"ranges\":[",
                  r.tag_id, r.sequence, r.beacon_seq, (unsigned long)r.time_ms);

    for (int i = 0; i < r.num_anchors; i++)
    {
        if (i > 0)
        {
            Serial.print(",");
        }

        if (r.ok(i))
        {
            Serial.printf("{\"anchor\":%d,\"m\":%.2f,\"ok\":true}", i + 1, r.range_cm[i] / 100.0f);
        }
        else
        {
            Serial.printf("{\"anchor\":%d,\"m\":null,\"ok\":false}", i + 1);
        }
    }

    Serial.println("]}");
}

void serial_sink_init(void)
{
    result_sink_add(serial_sink);
}
