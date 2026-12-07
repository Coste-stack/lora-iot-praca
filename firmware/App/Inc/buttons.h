// Przyciski S1 (D3 = PB3) i S2 (D2 = PA10) na nakładce AVT-1615. Każdy ma rezystor 10 kΩ do +5 V,
// wciśnięcie zwiera pin do masy. S3 i S4 są na liniach modemu, więc ich nie obsługujemy. Używa go app.c.
#ifndef BUTTONS_H
#define BUTTONS_H

#define BUTTON_NONE 0
// S1: pomiar i wysłanie ramki od razu
#define BUTTON_SEND 1
// S2: ponowne dołączenie do sieci (join)
#define BUTTON_JOIN 2

// Sprawdza oba przyciski. Gdy któryś jest wciśnięty, czeka na jego puszczenie i zwraca jego numer,
// inaczej od razu zwraca BUTTON_NONE.
int buttons_read(void);

#endif
