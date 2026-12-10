#ifndef RAK811_H
#define RAK811_H

#include <stddef.h>
#include <stdint.h>

int rak811_command(const char *command, uint32_t timeout_ms);
int rak811_join(uint32_t timeout_ms);
int rak811_send(const char *hex, char *downlink, size_t size);

#endif
