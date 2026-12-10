#include "convert.h"

#include <stdio.h>

int convert_uv_to_c(int32_t microvolts, int16_t *centi)
{
    // Zaokrąglenie do najbliższej setnej części stopnia
    int32_t value = (microvolts + 50) / 100;

    if (value < CONVERT_MIN_CENTI || value > CONVERT_MAX_CENTI) {
        return -1;
    }
    *centi = value;
    return 0;
}

void convert_encode_hex(int16_t centi, char out[5])
{
    // Liczby ujemne są zapisywane w kodzie U2
    snprintf(out, 5, "%04X", (uint16_t)centi);
}

int convert_read_downlink(const char *line, struct downlink *down)
{
    struct downlink result = {0};

    // Downlink bez danych ma mniej pól niż downlink z danymi
    int fields = sscanf(line, "at+recv=%d,%d,%d,%d:%2x",
                        &result.port, &result.rssi, &result.snr, &result.length, &result.value);
    if (fields < 4) {
        return -1;
    }
    // Brak danych przy niezerowej długości oznacza uciętą linię
    if (result.length > 0 && fields != 5) {
        return -1;
    }
    *down = result;
    return 0;
}
