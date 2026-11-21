// Programowe nadawanie UART 8N1 115200 na PA7, bo PA7 nie ma sprzętowego USART.
// Używa go rak811.c do wysyłania komend AT.
#ifndef SOFT_TX_H
#define SOFT_TX_H

#include <stdint.h>

// Nadaje jeden bajt. Na czas bajtu (ok. 87 µs) wyłącza przerwania.
void soft_tx_byte(uint8_t b);

// Nadaje kolejne znaki napisu (bez końcowego '\0').
void soft_tx_string(const char *text);

#endif
