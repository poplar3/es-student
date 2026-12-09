#include "profiling/profiling.h"

#include "pico/stdlib.h"

typedef struct
{
    const char *name;
    uint32_t start_us;
    uint32_t count;
    uint32_t sum_us;
    uint32_t max_us;
} stopwatch_t;

static stopwatch_t stopwatches[PROFILING_MAX];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id >= PROFILING_MAX)
    {
        return;
    }
    stopwatches[id].name = name;
    stopwatches[id].start_us = 0;
    stopwatches[id].count = 0;
    stopwatches[id].sum_us = 0;
    stopwatches[id].max_us = 0;
}

void profiling_start(uint32_t id)
{
    if (id >= PROFILING_MAX)
    {
        return;
    }
    stopwatches[id].start_us = time_us_32();
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_MAX)
    {
        return;
    }

    uint32_t now_us = time_us_32();
    uint32_t elapsed_us = now_us - stopwatches[id].start_us;

    stopwatches[id].count++;
    stopwatches[id].sum_us += elapsed_us;
    if (elapsed_us > stopwatches[id].max_us)
    {
        stopwatches[id].max_us = elapsed_us;
    }
}

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_MAX || stopwatches[id].name == NULL)
    {
        return false;
    }

    result->name = stopwatches[id].name;
    result->count = stopwatches[id].count;
    result->mean_us = stopwatches[id].count > 0
        ? (double)stopwatches[id].sum_us / stopwatches[id].count
        : 0.0;
    result->max_us = stopwatches[id].max_us;
    return true;
}

void profiling_reset(void)
{
    for (uint32_t i = 0; i < PROFILING_MAX; i++)
    {
        stopwatches[i].count = 0;
        stopwatches[i].sum_us = 0;
        stopwatches[i].max_us = 0;
    }
}