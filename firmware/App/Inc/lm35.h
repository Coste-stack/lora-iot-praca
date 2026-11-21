// Odczyt LM35 (nakładka AVT-1615, A1 = PA1 = ADC_IN1).
// Używa go app.c; zakres i kodowanie robi convert.c.
#ifndef LM35_H
#define LM35_H

#include <stdint.h>

// Kalibracja ADC. Wołać raz, po MX_ADC_Init.
void lm35_init(void);

// Średnia z 16 pomiarów, wynik w µV. Zwraca 0 i zapisuje *microvolts albo -1 przy błędzie ADC.
int lm35_read_uv(int32_t *microvolts);

#endif
