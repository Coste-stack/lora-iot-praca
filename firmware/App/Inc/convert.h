// Przeliczenia bez sprzętu: napięcie LM35 -> setne części °C, kodowanie ramki do hex
// i odczyt nowego interwału z downlinku. Używa ich app.c, testy w tests/test_convert.c.
#ifndef CONVERT_H
#define CONVERT_H

#include <stdint.h>

// Zakres pomiaru LM35: 2,00–150,00 °C
#define CONVERT_MIN_CENTI 200
#define CONVERT_MAX_CENTI 15000

// Downlink zmieniający interwał: FPort 2, jeden bajt 10–255 s
#define DOWNLINK_PORT 2
#define INTERVAL_MIN_S 10
#define INTERVAL_MAX_S 255

// Napięcie w µV na setne części °C (LM35: 10 mV na °C), z zaokrągleniem.
// Zwraca 0 i zapisuje *centi albo -1, gdy wynik jest poza zakresem 2–150 °C.
int convert_uv_to_centi(int32_t microvolts, int16_t *centi);

// Temperatura jako 4 znaki hex (int16 big-endian) + '\0', np. 2348 -> "092C", -500 -> "FE0C".
void convert_encode_hex(int16_t centi, char out[5]);

// Odczytuje linię modemu z downlinkiem, np. "at+recv=2,-54,7,1:3c".
// Zwraca 0 i zapisuje *seconds, gdy to FPort 2 z jednym bajtem 10–255; w każdym innym przypadku -1.
int convert_read_interval(const char *line, uint16_t *seconds);

#endif
