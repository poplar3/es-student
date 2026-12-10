#include "block-task/block-task.h"
#include "platform/platform.h"
#include <stddef.h>

static block_task_callback_t active_callback;
static uint32_t active_count;

bool block_task_start(uint32_t count, block_task_callback_t on_block)
{
    if (active_callback != NULL)
    {
        return false;
    }

    if (!platform_block_start(count))
    {
        return false;
    }

    active_callback = on_block;
    active_count = count;
    return true;
}

void block_task_handle(void)
{
    if (active_callback == NULL || !platform_block_done())
    {
        return;
    }

    // Забываем коллбэк ДО вызова, чтобы он мог запустить следующий захват
    block_task_callback_t callback = active_callback;
    active_callback = NULL;

    callback(platform_block_samples(), active_count, platform_block_time_us());
}