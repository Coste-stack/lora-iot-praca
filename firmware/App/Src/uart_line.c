// Odbiór znaków od modemu (USART1) w przerwaniu do bufora kołowego i składanie z nich linii.
// Dzięki przerwaniu znaki nie giną, nawet gdy program w tym czasie pisze do logu.
// Używa go rak811.c, a uart_line_isr() woła USART1_IRQHandler w stm32f0xx_it.c.
#include "uart_line.h"
#include "main.h"

#define BUFFER_SIZE 512

extern UART_HandleTypeDef huart1;

// Bufor kołowy: przerwanie wpisuje znak pod indeks head, program czyta spod indeksu tail.
// Gdy head == tail, bufor jest pusty.
static volatile char buffer[BUFFER_SIZE];
static volatile uint16_t head;
static volatile uint16_t tail;

void uart_line_start(void)
{
    // Włącza przerwanie "odebrano znak" (RXNE) w USART1
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);
}

void uart_line_isr(void)
{
    // Przepełnienie (nowy znak przyszedł przed odczytem poprzedniego) w STM32F0 blokuje odbiór, więc je kasujemy
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_ORE)) {
        __HAL_UART_CLEAR_OREFLAG(&huart1);
    }
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE)) {
        // Odczyt rejestru RDR kasuje flagę RXNE
        char c = huart1.Instance->RDR;
        uint16_t next = (head + 1) % BUFFER_SIZE;

        // Gdy bufor jest pełny, znak przepada
        if (next != tail) {
            buffer[head] = c;
            head = next;
        }
    }
}

void uart_line_flush(void)
{
    // Zmieniamy tylko tail, więc nie przeszkadzamy przerwaniu, które zmienia head
    tail = head;
}

// Pobiera jeden znak z bufora. Zwraca 1, gdy był, 0 gdy bufor jest pusty.
static int take(char *c)
{
    if (tail == head) {
        return 0;
    }
    *c = buffer[tail];
    tail = (tail + 1) % BUFFER_SIZE;
    return 1;
}

int uart_line_read(char *out, size_t size, uint32_t timeout_ms)
{
    size_t length = 0;
    uint32_t start = HAL_GetTick();

    while (HAL_GetTick() - start < timeout_ms) {
        char c;
        if (!take(&c)) {
            continue;
        }
        if (c == '\n') {
            // Koniec linii; pustych linii nie zwracamy
            if (length > 0) {
                out[length] = '\0';
                return 1;
            }
        } else if (c != '\r' && length + 1 < size) {
            // Znaki ponad rozmiar out są odrzucane
            out[length] = c;
            length++;
        }
    }
    return 0;
}
