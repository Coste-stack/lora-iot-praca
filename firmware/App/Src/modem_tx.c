/*
Kod wzorowany na przykładzie z strony:
https://blog.embeddedexpert.io/emulating-uart-part-2-sending-data/
*/

#include "modem_tx.h"
#include "main.h"

#define BAUD 115200

static void pin_write(int high)
{
    if (high) {
        HAL_GPIO_WritePin(MODEM_TX_GPIO_Port, MODEM_TX_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(MODEM_TX_GPIO_Port, MODEM_TX_Pin, GPIO_PIN_RESET);
    }
}

static void wait_cycles(uint32_t start, uint32_t cycles)
{
    uint32_t passed = 0;

    while (passed < cycles) {
        uint32_t now = SysTick->VAL;
        if (now <= start) {
            passed = start - now;
        } else {
            // Reset licznika
            passed = start + (SysTick->LOAD + 1) - now;
        }
    }
}

void modem_tx_byte(uint8_t b)
{
    // bit startu, bity danych, bit stopu
    uint16_t frame = (b << 1) | (1 << 9);

    // Wyłączenie przerwania
    __disable_irq();
    uint32_t start = SysTick->VAL;

    for (int i = 0; i < 10; i++) {
        pin_write(frame & 1);
        frame >>= 1;
        // Timeout
        wait_cycles(start, (i + 1) * SystemCoreClock / BAUD);
    }

    __enable_irq();
}

void modem_tx_string(const char *text)
{
    while (*text != '\0') {
        modem_tx_byte(*text);
        text++;
    }
}
