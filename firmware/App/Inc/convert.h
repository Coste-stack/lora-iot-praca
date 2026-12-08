// Przeliczenia bez sprzętu: napięcie LM35 -> setne części °C, kodowanie ramki do hex
// i odczyt linii z downlinkiem. Używa ich app.c, testy w tests/test_convert.c.
#ifndef CONVERT_H
#define CONVERT_H

#include <stdint.h>

// Zakres pomiaru LM35: 2,00–150,00 °C
#define CONVERT_MIN_CENTI 200
#define CONVERT_MAX_CENTI 15000

// Downlink zmieniający interwał: FPort 2, jeden bajt 20–255 s.
// Minimum 20 s, bo w paśmie EU868 wolno nadawać przez 1 % czasu, a ramka na SF9 trwa ok. 165 ms.
#define DOWNLINK_PORT 2
#define INTERVAL_MIN_S 20
#define INTERVAL_MAX_S 255

// Downlink odczytany z linii modemu "at+recv=<port>,<rssi>,<snr>,<długość>[:<dane hex>]"
struct downlink {
    int port;
    int rssi;           // dBm
    int snr;            // dB
    int length;         // liczba bajtów danych, 0 = brak danych
    unsigned int value; // pierwszy bajt danych (0, gdy danych nie ma)
};

// Napięcie w µV na setne części °C (LM35: 10 mV na °C), z zaokrągleniem.
// Zwraca 0 i zapisuje *centi albo -1, gdy wynik jest poza zakresem 2–150 °C.
int convert_uv_to_centi(int32_t microvolts, int16_t *centi);

// Temperatura jako 4 znaki hex (int16 big-endian) + '\0', np. 2348 -> "092C", -500 -> "FE0C".
void convert_encode_hex(int16_t centi, char out[5]);

// Odczytuje linię modemu z downlinkiem, np. "at+recv=2,-54,7,1:3c" albo "at+recv=0,-32,7,0".
// Zwraca 0 i wypełnia *down albo -1, gdy linia nie jest poprawnym downlinkiem.
int convert_read_downlink(const char *line, struct downlink *down);

#endif
