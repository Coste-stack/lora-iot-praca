// Diody na nakładce AVT-1615: LED2 (D12 = PA6) świeci, gdy płytka jest dołączona do sieci,
// LED1 (D13 = PA5) świeci w czasie wysyłania ramki. Używa go app.c.
#ifndef LEDS_H
#define LEDS_H

// on = 1 zapala diodę, on = 0 gasi
void leds_set_network(int on);
void leds_set_sending(int on);

#endif
