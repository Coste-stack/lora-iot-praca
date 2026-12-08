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

static void test_read_downlink(void)
{
    struct downlink down;

    // interwał 60 s na FPort 2
    assert(convert_read_downlink("at+recv=2,-54,7,1:3c", &down) == 0);
    assert(down.port == 2 && down.rssi == -54 && down.snr == 7 && down.length == 1 && down.value == 60);
    assert(convert_read_downlink("at+recv=2,-50,6,1:FF", &down) == 0 && down.value == 255);
    // downlink bez danych (tylko komendy sieci)
    assert(convert_read_downlink("at+recv=0,-48,9,0", &down) == 0);
    assert(down.port == 0 && down.rssi == -48 && down.snr == 9 && down.length == 0 && down.value == 0);
    // dwa bajty: odczytany tylko pierwszy
    assert(convert_read_downlink("at+recv=2,-54,7,2:3c00", &down) == 0 && down.length == 2 && down.value == 0x3c);

    down.rssi = 99;
    // długość 1, ale danych brak
    assert(convert_read_downlink("at+recv=2,-54,7,1", &down) == -1);
    // ucięta linia, inna linia, pusta linia
    assert(convert_read_downlink("at+recv=2,-54", &down) == -1);
    assert(convert_read_downlink("OK", &down) == -1);
    assert(convert_read_downlink("", &down) == -1);
    // nieudany odczyt nie zmienia wyniku
    assert(down.rssi == 99);
}

int main(void)
{
    test_uv_to_centi();
    test_range_rejected();
    test_encode_hex();
    test_read_downlink();
    puts("convert: ok");
    return 0;
}
