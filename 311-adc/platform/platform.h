#pragma once

#include <stdbool.h>

void platform_init(void);
void platform_led_set(bool on);
bool platform_button_read(void);
// напряжение на входе АЦП, выводе GP26, в вольтах
float platform_voltage_read(void);
// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void);
// управление зарядом RC-цепи (GP22): true 3,3 В, false 0 В
void platform_charge_set(bool on);