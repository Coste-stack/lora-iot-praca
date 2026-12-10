#ifndef LM35_H
#define LM35_H

#include <stdint.h>

// Inicjalizacja czujnika LM35
void lm35_init(void);

// Średnia z kilku pomiarów µV
int lm35_read_uv(int32_t *microvolts);

#endif
