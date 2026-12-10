#include "stream-task/stream-task.h"
#include "platform/platform.h"
#include <stddef.h>

static stream_state_t state;
static uint8_t stream_bits;
static uint16_t frame_number;
static stream_task_callback_t frame_callback;
static uint32_t frames_count;
static uint32_t samples_count;

void stream_task_init(stream_task_callback_t on_frame)
{
    frame_callback = on_frame;
    state = STREAM_STATE_IDLE;
}

bool stream_task_start(uint8_t bits)
{
    if (state == STREAM_STATE_RUN || !platform_stream_start(bits))
    {
        return false;
    }

    stream_bits = bits;
    frame_number = 0;
    frames_count = 0;
    samples_count = 0;
    state = STREAM_STATE_RUN;
    return true;
}

void stream_task_stop(void)
{
    if (state != STREAM_STATE_RUN) return;
    platform_stream_stop();
    state = STREAM_STATE_IDLE;
}

void stream_task_handle(void)
{
    if (state != STREAM_STATE_RUN || frame_callback == NULL) return;

    uint32_t samples_in_buf = 0;
    const uint8_t *data = platform_stream_next(&samples_in_buf);
    
    if (data != NULL)
    {
        stream_header_t header;
        header.sync_word = STREAM_SYNC_WORD;
        header.number = frame_number++;
        header.count = samples_in_buf;

        uint32_t bytes = samples_in_buf * (stream_bits / 8);
        frame_callback(&header, data, bytes);
        
        frames_count++;
        samples_count += samples_in_buf;
        platform_stream_release();
    }
}

stream_state_t stream_task_get_state(void) { return state; }
uint8_t stream_task_get_bits(void) { return stream_bits; }
uint32_t stream_task_get_frames(void) { return frames_count; }
uint32_t stream_task_get_samples(void) { return samples_count; }
uint32_t stream_task_get_overruns(void) { return platform_stream_overruns(); }