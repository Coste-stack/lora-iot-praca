// Diody LED1 i LED2 z nakładki AVT-1615. Anoda diody jest na +5 V, katoda przez 1 kΩ na pinie,
// więc dioda świeci przy stanie niskim. Piny ustawia CubeMX (main.c). Wywołuje go app.c.
// PA6 (LED2) to otwarty dren: w stanie wysokim pin jest odłączony i dioda gaśnie całkowicie.
// PA5 (LED1) steruje też zieloną diodą LD2 na Nucleo i jest push-pull, więc w stanie wysokim
// (3,3 V) LED1 może słabo się żarzyć, tak jak LED3 i LED4 na liniach modemu.
#include "leds.h"
#include "main.h"

// Stan niski zapala diodę, stan wysoki ją gasi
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
