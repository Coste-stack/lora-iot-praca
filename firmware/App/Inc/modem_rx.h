/*
Kod wzorowany na przykładzie z strony:
https://controllerstech.com/ring-buffer-using-head-and-tail-in-stm32/
Czyli konkretniej:
https://github.com/controllerstech/stm32-uart-ring-buffer/blob/master/Src/UartRingbuffer.c
*/

#ifndef MODEM_RX_H
#define MODEM_RX_H

#include <stddef.h>
#include <stdint.h>

void modem_rx_start(void);

// Wstawia odebrany znak do bufora
void modem_rx_isr(void);

void modem_rx_flush(void);

// Odczytuje pełną linię znaków
int modem_rx_read(char *out, size_t size, uint32_t timeout_ms);

#endif
