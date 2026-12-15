#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "stdio-text-protocol/stdio-text-protocol.h"

static char buffer[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t length = 0;
static bool truncated = false;

static command_t command;

void stdio_text_protocol_init(void)
{
    length = 0;
    truncated = false;
}

// Делит строку на слова на месте
static void split_line(void)
{
    command.argc = 0;
    command.truncated = truncated;
    command.tail = NULL;

    char *p = buffer;
    while (*p == ' ') p++;
    command.name = p;

    while (*p != '\0')
    {
        if (*p == ' ')
        {
            *p = '\0';
            p++;
            while (*p == ' ') p++;
            if (*p == '\0') break;

            if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
            {
                command.argv[command.argc++] = p;
            }
            else
            {
                // всё, что осталось — это tail (может содержать пробелы)
                command.tail = p;
                break;
            }
        }
        else
        {
            p++;
        }
    }
}

const command_t *stdio_text_protocol_handle(void)
{
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    // Backspace
    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (length > 0)
        {
            length--;
            truncated = false;   // снимаем пометку о переполнении
            putchar('\b');
            putchar(' ');
            putchar('\b');
        }
        return NULL;
    }

    // конец кадра
    if (symbol == '\r' || symbol == '\n')
    {
        if (length == 0 && !truncated)
        {
            // пустой кадр
            return NULL;
        }

        // ответ начинается с CR LF
        putchar('\r');
        putchar('\n');

        buffer[length] = '\0';
        split_line();

        // кадр из одних пробелов — не команда
        if (command.name[0] == '\0')
        {
            length = 0;
            truncated = false;
            return NULL;
        }

        length = 0;
        truncated = false;

        return &command;
    }

    // печатный символ 0x20..0x7e
    if (symbol >= 0x20 && symbol <= 0x7e)
    {
        if (length < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
        {
            buffer[length++] = (char)symbol;
            putchar(symbol);
        }
        else
        {
            truncated = true;   // не сохраняем, не эхо
        }
        return NULL;
    }

    // прочие символы (< 0x20, кроме перечисленных) протокол не определяет,
    // игнорируем
    return NULL;
}

const command_t *stdio_text_protocol_handle_with_tail(void)
{
    return stdio_text_protocol_handle();
}