#include "app.h"
#include "buttons.h"
#include "convert.h"
#include "leds.h"
#include "lm35.h"
#include "log.h"
#include "main.h"
#include "rak811.h"
#include "secrets.h"
#include "modem_rx.h"

#define COMMAND_TIMEOUT_MS 5000
#define JOIN_TIMEOUT_MS 20000
#define CONFIG_RETRY_MS 10000
#define JOIN_WAIT_MIN_S 10
#define JOIN_WAIT_MAX_S 600
#define START_INTERVAL_S 60
// Minimalna przerwa między ramkami
#define MIN_SEND_GAP_S 20

// Testowa temperatura
#define TEST_MODE 0
#define TEST_C 2348

#define LORA_ABP 1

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

static int read_temperature(int16_t *centi)
{
    int32_t microvolts;

    if (TEST_MODE) {
        *centi = TEST_C;
        log_printf("pomiar: TEST, stala temperatura %d.%02d C\r\n", *centi / 100, *centi % 100);
        return 0;
    }
    if (lm35_read_uv(&microvolts) != 0) {
        log_printf("pomiar odrzucony: blad ADC\r\n");
        return -1;
    }
    if (convert_uv_to_c(microvolts, centi) != 0) {
        log_printf("pomiar odrzucony: %ld uV poza zakresem 2-150 C\r\n", (long)microvolts);
        return -1;
    }
    log_printf("pomiar: %ld.%03ld mV = %d.%02d C\r\n", (long)(microvolts / 1000), (long)(microvolts % 1000),
               *centi / 100, *centi % 100);
    return 0;
}

static void handle_downlink(const char *line)
{
    struct downlink down;

    if (convert_read_downlink(line, &down) != 0) {
        log_printf("<< %s\r\n", line);
        return;
    }
    log_printf("downlink: RSSI %d dBm, SNR %d dB, ", down.rssi, down.snr);
    if (down.length == 0) {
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

    leds_set_sending(1);
    result = rak811_send(hex, downlink, sizeof downlink);
    leds_set_sending(0);

    if (result != 0) {
        log_printf("wysylanie nieudane, ponowny join\r\n");
        return -1;
    }
    if (downlink[0] != '\0') {
        handle_downlink(downlink);
    }
    return 0;
}

static int wait_for_next_send(uint32_t start)
{
    while (HAL_GetTick() - start < interval_s * 1000) {
        int button = buttons_read();

        if (button == BUTTON_JOIN) {
            log_printf("S2: ponowny join\r\n");
            return BUTTON_JOIN;
        }
        if (button == BUTTON_SEND) {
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
    modem_rx_start();

    while (configure_modem() != 0) {
        log_printf("konfiguracja modemu nieudana, ponowienie za 10 s\r\n");
        HAL_Delay(CONFIG_RETRY_MS);
    }

    while (1) {
        join_network();

        while (1) {
            uint32_t start = HAL_GetTick();
            if (measure_and_send() != 0) {
                break;
            }
            if (wait_for_next_send(start) == BUTTON_JOIN) {
                break;
            }
        }
    }
}
