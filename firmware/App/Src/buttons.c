#include "buttons.h"
#include "main.h"

// Czas, po którym drgania styków ustają
#define DEBOUNCE_MS 30

// Wciśnięty przycisk daje stan niski
static int is_down(GPIO_TypeDef *port, uint16_t pin)
{
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET;
}

// Zwraca 1 po wciśnięciu i puszczeniu przycisku.
static int was_pressed(GPIO_TypeDef *port, uint16_t pin)
{
    if (!is_down(port, pin)) {
        return 0;
    }
    // Ponowny odczyt po chwili odrzuca drgania styków
    HAL_Delay(DEBOUNCE_MS);
    if (!is_down(port, pin)) {
        return 0;
    }
    // Jedno wciśnięcie daje jedną akcję
    while (is_down(port, pin)) {
    }
    // Styki drgają też przy puszczaniu
    HAL_Delay(DEBOUNCE_MS);
    return 1;
}

int buttons_read(void)
{
    if (was_pressed(BUTTON_S1_GPIO_Port, BUTTON_S1_Pin)) {
        return BUTTON_SEND;
    }
    if (was_pressed(BUTTON_S2_GPIO_Port, BUTTON_S2_Pin)) {
        return BUTTON_JOIN;
    }
    return BUTTON_NONE;
}
