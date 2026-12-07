// Odczyt przycisków S1 i S2 z nakładki AVT-1615 z eliminacją drgań styków.
// Piny ustawia CubeMX (main.c) jako wejścia bez podciągania, bo rezystory są na nakładce. Wywołuje go app.c.
#include "buttons.h"
#include "main.h"

// Styki drgają po wciśnięciu i puszczeniu zwykle krócej niż 10 ms, więc 30 ms wystarcza z zapasem
#define DEBOUNCE_MS 30

// Wciśnięty przycisk zwiera pin do masy, więc odczytujemy stan niski
static int is_down(GPIO_TypeDef *port, uint16_t pin)
{
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET;
}

// Zwraca 1, gdy przycisk był wciśnięty (po jego puszczeniu), albo 0, gdy nie był.
static int was_pressed(GPIO_TypeDef *port, uint16_t pin)
{
    if (!is_down(port, pin)) {
        return 0;
    }
    // Sprawdzamy jeszcze raz po chwili, żeby pojedyncze drgnięcie styku nie liczyło się jak wciśnięcie
    HAL_Delay(DEBOUNCE_MS);
    if (!is_down(port, pin)) {
        return 0;
    }
    // Czekamy na puszczenie, żeby jedno wciśnięcie dało jedną akcję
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
