/* Wzór pliku z kluczami: skopiować jako secrets.h i wpisać wartości z TTN (secrets.h jest poza repo).
 * Używa go app.c: klucze OTAA przy LORA_ABP 0, klucze ABP przy LORA_ABP 1. */
#ifndef SECRETS_H
#define SECRETS_H

// OTAA: urządzenie OTAA w TTN
#define LORA_DEV_EUI "0000000000000000"
#define LORA_APP_EUI "0000000000000000"
#define LORA_APP_KEY "00000000000000000000000000000000"

// ABP: urządzenie ABP w TTN; te same wartości wpisuje się w ChirpStack (zakładka Activation)
#define LORA_DEV_ADDR "00000000"
#define LORA_NWKS_KEY "00000000000000000000000000000000"
#define LORA_APPS_KEY "00000000000000000000000000000000"

#endif
