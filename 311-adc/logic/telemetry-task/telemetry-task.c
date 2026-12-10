#include "telemetry-task/telemetry-task.h"
#include <stddef.h>

#include "platform/platform.h"
#include "systime/systime.h"

#define TELEMETRY_MIN_PERIOD_MS 10

static telemetry_state_t state;
static uint32_t period_ms;
static uint64_t last_time_us;
static telemetry_task_callback_t on_record_callback;

void telemetry_task_init(telemetry_task_callback_t on_record)
{
    state = TELEMETRY_STATE_IDLE;
    period_ms = 0;
    last_time_us = 0;
    on_record_callback = on_record;
}

bool telemetry_task_start(uint32_t new_period_ms)
{
    if (new_period_ms < TELEMETRY_MIN_PERIOD_MS)
    {
        return false;
    }

    period_ms = new_period_ms;
    // Первую запись делаем на ближайшей итерации:
    // сдвигаем метку на период назад, чтобы условие сработало сразу
    last_time_us = systime_us() - (uint64_t)period_ms * 1000;
    
    state = TELEMETRY_STATE_RUN;
    return true;
}

void telemetry_task_stop(void)
{
    state = TELEMETRY_STATE_IDLE;
}

telemetry_state_t telemetry_task_get_state(void)
{
    return state;
}

uint32_t telemetry_task_get_period_ms(void)
{
    return period_ms;
}

void telemetry_task_handle(void)
{
    if (state != TELEMETRY_STATE_RUN)
    {
        return;
    }

    if (systime_period_elapsed(&last_time_us, (uint64_t)period_ms * 1000))
    {
        if (on_record_callback != NULL)
        {
            telemetry_record_t record;
            record.time_us = systime_us();
            record.voltage_v = platform_voltage_read();
            record.temp_c = platform_temp_read();
            on_record_callback(&record);
        }
    }
}