// Programowe nadawanie UART 8N1 115200 na PA7 (D11), czyli do modemu RAK811.
// PA7 nie ma sprzętowego USART, więc program sam ustawia pin w rytmie transmisji (bit-banging).
// Czas odmierza licznik SysTick, ten sam, którego używa HAL_GetTick. Używa go rak811.c.
#include "soft_tx.h"
#include "main.h"

#define BAUD 115200

// Ustawia pin PA7 na 1 (wysoki stan) albo 0 (niski stan).
static void pin_write(int high)
{
    if (high) {
        HAL_GPIO_WritePin(MODEM_TX_GPIO_Port, MODEM_TX_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(MODEM_TX_GPIO_Port, MODEM_TX_Pin, GPIO_PIN_RESET);
    }
}

// Czeka, aż od chwili start minie podana liczba cykli zegara.
// SysTick liczy w dół od LOAD do 0, potem zaczyna znowu od LOAD.
static void wait_cycles(uint32_t start, uint32_t cycles)
{
    uint32_t passed = 0;

    while (passed < cycles) {
        uint32_t now = SysTick->VAL;
        if (now <= start) {
            passed = start - now;
        } else {
            // licznik w międzyczasie doszedł do 0 i zaczął od LOAD
            passed = start + (SysTick->LOAD + 1) - now;
        }
    }
}

void soft_tx_byte(uint8_t b)
{
    // Ramka: bit startu (0), 8 bitów danych od najmłodszego, bit stopu (1)
    uint16_t frame = (b << 1) | (1 << 9);

    // Przerwanie w trakcie wysyłania zepsułoby odmierzanie czasu
    __disable_irq();
    uint32_t start = SysTick->VAL;

    for (int i = 0; i < 10; i++) {
        pin_write(frame & 1);
        frame >>= 1;
        // Koniec bitu liczymy od początku ramki, żeby małe opóźnienia się nie sumowały
        wait_cycles(start, (i + 1) * SystemCoreClock / BAUD);
    }

    __enable_irq();
}

void soft_tx_string(const char *text)
{
    while (*text != '\0') {
        soft_tx_byte(*text);
        text++;
    }
}
