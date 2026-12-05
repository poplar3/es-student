#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/regs/addressmap.h"
#include "memory.h"
#include "command.h"
#include "device.h"
#include "led.h"
#include "hardware/gpio.h"

int main(void);

uint32_t data_variable = 100;
uint32_t bss_variable;

// Объявляем символы линкера
extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;


// Вспомогательная функция для печати строки таблицы
static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

void mem_info(void)
{
    // Размеры ОЗУ и ПЗУ из даташита
    #define SRAM_SIZE (264 * 1024)
    #define ROM_SIZE  (16 * 1024)

    // Шапка таблицы
    printf("%-10s %-10s %-10s %8s\n", "area", "start", "end", "size");

    // Области чипа
    row("flash", XIP_BASE, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("sram", SRAM_BASE, SRAM_BASE + SRAM_SIZE);
    row("rom", ROM_BASE, ROM_BASE + ROM_SIZE);

    // Образ во флеш
    row("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
    row("free", (uintptr_t)&__flash_binary_end, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
    row("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);

    // Секции .data, .bss, куча и стек
    uintptr_t et = (uintptr_t)&__etext;
    uintptr_t ds = (uintptr_t)&__data_start__;
    uintptr_t de = (uintptr_t)&__data_end__;
    
    row("data flash", et, et + (de - ds));
    row("data ram", ds, de);
    row("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    row("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    row("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

    // Итоги
    printf("\ntotal\n");
    
    // Образ = boot2 + text + data
    uint32_t boot2_sz = (uintptr_t)&__boot2_end__ - (uintptr_t)&__boot2_start__;
    uint32_t text_sz  = (uintptr_t)&__etext - (uintptr_t)&__boot2_end__;
    uint32_t data_sz  = de - ds;
    uint32_t image_sz = (uintptr_t)&__flash_binary_end - (uintptr_t)&__flash_binary_start;

    printf("  flash image   %6u = boot2 %u + text %u + data %u\n",
           image_sz, boot2_sz, text_sz, data_sz);
    
    uint32_t flash_free = (XIP_BASE + PICO_FLASH_SIZE_BYTES) - (uintptr_t)&__flash_binary_end;
    printf("  flash free    %6u of %u\n", flash_free, (unsigned)PICO_FLASH_SIZE_BYTES);

    // Занято и свободно в ОЗУ
    uint32_t ram_used = data_sz + ((uintptr_t)&__bss_end__ - (uintptr_t)&__bss_start__);
    printf("  ram used      %6u = data %u + bss %u\n",
           ram_used, data_sz, (uintptr_t)&__bss_end__ - (uintptr_t)&__bss_start__);

    uint32_t heap_sz  = (uintptr_t)&__HeapLimit - (uintptr_t)&__bss_end__;
    uint32_t stack_sz = (uintptr_t)&__StackTop - (uintptr_t)&__StackBottom;
    printf("  ram free      %6u for heap and %u for stack\n", heap_sz, stack_sz);
}

void fw_info(void)
{
    data_variable++;
    bss_variable++;

    // сбрасываем бит Thumb (младший разряд)
    uintptr_t main_addr = (uintptr_t)main;
    uint16_t *main_code = (uint16_t *)(main_addr & ~1u);

    uintptr_t fw_addr = (uintptr_t)fw_info;
    uint16_t *fw_code = (uint16_t *)(fw_addr & ~1u);

    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(uint32_t));
    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
    }

    // Печать таблицы
    printf("%-15s %-10s %s\n", "object", "address", "value");
    
    printf("%-15s 0x%08x  0x%04x\n", "main", (unsigned)main_addr, *main_code);
    printf("%-15s 0x%08x  0x%04x\n", "fw_info", (unsigned)fw_addr, *fw_code);
    
    printf("%-15s 0x%08x\n", "commands", (unsigned)(uintptr_t)commands);

    // Обход таблицы команд
    for (uint i = 0; i < command_count; i++)
    {
        printf("- %-13s 0x%08x\n", commands[i].name, (unsigned)(uintptr_t)commands[i].handler);
    }

    // Константы
    printf("%-15s 0x%08x  %s\n", "DEVICE_PROJECT", (unsigned)(uintptr_t)DEVICE_PROJECT, DEVICE_PROJECT);
    printf("%-15s 0x%08x  %s\n", "DEVICE_BOARD", (unsigned)(uintptr_t)DEVICE_BOARD, DEVICE_BOARD);

    // Переменные
    printf("%-15s 0x%08x  %u\n", "data_variable", (unsigned)(uintptr_t)&data_variable, data_variable);
    printf("%-15s 0x%08x  %u\n", "bss_variable", (unsigned)(uintptr_t)&bss_variable, bss_variable);
    printf("%-15s 0x%08x  %u\n", "stack_variable", (unsigned)(uintptr_t)&stack_variable, stack_variable);
    
    if (heap_variable != NULL)
    {
        printf("%-15s 0x%08x  %u\n", "heap_variable", (unsigned)(uintptr_t)heap_variable, *heap_variable);
    }
    else
    {
        printf("%-15s NULL\n", "heap_variable");
    }

    free(heap_variable);
}

void boot_info(void)
{
    // читаем таблицу векторов
    #define VECTOR_TABLE 0x10000100
    const uint32_t *vectors = (const uint32_t *)VECTOR_TABLE;
    
    uint32_t stack_top = vectors[0];
    uint32_t reset_handler = vectors[1];

    // читаем регистр GPIO_IN
    #define GPIO_IN_REG 0xd0000004
    volatile uint32_t *gpio_in = (volatile uint32_t *)GPIO_IN_REG;
    
    // получаем номер пина и вытаскиваем его бит из регистра
    uint pin = led_pin();
    uint32_t level = (*gpio_in >> pin) & 1u;

    // печатаем
    printf("vector table   0x%08x\n", (unsigned)VECTOR_TABLE);
    printf("  stack top    0x%08x\n", (unsigned)stack_top);
    printf("  reset        0x%08x\n", (unsigned)reset_handler);
    printf("  reset (even) 0x%08x\n", (unsigned)(reset_handler & ~1u));
    printf("gpio in        0x%08x\n", (unsigned)GPIO_IN_REG);
    printf("  led bit      %u\n", (unsigned)level);
    printf("  gpio_get     %u\n", (unsigned)gpio_get(pin));
}