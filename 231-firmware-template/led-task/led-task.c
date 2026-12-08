#include "led-task.h"

#include "pico/stdlib.h"
#include "hardware/gpio.h"

// Состояние задачи: внутреннее связывание, только для этого файла
static led_state_t led_state;
static uint32_t led_period_ms;
static uint64_t half_period_us;
static uint64_t last_toggle_us;

// Вспомогательная функция: из других файлов её не вызвать
static void led_set(bool on)
{
    gpio_put(PICO_DEFAULT_LED_PIN, on);
}

// Проверка периода: следующее срабатывание отсчитывается от прошлого.
// Если прибор отстал больше чем на период, пропущенные срабатывания
// не догоняются, а отсчёт начинается заново (Ф3.4).
static bool period_elapsed(uint64_t *last_us, uint64_t period_us)
{
    uint64_t now_us = time_us_64();

    if (now_us - *last_us >= period_us)
    {
        *last_us += period_us;
        if (now_us - *last_us >= period_us)
        {
            *last_us = now_us;
        }
        return true;
    }

    return false;
}

void led_task_init(void)
{
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);

    led_state = LED_STATE_BLINK;
    led_period_ms = 1000;
    half_period_us = (uint64_t)led_period_ms * 1000 / 2;
    last_toggle_us = time_us_64();

    // первое переключение сразу
    led_set(true);
}

void led_task_set_state(led_state_t state)
{
    led_state = state;

    switch (led_state)
    {
    case LED_STATE_OFF:
        led_set(false);
        break;
    case LED_STATE_ON:
        led_set(true);
        break;
    case LED_STATE_BLINK:
        last_toggle_us = time_us_64();
        led_set(true);  // первое переключение сразу
        break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

bool led_task_set_period_ms(uint32_t period_ms)
{
    // С нулевым полупериодом светодиод переключался бы
    // на каждой итерации: такой период не принимается
    if (period_ms == 0)
    {
        return false;
    }

    led_period_ms = period_ms;
    half_period_us = (uint64_t)period_ms * 1000 / 2;
    return true;
}

uint32_t led_task_get_period_ms(void)
{
    return led_period_ms;
}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
    case LED_STATE_ON:
        break;
    case LED_STATE_BLINK:
        if (period_elapsed(&last_toggle_us, half_period_us))
        {
            led_set(!gpio_get(PICO_DEFAULT_LED_PIN));
        }
        break;
    }
}

void led_task_next_state(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_task_set_state(LED_STATE_ON);
        break;
    case LED_STATE_ON:
        led_task_set_state(LED_STATE_BLINK);
        break;
    case LED_STATE_BLINK:
        led_task_set_state(LED_STATE_OFF);
        break;
    }
}