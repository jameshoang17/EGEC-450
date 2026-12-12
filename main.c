#include "main.h"
#include "adc.h"
#include "display.h"
#include <stdbool.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// 1: ADC test, 2: raw ADC display, 3: on-demand temperature,
// 4: final periodic sampling, 5: display driver test.
#define LAB_MODE 4
#define HEARTBEAT_PIN GPIO_NUM_4
#define SAMPLE_PERIOD_US 100000ULL
#define VISIBLE_HEARTBEAT 1 // 0: pulse at entry/exit per lab; 1: visible toggle per sample.

// MCP9700-E/TO nominal transfer function (Microchip DS20001942):
// Vout = 500 mV + (10 mV/C)*T_C. GPIO7 supplies sensor power in ADC_Init().
// Nominal coefficients; use measured calibration points for higher accuracy.
#define SENSOR_ZERO_MV 500
#define SENSOR_MV_PER_C 10

// Optional direct two-point raw ADC -> tenths of Fahrenheit calibration.
// Enter your own measured raw counts and reference temperatures first.
#define USE_RAW_CALIBRATION 0
#define CAL_RAW_1 0
#define CAL_RAW_2 0
#define CAL_F10_1 0
#define CAL_F10_2 0
#if USE_RAW_CALIBRATION && (CAL_RAW_1 == CAL_RAW_2)
#error "Enter two distinct measured ADC calibration counts"
#endif

static uint32_t mailbox = 0;
static bool mailboxFlag = false;
static uint32_t overwrittenSamples = 0;
static portMUX_TYPE mailboxMux = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t sampleTimer;
static int64_t nextForegroundSample = 0;
static bool heartbeatLevel = false;

// Input: raw ADC sample; output: Fahrenheit * 10 (integer fixed point).
// UINT32_MAX indicates an invalid or unsupported negative temperature.
uint32_t ConvertToF10(uint32_t raw) {
    if (raw > 4095U) return ADC_ERROR;
#if USE_RAW_CALIBRATION
    int64_t numerator = ((int64_t)raw-CAL_RAW_1)*(CAL_F10_2-CAL_F10_1);
    int64_t denominator = (int64_t)CAL_RAW_2-CAL_RAW_1;
    if (denominator < 0) { denominator = -denominator; numerator = -numerator; }
    int64_t f10 = CAL_F10_1 + (numerator >= 0 ? numerator+denominator/2 : numerator-denominator/2)/denominator;
#else
    int32_t mv = ADC_ToMillivolts(raw);
    if (mv < 0) return ADC_ERROR;
    // F*10 = 320 + 18*(mV - sensor offset)/slope(mV/C).
    int64_t numerator = 18LL*(mv-SENSOR_ZERO_MV);
    int64_t f10 = 320 + (numerator >= 0 ? numerator+SENSOR_MV_PER_C/2 : numerator-SENSOR_MV_PER_C/2)/SENSOR_MV_PER_C;
#endif
    if (f10 < 0 || f10 >= UINT32_MAX) return ADC_ERROR;
    return (uint32_t)f10;
}

// Periodic task-context callback, NOT a hardware ISR.
static void SampleCallback(void *arg) {
    (void)arg;
    heartbeatLevel = !heartbeatLevel;
    gpio_set_level(HEARTBEAT_PIN,heartbeatLevel);
    uint32_t raw = ADC_Sample();
    portENTER_CRITICAL(&mailboxMux);
    if (mailboxFlag) overwrittenSamples++;
    mailbox = raw;
    mailboxFlag = true;
    portEXIT_CRITICAL(&mailboxMux);
#if !VISIBLE_HEARTBEAT
    heartbeatLevel = !heartbeatLevel;
    gpio_set_level(HEARTBEAT_PIN,heartbeatLevel);
#endif
}

static void StartSampleTimer(void) {
    esp_timer_create_args_t cfg = {
        .callback = SampleCallback, .dispatch_method = ESP_TIMER_TASK, .name = "adc_10hz"
    };
    ESP_ERROR_CHECK(esp_timer_create(&cfg,&sampleTimer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(sampleTimer,SAMPLE_PERIOD_US));
}

static void ShowTemperature(uint32_t raw) {
    uint32_t f10 = ConvertToF10(raw);
    if (f10 == ADC_ERROR) { OutString("Err"); return; }
    OutUFix(f10);
}

static void PrintSample(uint32_t raw) {
    if (raw == ADC_ERROR) { printf("ADC read failed\n"); return; }
    int32_t mv = ADC_ToMillivolts(raw);
    uint32_t f10 = ConvertToF10(raw);
    printf("ADC=%lu, mV=%ld",(unsigned long)raw,(long)mv);
    if (f10 != ADC_ERROR) printf(", T=%lu.%lu F",(unsigned long)(f10/10),(unsigned long)(f10%10));
    printf("\n");
}

void LabSetup(void) {
#if LAB_MODE != 5
    ADC_Init();
#endif
#if LAB_MODE != 1
    Display_Init();
    OutString("----");
#endif
#if LAB_MODE == 3 || LAB_MODE == 4
    Display_SetFahrenheit(true);
#endif
#if LAB_MODE == 4
    ESP_ERROR_CHECK(gpio_reset_pin(HEARTBEAT_PIN));
    gpio_set_level(HEARTBEAT_PIN,0);
    ESP_ERROR_CHECK(gpio_set_direction(HEARTBEAT_PIN,GPIO_MODE_OUTPUT));
    Display_StartTimer();
    StartSampleTimer();
#endif
}

void LabLoop(void) {
#if LAB_MODE == 4
    uint32_t raw = 0;
    uint32_t lost = 0;
    bool newData;
    portENTER_CRITICAL(&mailboxMux);
    newData = mailboxFlag;
    if (newData) {
        raw = mailbox;
        mailboxFlag = false;
        lost = overwrittenSamples;
    }
    portEXIT_CRITICAL(&mailboxMux);
    if (newData) {
        ShowTemperature(raw);
        PrintSample(raw);
        if (lost) printf("Mailbox overwrites=%lu\n",(unsigned long)lost);
    }
#elif LAB_MODE == 1 || LAB_MODE == 2 || LAB_MODE == 3
    int64_t now = esp_timer_get_time();
    if (now >= nextForegroundSample) {
        nextForegroundSample = now + 500000;
        uint32_t raw = ADC_Sample();
        PrintSample(raw);
#if LAB_MODE == 2
        if (raw == ADC_ERROR) OutString("Err"); else OutUDec(raw);
#elif LAB_MODE == 3
        ShowTemperature(raw);
#endif
    }
#if LAB_MODE != 1
    Display_Refresh(); // polling, no periodic timer in these test programs.
#endif
#elif LAB_MODE == 5
    static unsigned step = 0;
    int64_t now = esp_timer_get_time();
    if (now >= nextForegroundSample) {
        nextForegroundSample = now+4000000;
        switch (step++ % 9U) {
            case 0: OutString("AbCd"); break;
            case 1: OutUDec(187); break;
            case 2: OutUDec(UINT32_MAX); break;
            case 3: OutUFix(0); break;
            case 4: OutUFix(1); break;
            case 5: OutUFix(999); break;
            case 6: OutUFix(1000); break;
            case 7: OutUFix(9999); break;
            case 8: OutUFix(10000); break;
        }
    }
    Display_Refresh();
#endif
    vTaskDelay(1);
}
