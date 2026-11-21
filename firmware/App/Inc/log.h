// Log na USART2 (ST-LINK, wirtualny COM, 115200 8N1). Używają go wszystkie pliki firmware, które coś raportują.
#ifndef LOG_H
#define LOG_H

#include <stdint.h>

// Jak printf, wynik do 160 znaków (dłuższy jest ucinany). Czeka, aż wszystko wyjdzie.
void log_printf(const char *fmt, ...);

// Wysyła len bajtów bez formatowania.
void log_write(const char *data, uint16_t len);

#endif
