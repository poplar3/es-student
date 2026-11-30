#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

const uint LED_PIN = 25;
const uint BUTTON_PIN = 15; 
const uint DEBOUNCE_MS = 20;

bool get_button_debounce(uint pin)
{
    bool state = gpio_get(pin);
    sleep_ms(DEBOUNCE_MS);
    return state && gpio_get(pin);
}

void set_led(bool on)
{
    gpio_put(LED_PIN, on);
    printf("led %s\n", on ? "on" : "off");
}

int main()
{
    // Включаем стандартный ввод-вывод для работы printf
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    bool led = false;
    bool previous = true; // В покое кнопка подтянута к питанию

    while (1)
    {
        bool current = get_button_debounce(BUTTON_PIN);

        // Если произошло нажатие (переход из высокого уровня в низкий)
        if (previous == true && current == false)
        {
            led = !led;
            set_led(led); // Вызываем функцию вместо прямой записи gpio_put
        }

        previous = current;
    }
}