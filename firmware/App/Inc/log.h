#ifndef LOG_H
#define LOG_H

#include <stdint.h>

void log_printf(const char *fmt, ...);
void log_write(const char *data, uint16_t len);

#endif
