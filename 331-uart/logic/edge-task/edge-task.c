#include "edge-task/edge-task.h"
#include "systime/systime.h"
#include <stddef.h>

#define EMPTY_V 0.05f
#define RISE_V 2.0f
#define FULL_V 3.2f
#define FALL_V 1.3f
#define TIMEOUT_US 2000000

typedef enum {
    EDGE_STATE_IDLE,
    EDGE_STATE_DISCHARGE,
    EDGE_STATE_RISE,
    EDGE_STATE_CHARGE,
    EDGE_STATE_FALL,
} edge_state_t;

static edge_state_t state = EDGE_STATE_IDLE;
static platform_line_mode_t active_mode;
static edge_task_callback_t active_callback;
static uint64_t phase_start_us;
static uint32_t rise_time_us;

static void enter(edge_state_t new_state, bool high)
{
    state = new_state;
    platform_line_set(active_mode, high);
    phase_start_us = systime_us();
}

static void finish(bool ok, uint32_t fall_us)
{
    edge_task_callback_t cb = active_callback;
    state = EDGE_STATE_IDLE;
    if (cb != NULL)
    {
        cb(active_mode, ok, rise_time_us, fall_us);
    }
}

bool edge_task_start(platform_line_mode_t mode, edge_task_callback_t on_done)
{
    if (state != EDGE_STATE_IDLE) return false;
    active_mode = mode;
    active_callback = on_done;
    rise_time_us = 0;
    enter(EDGE_STATE_DISCHARGE, false); // 0 на линии
    return true;
}

void edge_task_handle(void)
{
    if (state == EDGE_STATE_IDLE) return;

    uint64_t now = systime_us();
    if (now - phase_start_us > TIMEOUT_US)
    {
        finish(false, 0);
        return;
    }

    float v = platform_voltage_read();

    switch (state)
    {
    case EDGE_STATE_DISCHARGE:
        if (v < EMPTY_V) enter(EDGE_STATE_RISE, true);
        break;
    case EDGE_STATE_RISE:
        if (v > RISE_V)
        {
            rise_time_us = (uint32_t)(now - phase_start_us);
            enter(EDGE_STATE_CHARGE, true);
        }
        break;
    case EDGE_STATE_CHARGE:
        if (v > FULL_V) enter(EDGE_STATE_FALL, false);
        break;
    case EDGE_STATE_FALL:
        if (v < FALL_V)
        {
            uint32_t fall_us = (uint32_t)(now - phase_start_us);
            finish(true, fall_us);
        }
        break;
    default:
        break;
    }
}