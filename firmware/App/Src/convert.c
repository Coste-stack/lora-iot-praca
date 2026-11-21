// Przeliczenia temperatury, kodowanie ramki i odczyt downlinku (opis w convert.h).
// Czyste funkcje bez sprzętu, dlatego testowane na PC. Używa ich app.c.
#include "convert.h"

#include <stdio.h>

int convert_uv_to_centi(int32_t microvolts, int16_t *centi)
{
    // 10 mV na °C to 100 µV na setną część °C; dodanie 50 zaokrągla do najbliższej
    int32_t value = (microvolts + 50) / 100;

    if (value < CONVERT_MIN_CENTI || value > CONVERT_MAX_CENTI) {
        return -1;
    }
    *centi = value;
    return 0;
}

void convert_encode_hex(int16_t centi, char out[5])
{
    // Rzutowanie na uint16_t daje ujemnym liczbom zapis w kodzie U2, np. -500 -> 0xFE0C
    snprintf(out, 5, "%04X", (uint16_t)centi);
}

int convert_read_interval(const char *line, uint16_t *seconds)
{
    int port, rssi, snr, length;
    unsigned int value;

    // sscanf zwraca liczbę odczytanych pól. Downlink bez danych, np. "at+recv=0,-48,9,0", ma ich tylko 4.
    if (sscanf(line, "at+recv=%d,%d,%d,%d:%x", &port, &rssi, &snr, &length, &value) != 5) {
        return -1;
    }
    if (port != DOWNLINK_PORT || length != 1) {
        return -1;
    }
    if (value < INTERVAL_MIN_S || value > INTERVAL_MAX_S) {
        return -1;
    }
    *seconds = value;
    return 0;
}
