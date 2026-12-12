#include "adc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// MCP9700-E/TO: pin 1 VDD -> GPIO7; pin 2 VOUT -> GPIO36; pin 3 GND.
// GPIO7 is available on this specific ESP32-PICO-MINI-02 module.
#define SENSOR_POWER_PIN GPIO_NUM_7
// GPIO36 = ADC1 channel 0 on ESP32-PICO-MINI-02.
#define SENSOR_CHANNEL ADC_CHANNEL_7
#define SENSOR_ATTEN ADC_ATTEN_DB_11
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t calibration;

void ADC_Init(void) {
    // Power the MCP9700E continuously from GPIO7, nominally 3.3 V.
    ESP_ERROR_CHECK(gpio_reset_pin(SENSOR_POWER_PIN));
    ESP_ERROR_CHECK(gpio_set_level(SENSOR_POWER_PIN, 1));
    ESP_ERROR_CHECK(gpio_set_direction(SENSOR_POWER_PIN, GPIO_MODE_OUTPUT));
    // Allow the supply and analog output to settle before the first reading.
    vTaskDelay(pdMS_TO_TICKS(20) + 1);

    adc_oneshot_unit_init_cfg_t unit = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_chan_cfg_t channel = {
        .atten = SENSOR_ATTEN, .bitwidth = ADC_BITWIDTH_12
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, SENSOR_CHANNEL, &channel));
    adc_cali_line_fitting_config_t cfg = {
        .unit_id = ADC_UNIT_1, .atten = SENSOR_ATTEN,
        .bitwidth = ADC_BITWIDTH_12, .default_vref = 1100
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&cfg, &calibration));
}

// Task-context only; never call from a hardware ISR.
uint32_t ADC_Sample(void) {
    int raw = 0;
    if (adc_oneshot_read(adc, SENSOR_CHANNEL, &raw) != ESP_OK)
        return ADC_ERROR;
    return (uint32_t)raw;
}

// Convert the raw ADC count to calibrated millivolts.
int32_t ADC_ToMillivolts(uint32_t raw) {
    int mv = 0;
    if (raw > 4095 || adc_cali_raw_to_voltage(calibration, (int)raw, &mv) != ESP_OK)
        return -1;
    return mv;
}
