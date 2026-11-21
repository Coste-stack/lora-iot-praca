// Log na USART2, czyli port COM ST-LINK w USB (115200 8N1). Używa go reszta firmware.
#include "log.h"
#include "main.h"

#include <stdarg.h>
#include <stdio.h>

extern UART_HandleTypeDef huart2;

void log_write(const char *data, uint16_t len)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)data, len, HAL_MAX_DELAY);
}

void log_printf(const char *fmt, ...)
{
    char buffer[160];
    va_list args;

    // Formatowanie jak w printf, ale do bufora
    va_start(args, fmt);
    int n = vsnprintf(buffer, sizeof buffer, fmt, args);
    va_end(args);

    if (n < 0) {
        return;
    }
    // Za długi tekst vsnprintf ucina do rozmiaru bufora
    if (n >= (int)sizeof buffer) {
        n = sizeof buffer - 1;
    }
    log_write(buffer, n);
}
