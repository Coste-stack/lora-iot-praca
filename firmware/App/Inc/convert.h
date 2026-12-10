#ifndef CONVERT_H
#define CONVERT_H

#include <stdint.h>

// Zakres pomiaru czujnika LM35
#define CONVERT_MIN_CENTI 200
#define CONVERT_MAX_CENTI 15000

// Minimalny interwał
#define DOWNLINK_PORT 2
#define INTERVAL_MIN_S 20
#define INTERVAL_MAX_S 255

struct downlink {
    int port;
    int rssi;
    int snr;
    int length; // liczba bajtów danych
    unsigned int value; // pierwszy bajt danych
};

// Zamienia napięcie na temperature
int convert_uv_to_c(int32_t microvolts, int16_t *centi);

// Zamienia temperaturę na hex
void convert_encode_hex(int16_t centi, char out[5]);

// Odczytuje linię z downlinkiem
int convert_read_downlink(const char *line, struct downlink *down);

#endif
