#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pico/stdlib.h"
#include "api.h"
#include "device.h"
#include "profiling.h"

static void cmd_info(const command_t *command)
{
    (void)command;
    device_info();
}

static void cmd_uptime(const command_t *command)
{
    (void)command;
    printf("uptime: %llu ms\n", time_us_64() / 1000);
}

static void cmd_profiling(const command_t *command)
{
    (void)command;
    printf("loop       count %u     mean %.2f us  max %u us\n",
           (unsigned)profiling_count(),
           profiling_avg_us(),
           (unsigned)profiling_max_us());
}

static void cmd_profiling_reset(const command_t *command)
{
    (void)command;
    profiling_reset_max();
    printf("profiling reset\n");
}

static bool parse_u32(const char *text, uint32_t *value)
{
    if (text == NULL || *text == '\0')
    {
        return false;
    }

    for (const char *p = text; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9')
        {
            return false;
        }
    }

    unsigned long v = strtoul(text, NULL, 10);
    if (v > 0xFFFFFFFFUL)
    {
        return false;
    }

    *value = (uint32_t)v;
    return true;
}

typedef struct
{
    const char *name;
    const char *help;
    void (*callback)(const command_t *);
} api_command_t;

static const api_command_t commands[] = {
    { "info",            "device passport",  cmd_info },
    { "uptime",          "time since reset", cmd_uptime },
    { "profiling",       "timers results",   cmd_profiling },
    { "profiling_reset", "reset timers",     cmd_profiling_reset },
};

static const uint command_count = sizeof(commands) / sizeof(commands[0]);

static void cmd_help(const command_t *command)
{
    (void)command;
    printf("%-16s %s\n", "help", "list of commands");
    for (uint i = 0; i < command_count; i++)
    {
        printf("%-16s %s\n", commands[i].name, commands[i].help);
    }
}

void api_handle(const command_t *command)
{
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    if (strcmp(command->name, "help") == 0)
    {
        cmd_help(command);
        return;
    }

    for (uint i = 0; i < command_count; i++)
    {
        if (strcmp(command->name, commands[i].name) == 0)
        {
            commands[i].callback(command);
            return;
        }
    }

    printf("error: unknown command '%s', try help\n", command->name);
}