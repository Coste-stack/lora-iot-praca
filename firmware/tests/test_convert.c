// Testy convert.c na PC. Uruchomienie (z katalogu głównego repo):
//   gcc -Wall -Wextra -Ifirmware/App/Inc firmware/App/Src/convert.c firmware/tests/test_convert.c -o firmware/tests/test_convert.exe
//   firmware/tests/test_convert.exe
// Linie downlinku skopiowane z logu modemu.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "convert.h"

static void test_uv_to_centi(void)
{
    int16_t centi = 0;

    // 234,8 mV = 23,48 °C
    assert(convert_uv_to_centi(234800, &centi) == 0 && centi == 2348);
    // zaokrąglenie w dół i w górę
    assert(convert_uv_to_centi(234849, &centi) == 0 && centi == 2348);
    assert(convert_uv_to_centi(234850, &centi) == 0 && centi == 2349);
    // granice zakresu 2,00 °C i 150,00 °C
    assert(convert_uv_to_centi(20000, &centi) == 0 && centi == 200);
    assert(convert_uv_to_centi(1500000, &centi) == 0 && centi == 15000);
}

static void test_range_rejected(void)
{
    int16_t centi = 1234;

    assert(convert_uv_to_centi(19949, &centi) == -1);
    assert(convert_uv_to_centi(0, &centi) == -1);
    assert(convert_uv_to_centi(-5000, &centi) == -1);
    assert(convert_uv_to_centi(1500050, &centi) == -1);
    // nieudany odczyt nie zmienia wyniku
    assert(centi == 1234);
}

static void test_encode_hex(void)
{
    char out[5];

    convert_encode_hex(2348, out);
    assert(strcmp(out, "092C") == 0);
    convert_encode_hex(-500, out);
    assert(strcmp(out, "FE0C") == 0);
    convert_encode_hex(0, out);
    assert(strcmp(out, "0000") == 0);
}

static void test_read_interval(void)
{
    uint16_t seconds = 0;

    assert(convert_read_interval("at+recv=2,-54,7,1:3c", &seconds) == 0 && seconds == 60);
    assert(convert_read_interval("at+recv=2,-50,6,1:FF", &seconds) == 0 && seconds == 255);
    assert(convert_read_interval("at+recv=2,-50,6,1:0a", &seconds) == 0 && seconds == 10);

    seconds = 99;
    // zły port
    assert(convert_read_interval("at+recv=1,-30,8,1:3c", &seconds) == -1);
    // downlink bez danych
    assert(convert_read_interval("at+recv=0,-48,9,0", &seconds) == -1);
    // poniżej 10 s
    assert(convert_read_interval("at+recv=2,-54,7,1:05", &seconds) == -1);
    // dwa bajty zamiast jednego
    assert(convert_read_interval("at+recv=2,-54,7,2:3c00", &seconds) == -1);
    // ucięta linia, inna linia, pusta linia
    assert(convert_read_interval("at+recv=2,-54", &seconds) == -1);
    assert(convert_read_interval("OK", &seconds) == -1);
    assert(convert_read_interval("", &seconds) == -1);
    // nieudany odczyt nie zmienia wyniku
    assert(seconds == 99);
}

int main(void)
{
    test_uv_to_centi();
    test_range_rejected();
    test_encode_hex();
    test_read_interval();
    puts("convert: ok");
    return 0;
}
