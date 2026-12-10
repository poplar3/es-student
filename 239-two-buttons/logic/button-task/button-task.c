#include "button-task/button-task.h"
#include <stddef.h>
#include "platform/platform.h"
#include "systime/systime.h"

#define DEBOUNCE_US 20000  // 20 мс

typedef enum {
    BUTTON_STATE_RELEASED,
    BUTTON_STATE_PRESSING,
    BUTTON_STATE_PRESSED,
    BUTTON_STATE_RELEASING,
} button_state_t;

typedef struct {
    button_state_t state;
    uint64_t state_since_us;
    uint32_t press_count;
    button_task_callback_t on_press_callback;
} button_machine_t;

// Массив машин по числу кнопок
static button_machine_t buttons[PLATFORM_BUTTON_COUNT];

bool button_task_is_pressed(platform_button_t button)
{
    if (button >= PLATFORM_BUTTON_COUNT) return false;
    return buttons[button].state == BUTTON_STATE_PRESSED ||
           buttons[button].state == BUTTON_STATE_RELEASING;
}

uint32_t button_task_get_press_count(platform_button_t button)
{
    if (button >= PLATFORM_BUTTON_COUNT) return 0;
    return buttons[button].press_count;
}

void button_task_init(platform_button_t button, button_task_callback_t on_press)
{
    if (button >= PLATFORM_BUTTON_COUNT) return;
    buttons[button].state = BUTTON_STATE_RELEASED;
    buttons[button].state_since_us = systime_us();
    buttons[button].press_count = 0;
    buttons[button].on_press_callback = on_press;
}

void button_task_handle(void)
{
    uint64_t now_us = systime_us();

    for (uint32_t i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        button_machine_t *m = &buttons[i];
        bool pressed = platform_button_read((platform_button_t)i);

        switch (m->state)
        {
        case BUTTON_STATE_RELEASED:
            if (pressed) {
                m->state_since_us = now_us;
                m->state = BUTTON_STATE_PRESSING;
            }
            break;

        case BUTTON_STATE_PRESSING:
            if (!pressed) {
                m->state = BUTTON_STATE_RELEASED;
            } else if (now_us - m->state_since_us >= DEBOUNCE_US) {
                m->state = BUTTON_STATE_PRESSED;
                m->press_count++;
                if (m->on_press_callback != NULL) {
                    m->on_press_callback();
                }
            }
            break;

        case BUTTON_STATE_PRESSED:
            if (!pressed) {
                m->state_since_us = now_us;
                m->state = BUTTON_STATE_RELEASING;
            }
            break;

        case BUTTON_STATE_RELEASING:
            if (pressed) {
                m->state = BUTTON_STATE_PRESSED;
            } else if (now_us - m->state_since_us >= DEBOUNCE_US) {
                m->state = BUTTON_STATE_RELEASED;
            }
            break;
        }
    }
}