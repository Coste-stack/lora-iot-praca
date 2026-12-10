/*
Kod wzorowany na przykładzie z strony:
https://blog.embeddedexpert.io/emulating-uart-part-2-sending-data/
*/

#ifndef MODEM_TX_H
#define MODEM_TX_H

#include <stdint.h>

void modem_tx_byte(uint8_t b);
void modem_tx_string(const char *text);

#endif
