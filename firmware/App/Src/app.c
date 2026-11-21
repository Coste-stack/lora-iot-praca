// Program docelowy: konfiguracja modemu, dołączenie do sieci (join),
// potem co interwał pomiar temperatury i wysłanie ramki. Downlink może zmienić interwał.
// Używa lm35, convert, rak811, uart_line i log. Wywołuje go main.c.
#include "app.h"
#include "convert.h"
#include "lm35.h"
#include "log.h"
#include "main.h"
#include "rak811.h"
#include "secrets.h"
#include "uart_line.h"

#define COMMAND_TIMEOUT_MS 5000
#define JOIN_TIMEOUT_MS 20000
#define CONFIG_RETRY_MS 10000
#define JOIN_WAIT_MIN_S 10
#define JOIN_WAIT_MAX_S 600
#define START_INTERVAL_S 60

// TYMCZASOWO: nakładka AVT-1615 z LM35 nie jest używana, więc zamiast pomiaru wysyłamy
// stałą temperaturę testową 23,48 °C. Po podłączeniu AVT ustawić 0.
#define TEST_MODE 1
#define TEST_CENTI 2348

// Konfiguracja modemu.
// Region jest pierwszy, bo jego zmiana przywraca ustawienia domyślne.
// Nie używamy at+get_config, bo wypisuje klucz aplikacji jawnym tekstem.
static const char *const config_commands[] = {
    "at+set_config=lora:region:EU868",
    "at+set_config=lora:join_mode:0",
    "at+set_config=lora:class:0",
    "at+set_config=lora:dev_eui:" LORA_DEV_EUI,
    "at+set_config=lora:app_eui:" LORA_APP_EUI,
    "at+set_config=lora:app_key:" LORA_APP_KEY,
    "at+set_config=lora:confirm:0",
    "at+set_config=lora:adr:0",
    "at+set_config=lora:dr:3",
};

static uint32_t interval_s = START_INTERVAL_S;

// Wysyła wszystkie komendy konfiguracji. Zwraca 0, gdy każda dała OK, inaczej -1.
static int configure_modem(void)
{
    int count = sizeof config_commands / sizeof config_commands[0];

    for (int i = 0; i < count; i++) {
        if (rak811_command(config_commands[i], COMMAND_TIMEOUT_MS) != 0) {
            return -1;
        }
    }
    return 0;
}

// Próbuje dołączyć do sieci, aż się uda. Przerwa między próbami rośnie: 10, 20, 40... s, najwyżej 600 s.
static void join_network(void)
{
    uint32_t wait_s = JOIN_WAIT_MIN_S;

    while (rak811_join(JOIN_TIMEOUT_MS) != 0) {
        log_printf("join nieudany, ponowienie za %lu s\r\n", (unsigned long)wait_s);
        HAL_Delay(wait_s * 1000);
        wait_s = wait_s * 2;
        if (wait_s > JOIN_WAIT_MAX_S) {
            wait_s = JOIN_WAIT_MAX_S;
        }
    }
    log_printf("join ok\r\n");
}

// Temperatura w setnych °C. Zwraca 0 albo -1, gdy pomiar jest niepoprawny.
static int read_temperature(int16_t *centi)
{
    int32_t microvolts;

    if (TEST_MODE) {
        *centi = TEST_CENTI;
        log_printf("TEST: stala temperatura zamiast pomiaru\r\n");
        return 0;
    }
    if (lm35_read_uv(&microvolts) != 0) {
        log_printf("pomiar odrzucony: blad ADC\r\n");
        return -1;
    }
    if (convert_uv_to_centi(microvolts, centi) != 0) {
        log_printf("pomiar odrzucony: %ld uV poza zakresem 2-150 C\r\n", (long)microvolts);
        return -1;
    }
    log_printf("pomiar %ld uV\r\n", (long)microvolts);
    return 0;
}

// Jeden pomiar i wysłanie ramki. Zwraca -1, gdy wysłanie się nie udało i trzeba ponownie dołączyć do sieci.
// Gdy pomiar jest niepoprawny, nic nie wysyła (bez wymyślonych wartości) i zwraca 0.
static int measure_and_send(void)
{
    int16_t centi;
    char hex[5];
    char downlink[64];
    uint16_t seconds;

    if (read_temperature(&centi) != 0) {
        return 0;
    }
    convert_encode_hex(centi, hex);
    log_printf("temperatura %d setnych C -> ramka %s\r\n", centi, hex);

    // Każdy błąd wysłania traktujemy jak utratę połączenia z siecią
    if (rak811_send(hex, downlink, sizeof downlink) != 0) {
        log_printf("wysylanie nieudane, ponowny join\r\n");
        return -1;
    }
    if (convert_read_interval(downlink, &seconds) == 0) {
        interval_s = seconds;
        log_printf("nowy interwal %lu s\r\n", (unsigned long)interval_s);
    }
    return 0;
}

void app_run(void)
{
    log_printf("app start\r\n");
    lm35_init();
    uart_line_start();

    while (configure_modem() != 0) {
        log_printf("konfiguracja modemu nieudana, ponowienie za 10 s\r\n");
        HAL_Delay(CONFIG_RETRY_MS);
    }

    while (1) {
        join_network();

        // Pomiar co interwał, dopóki wysyłanie działa; po błędzie wracamy do join
        while (1) {
            uint32_t start = HAL_GetTick();
            if (measure_and_send() != 0) {
                break;
            }
            // Interwał liczymy od początku pomiaru, więc czekamy tylko na resztę czasu
            while (HAL_GetTick() - start < interval_s * 1000) {
            }
        }
    }
}
