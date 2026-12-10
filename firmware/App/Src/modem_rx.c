/*
Kod wzorowany na przykładzie z strony:
https://controllerstech.com/ring-buffer-using-head-and-tail-in-stm32/
Czyli konkretniej:
https://github.com/controllerstech/stm32-uart-ring-buffer/blob/master/Src/UartRingbuffer.c
*/

#include "modem_rx.h"
#include "main.h"

#define BUFFER_SIZE 512

extern UART_HandleTypeDef huart1;

// Bufor kołowy, przerwanie zapisuje na head, program czyta od tail
static volatile char buffer[BUFFER_SIZE];
static volatile uint16_t head;
static volatile uint16_t tail;

void modem_rx_start(void)
{
    // Przerwanie po odebraniu znaku
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);
}

void modem_rx_isr(void)
{
    // Przepełnienie blokuje odbiór i jest kasowane
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_ORE)) {
        __HAL_UART_CLEAR_OREFLAG(&huart1);
    }
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE)) {
        char c = huart1.Instance->RDR;
        uint16_t next = (head + 1) % BUFFER_SIZE;

        // Gdy bufor jest pełny, znak przepada
        if (next != tail) {
            buffer[head] = c;
            head = next;
        }
    }
}

void modem_rx_flush(void)
{
    tail = head;
}

// Pobiera znak z bufora, zwraca 0 gdy bufor jest pusty
static int take(char *c)
{
    if (tail == head) {
        return 0;
    }
    *c = buffer[tail];
    tail = (tail + 1) % BUFFER_SIZE;
    return 1;
}

int modem_rx_read(char *out, size_t size, uint32_t timeout_ms)
{
    size_t length = 0;
    uint32_t start = HAL_GetTick();

    while (HAL_GetTick() - start < timeout_ms) {
        char c;
        if (!take(&c)) {
            continue;
        }
        if (c == '\n') {
            // Koniec linii
            if (length > 0) {
                out[length] = '\0';
                return 1;
            }
        } else if (c != '\r' && length + 1 < size) {
            // Pominięcie \r
            out[length] = c;
            length++;
        }
    }
    return 0;
}
