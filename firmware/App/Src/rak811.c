// Komendy AT modemu RAK811: wysłanie komendy i czekanie na odpowiedź z limitem czasu.
// Każdą komendę i każdą odebraną linię zapisuje w logu (">> " wysłane, "<< " odebrane).
// Używa soft_tx, uart_line i log. Wywołuje go app.c.
#include "rak811.h"
#include "log.h"
#include "main.h"
#include "soft_tx.h"
#include "uart_line.h"

#include <stdio.h>
#include <string.h>

#define LINE_SIZE 128
// Po at+send modem odpowiada dopiero po oknach odbioru RX1 i RX2 (kilka sekund)
#define SEND_TIMEOUT_MS 10000
// Linia at+recv z downlinkiem przychodzi zaraz po OK
#define DOWNLINK_WAIT_MS 1000

// Wysyła komendę zakończoną \r\n i zapisuje ją w logu. Klucza aplikacji nie wypisujemy.
static void transmit(const char *command)
{
    if (strstr(command, "app_key:") != NULL) {
        log_printf(">> at+set_config=lora:app_key:****\r\n");
    } else {
        log_printf(">> %s\r\n", command);
    }
    // Stare linie w buforze nie mogą udawać odpowiedzi na tę komendę
    uart_line_flush();
    soft_tx_string(command);
    soft_tx_string("\r\n");
}

// Czyta linie od modemu, aż przyjdzie linia zaczynająca się od expected (zwraca 0)
// albo ERROR lub minie timeout_ms bez żadnej linii (zwraca -1). Inne linie tylko zapisuje w logu.
static int wait_for(const char *expected, uint32_t timeout_ms)
{
    char line[LINE_SIZE];

    while (1) {
        if (!uart_line_read(line, sizeof line, timeout_ms)) {
            log_printf("brak odpowiedzi\r\n");
            return -1;
        }
        log_printf("<< %s\r\n", line);

        if (strncmp(line, expected, strlen(expected)) == 0) {
            return 0;
        }
        if (strncmp(line, "ERROR", 5) == 0) {
            return -1;
        }
    }
}

int rak811_command(const char *command, uint32_t timeout_ms)
{
    transmit(command);
    return wait_for("OK", timeout_ms);
}

int rak811_join(uint32_t timeout_ms)
{
    transmit("at+join");
    return wait_for("OK Join Success", timeout_ms);
}

int rak811_send(const char *hex, char *downlink, size_t size)
{
    char command[40];

    downlink[0] = '\0';
    snprintf(command, sizeof command, "at+send=lora:2:%s", hex);
    if (rak811_command(command, SEND_TIMEOUT_MS) != 0) {
        return -1;
    }
    if (uart_line_read(downlink, size, DOWNLINK_WAIT_MS)) {
        log_printf("<< %s\r\n", downlink);
    }
    return 0;
}
