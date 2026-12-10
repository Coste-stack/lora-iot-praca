#include "leds.h"
#include "main.h"

static void set_led(GPIO_TypeDef *port, uint16_t pin, int on)
{
    if (on) {
        HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    }
}

void leds_set_network(int on)
{
    set_led(LED2_GPIO_Port, LED2_Pin, on);
}

void leds_set_sending(int on)
{
    set_led(LED1_GPIO_Port, LED1_Pin, on);
}
