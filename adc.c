#include "adc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SENSOR_POWER_PIN GPIO_NUM_7
#define SENSOR_CHANNEL ADC_CHANNEL_7  // GPIO35, ADC1
#define SENSOR_ATTEN ADC_ATTEN_DB_11

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t calibration;

void ADC_Init(void) {
    ESP_ERROR_CHECK(gpio_reset_pin(SENSOR_POWER_PIN));
    ESP_ERROR_CHECK(gpio_set_direction(SENSOR_POWER_PIN, GPIO_MODE_OUTPUT));
    gpio_set_level(SENSOR_POWER_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(20) + 1);

    adc_oneshot_unit_init_cfg_t unit = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_chan_cfg_t channel = {
        .atten = SENSOR_ATTEN,
        .bitwidth = ADC_BITWIDTH_12
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, SENSOR_CHANNEL, &channel));

    adc_cali_line_fitting_config_t cfg = {
        .unit_id = ADC_UNIT_1,
        .atten = SENSOR_ATTEN,
        .bitwidth = ADC_BITWIDTH_12,
        .default_vref = 1100
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&cfg, &calibration));
}

// Read a 12-bit raw ADC sample from task context.
uint32_t ADC_Sample(void) {
    int raw;
    if (adc_oneshot_read(adc, SENSOR_CHANNEL, &raw) != ESP_OK)
        return ADC_ERROR;
    return (uint32_t)raw;
}

// Convert raw ADC counts to calibrated millivolts.
int32_t ADC_ToMillivolts(uint32_t raw) {
    int mv;
    if (raw > 4095 || adc_cali_raw_to_voltage(calibration, (int)raw, &mv) != ESP_OK)
        return -1;
    return mv;
}
