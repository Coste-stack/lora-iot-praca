// Program docelowy: konfiguracja modemu, dołączenie do sieci (join),
// potem co interwał pomiar temperatury i wysłanie ramki. Downlink może zmienić interwał.
// Przycisk S1 wysyła ramkę od razu, S2 każe ponownie dołączyć do sieci. Diody pokazują stan.
// Używa lm35, convert, rak811, uart_line, buttons, leds i log. Wywołuje go main.c.
#include "app.h"
#include "buttons.h"
#include "convert.h"
#include "leds.h"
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
// Najkrótsza przerwa między wysłaniami po wciśnięciu S1. Ramka na SF9 trwa w eterze ok. 165 ms,
// a w paśmie EU868 wolno nadawać przez 1 % czasu, więc po ramce trzeba odczekać ok. 16 s.
#define MIN_SEND_GAP_S 20

// Tryb testowy: 1 = zamiast pomiaru LM35 wysyłamy stałą temperaturę 23,48 °C,
// gdy nakładka AVT-1615 nie jest podłączona. 0 = prawdziwy pomiar z LM35.
#define TEST_MODE 0
#define TEST_CENTI 2348

// Sposób dołączenia do sieci: 0 = OTAA (klucz sesji powstaje przy join, zna go tylko TTN),
// 1 = ABP (klucze sesji wpisane na stałe w modem, TTN i ChirpStack, więc obie sieci odczytają ramkę).
#define LORA_ABP 1

// Konfiguracja modemu.
// Region jest pierwszy, bo jego zmiana przywraca ustawienia domyślne.
// Nie używamy at+get_config, bo wypisuje klucze jawnym tekstem.
static const char *const config_commands[] = {
    "at+set_config=lora:region:EU868",
#if LORA_ABP
    "at+set_config=lora:join_mode:1",
    "at+set_config=lora:class:0",
    "at+set_config=lora:dev_addr:" LORA_DEV_ADDR,
    "at+set_config=lora:nwks_key:" LORA_NWKS_KEY,
    "at+set_config=lora:apps_key:" LORA_APPS_KEY,
#else
    "at+set_config=lora:join_mode:0",
    "at+set_config=lora:class:0",
    "at+set_config=lora:dev_eui:" LORA_DEV_EUI,
    "at+set_config=lora:app_eui:" LORA_APP_EUI,
    "at+set_config=lora:app_key:" LORA_APP_KEY,
#endif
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

// Czeka wait_s sekund przed kolejną próbą join i w tym czasie sprawdza przyciski.
// S2 kończy czekanie od razu. S1 nic nie wysyła, bo bez sieci nie ma dokąd.
static void wait_before_join(uint32_t wait_s)
{
    uint32_t start = HAL_GetTick();

    while (HAL_GetTick() - start < wait_s * 1000) {
        int button = buttons_read();

        if (button == BUTTON_JOIN) {
            log_printf("S2: join teraz\r\n");
            return;
        }
        if (button == BUTTON_SEND) {
            log_printf("S1: brak sieci, najpierw join\r\n");
        }
    }
}

// Próbuje dołączyć do sieci, aż się uda. Przerwa między próbami rośnie: 10, 20, 40... s, najwyżej 600 s.
static void join_network(void)
{
    uint32_t wait_s = JOIN_WAIT_MIN_S;

    leds_set_network(0);
    while (rak811_join(JOIN_TIMEOUT_MS) != 0) {
        log_printf("join nieudany, ponowienie za %lu s\r\n", (unsigned long)wait_s);
        wait_before_join(wait_s);
        wait_s = wait_s * 2;
        if (wait_s > JOIN_WAIT_MAX_S) {
            wait_s = JOIN_WAIT_MAX_S;
        }
    }
    log_printf("join ok\r\n");
    leds_set_network(1);
}

// Temperatura w setnych °C. Zwraca 0 albo -1, gdy pomiar jest niepoprawny.
static int read_temperature(int16_t *centi)
{
    int32_t microvolts;

    if (TEST_MODE) {
        *centi = TEST_CENTI;
        log_printf("pomiar: TEST, stala temperatura %d.%02d C\r\n", *centi / 100, *centi % 100);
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
    // Napięcie w mV i temperatura w °C z miejscami po przecinku, bez liczb zmiennoprzecinkowych
    log_printf("pomiar: %ld.%03ld mV = %d.%02d C\r\n", (long)(microvolts / 1000), (long)(microvolts % 1000),
               *centi / 100, *centi % 100);
    return 0;
}

// Zapisuje downlink w logu i, gdy to poprawny interwał (FPort 2, jeden bajt 20–255 s), ustawia go.
static void handle_downlink(const char *line)
{
    struct downlink down;

    if (convert_read_downlink(line, &down) != 0) {
        log_printf("<< %s\r\n", line);
        return;
    }
    log_printf("downlink: RSSI %d dBm, SNR %d dB, ", down.rssi, down.snr);
    if (down.length == 0) {
        // Sieć wysłała tylko swoje komendy (MAC), bez danych aplikacji
        log_printf("brak danych\r\n");
    } else if (down.port != DOWNLINK_PORT || down.length != 1) {
        log_printf("nieznane dane (FPort %d, %d B)\r\n", down.port, down.length);
    } else if (down.value < INTERVAL_MIN_S || down.value > INTERVAL_MAX_S) {
        log_printf("interwal %u s (odrzucony, dozwolone %d-%d s)\r\n", down.value, INTERVAL_MIN_S, INTERVAL_MAX_S);
    } else {
        interval_s = down.value;
        log_printf("interwal %u s (przyjety)\r\n", down.value);
    }
}

// Jeden pomiar i wysłanie ramki. Zwraca -1, gdy wysłanie się nie udało i trzeba ponownie dołączyć do sieci.
// Gdy pomiar jest niepoprawny, nic nie wysyła (bez wymyślonych wartości) i zwraca 0.
static int measure_and_send(void)
{
    int16_t centi;
    char hex[5];
    char downlink[64];
    int result;

    if (read_temperature(&centi) != 0) {
        return 0;
    }
    convert_encode_hex(centi, hex);

    // LED1 świeci, dopóki modem nie odpowie (do 10 s); w tym czasie przyciski nie działają
    leds_set_sending(1);
    result = rak811_send(hex, downlink, sizeof downlink);
    leds_set_sending(0);

    // Każdy błąd wysłania traktujemy jak utratę połączenia z siecią
    if (result != 0) {
        log_printf("wysylanie nieudane, ponowny join\r\n");
        return -1;
    }
    if (downlink[0] != '\0') {
        handle_downlink(downlink);
    }
    return 0;
}

// Czeka, aż minie interwał liczony od start (początku pomiaru), i w tym czasie sprawdza przyciski.
// Zwraca BUTTON_SEND po wciśnięciu S1, BUTTON_JOIN po wciśnięciu S2, BUTTON_NONE po upływie interwału.
static int wait_for_next_send(uint32_t start)
{
    while (HAL_GetTick() - start < interval_s * 1000) {
        int button = buttons_read();

        if (button == BUTTON_JOIN) {
            log_printf("S2: ponowny join\r\n");
            return BUTTON_JOIN;
        }
        if (button == BUTTON_SEND) {
            // Za wcześnie wysłana ramka przekroczyłaby limit czasu nadawania
            if (HAL_GetTick() - start < MIN_SEND_GAP_S * 1000) {
                log_printf("S1: za wczesnie, od wyslania musi minac %d s\r\n", MIN_SEND_GAP_S);
            } else {
                log_printf("S1: wysylanie teraz\r\n");
                return BUTTON_SEND;
            }
        }
    }
    return BUTTON_NONE;
}

void app_run(void)
{
    log_printf("app start, tryb %s\r\n", LORA_ABP ? "ABP" : "OTAA");
    lm35_init();
    uart_line_start();

    while (configure_modem() != 0) {
        log_printf("konfiguracja modemu nieudana, ponowienie za 10 s\r\n");
        HAL_Delay(CONFIG_RETRY_MS);
    }

    while (1) {
        join_network();

        // Pomiar co interwał, dopóki wysyłanie działa; po błędzie albo po S2 wracamy do join
        while (1) {
            uint32_t start = HAL_GetTick();
            if (measure_and_send() != 0) {
                break;
            }
            // Interwał liczymy od początku pomiaru, więc czekamy tylko na resztę czasu
            if (wait_for_next_send(start) == BUTTON_JOIN) {
                break;
            }
        }
    }
}
