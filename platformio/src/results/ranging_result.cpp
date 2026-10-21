#include "ranging_result.h"

static ResultSink sinks[RESULT_MAX_SINKS];
static int sink_count = 0;

bool result_sink_add(ResultSink sink)
{
    if (sink_count >= RESULT_MAX_SINKS)
    {
        return false;
    }

    sinks[sink_count++] = sink;
    return true;
}

void result_publish(const RangingResult &result)
{
    for (int i = 0; i < sink_count; i++)
    {
        sinks[i](result);
    }
}
