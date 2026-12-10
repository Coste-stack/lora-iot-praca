# Aplikacja komunikacji bezprzewodowej w IoT

Kod do pracy inżynierskiej. Płytka STM32 Nucleo z modułem LoRa RAK811 mierzy temperaturę i wysyła ją przez LoRaWAN.
Ramki odbierają dwie bramy: jedna przekazuje je do The Things Network, a druga do ChirpStack.
Aplikacja Node-RED odbiera dane z obu sieci, zapisuje je w InfluxDB i pokazuje na wykresach.

## Katalogi

- `firmware/` – program płytki Nucleo-F072RB w języku C (projekt STM32CubeMX). Własny kod jest w `firmware/App/`.
- `nodered/` – aplikacja Node-RED, baza InfluxDB i serwer ChirpStack uruchamiane w Dockerze.
- `nodered/chirpstack/` – konfiguracja ChirpStack.
- `nodered/zapytania/` – zapytanie Flux użyte do analizy testów komunikacji.

## Firmware

1. Skopiować `firmware/App/Inc/secrets.example.h` jako `secrets.h` i wpisać klucze urządzenia z konsoli TTN.
2. Otworzyć folder `firmware` w VS Code z rozszerzeniem STM32Cube i zbudować projekt (preset Debug).
3. Skopiować plik `firmware/build/Debug/firmware.bin` na dysk płytki (NODE_F072RB).

Log programu jest na porcie COM płytki (115200 8N1).

## Aplikacja

1. Skopiować `.env.example` jako `.env` i uzupełnić dane TTN.
2. Uruchomić z katalogu głównego:

   ```
   docker compose -f nodered/docker-compose.yml up -d --build
   ```

3. Adresy:
   - interfejs aplikacji: http://localhost:1880/dashboard
   - edytor Node-RED: http://localhost:1880
   - InfluxDB: http://localhost:8086
   - ChirpStack: http://localhost:8080

Brama ChirpStack wysyła pakiety na port UDP 1700 komputera, więc zapora musi go przepuszczać.
