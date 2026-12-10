#include "lm35.h"
#include "log.h"
#include "main.h"

#define SAMPLES 16
#define POLL_MS 10
#define ADC_MAX 4095
#define VDDA_MV 3300

extern ADC_HandleTypeDef hadc;

void lm35_init(void)
{
    // Kalibracja zalecana przez ST przed pierwszym pomiarem
    if (HAL_ADCEx_Calibration_Start(&hadc) != HAL_OK) {
        log_printf("lm35: kalibracja ADC nieudana\r\n");
    }
}

// Jeden pomiar ADC, zwraca -1 przy błędzie
static int read_once(uint32_t *raw)
{
    int result = -1;

    if (HAL_ADC_Start(&hadc) != HAL_OK) {
        return -1;
    }
    if (HAL_ADC_PollForConversion(&hadc, POLL_MS) == HAL_OK) {
        *raw = HAL_ADC_GetValue(&hadc);
        result = 0;
    }
    HAL_ADC_Stop(&hadc);
    return result;
}

int lm35_read_uv(int32_t *microvolts)
{
    uint32_t sum = 0;

    for (int i = 0; i < SAMPLES; i++) {
        uint32_t raw;
        if (read_once(&raw) != 0) {
            return -1;
        }
        sum += raw;
    }
    uint32_t average = sum / SAMPLES;

    *microvolts = (int32_t)((uint64_t)average * VDDA_MV * 1000 / ADC_MAX);
    return 0;
}
