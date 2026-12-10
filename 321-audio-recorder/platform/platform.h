#pragma once

#include <stdbool.h>
#include <stdint.h>
#define PLATFORM_CAPTURE_MAX 2000

void platform_init(void);
void platform_led_set(bool on);
bool platform_button_read(void);
// напряжение на входе АЦП, выводе GP26, в вольтах
float platform_voltage_read(void);
// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void);
// управление зарядом RC-цепи (GP22): true 3,3 В, false 0 В
void platform_charge_set(bool on);
// индикатор: светодиод мигает по будильнику, независимо от суперцикла;
// false — период меньше 10 мс или больше 60 000 мс
bool platform_blink_start(uint32_t period_ms);
// гасит светодиод и возвращает число переключений с запуска
uint32_t platform_blink_stop(void);
// занят ли АЦП захватом
bool platform_adc_busy(void);

// захват count отсчётов GP26 по будильнику с периодом period_us;
// false - АЦП занят или count больше PLATFORM_CAPTURE_MAX
bool platform_capture_start(uint32_t count, uint32_t period_us);
bool platform_capture_done(void);

typedef struct {
    const uint16_t *samples;
    uint32_t count;
    uint32_t period_us;
    uint32_t min_interval_us;
    uint32_t max_interval_us;
    float handler_percent;
} platform_capture_t;

void platform_capture_get(platform_capture_t *capture);