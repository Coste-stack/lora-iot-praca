// Komendy AT modemu RAK811 z limitem czasu. Wysyła przez soft_tx, odbiera przez uart_line.
// Używa go app.c. Każda funkcja zwraca 0 przy powodzeniu, -1 przy ERROR albo braku odpowiedzi.
#ifndef RAK811_H
#define RAK811_H

#include <stddef.h>
#include <stdint.h>

// Wysyła komendę i czeka na OK.
int rak811_command(const char *command, uint32_t timeout_ms);

// Wysyła at+join i czeka na "OK Join Success".
int rak811_join(uint32_t timeout_ms);

// Wysyła at+send=lora:2:<hex>. Linię z downlinkiem (at+recv=...) zapisuje w downlink,
// a gdy downlinku nie było, zostawia tam pusty napis.
int rak811_send(const char *hex, char *downlink, size_t size);

#endif
