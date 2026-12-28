#include <stdarg.h>
#include <stdio.h>
#include "uart.h"
#include "log.h"

void log_printf(const char *fmt, ...)
{
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    uart_puts(buf);
}