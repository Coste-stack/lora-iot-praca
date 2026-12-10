#include "rak811.h"
#include "log.h"
#include "main.h"
#include "modem_tx.h"
#include "modem_rx.h"

#include <stdio.h>
#include <string.h>

#define LINE_SIZE 128
// Odpowiedź na at+send przychodzi po oknach odbioru
#define SEND_TIMEOUT_MS 10000
// Downlink przychodzi zaraz po OK
#define DOWNLINK_WAIT_MS 1000

// Wysyła komendę i zapisuje ją w logu bez kluczy
static void transmit(const char *command)
{
    const char *key = strstr(command, "_key:");

    if (key != NULL) {
        // Ukrycie sekretów w logu
        int visible = (int)(key - command) + 5;
        log_printf(">> %.*s****\r\n", visible, command);
    } else {
        log_printf(">> %s\r\n", command);
    }

    modem_rx_flush();
    modem_tx_string(command);
    modem_tx_string("\r\n");
}

static int wait_for(const char *expected, uint32_t timeout_ms)
{
    char line[LINE_SIZE];

    while (1) {
        if (!modem_rx_read(line, sizeof line, timeout_ms)) {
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
    
    // Brak downlinku
    if (!modem_rx_read(downlink, size, DOWNLINK_WAIT_MS)) {
        downlink[0] = '\0';
    }
    return 0;
}
