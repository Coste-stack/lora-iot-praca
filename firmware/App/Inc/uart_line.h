// Odbiór z USART1 (modem) w przerwaniu do bufora kołowego i składanie linii. Używa go rak811.c,
// a uart_line_isr() jest wołana z USART1_IRQHandler w stm32f0xx_it.c.
#ifndef UART_LINE_H
#define UART_LINE_H

#include <stddef.h>
#include <stdint.h>

// Włącza przerwanie odbioru w USART1. Bez tego wywołania znaki nie trafiają do bufora.
void uart_line_start(void);

// Obsługa przerwania USART1: kasuje przepełnienie, wstawia odebrany znak do bufora.
void uart_line_isr(void);

// Odrzuca wszystko, co czeka w buforze (np. spóźnione odpowiedzi na poprzednią komendę).
void uart_line_flush(void);

// Czeka do timeout_ms na pełną linię. Zwraca 1 i zapisuje ją w out bez \r\n, albo 0 po limicie czasu.
// Puste linie pomija, zbyt długą ucina do size - 1 znaków.
int uart_line_read(char *out, size_t size, uint32_t timeout_ms);

#endif
