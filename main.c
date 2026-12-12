#include "main.h"
#include "adc.h"
#include "display.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include <stdio.h>

#define HEARTBEAT_PIN GPIO_NUM_4

void LabSetup(void) {
    ADC_Init();
    Display_Init();
    Display_SetFahrenheit(true);
    Display_StartTimer();
    ESP_ERROR_CHECK(gpio_reset_pin(HEARTBEAT_PIN));
    ESP_ERROR_CHECK(gpio_set_direction(HEARTBEAT_PIN, GPIO_MODE_OUTPUT));
    gpio_set_level(HEARTBEAT_PIN, 0);
}

// Sample MCP9700E and update the display using tenths of a degree.
bool LabReadTemperature(bool celsius, int32_t *temperature10) {
    static bool heartbeat = false;
    heartbeat = !heartbeat;
    gpio_set_level(HEARTBEAT_PIN, heartbeat);

    uint32_t raw = ADC_Sample();
    int32_t mv = ADC_ToMillivolts(raw);
    if (mv < 0) {
        OutString("Err");
        return false;
    }

    int32_t c10 = mv - 500;
    int32_t n = 9 * c10;
    int32_t f10 = 320 + (n >= 0 ? n + 2 : n - 2) / 5;
    int32_t t = celsius ? c10 : f10;
    *temperature10 = t;

    if (!celsius && t >= 0) {
        OutUFix((uint32_t)t);
    } else {
        // Fit the sign, digits and optional unit into four positions.
        char text[16];
        unsigned long a = (unsigned long)(t < 0 ? -t : t);
        const char *unit = (a < (t < 0 ? 100UL : 1000UL))
                           ? (celsius ? "C" : "F") : "";
        snprintf(text, sizeof(text), "%s%lu.%lu%s",
                 t < 0 ? "-" : "", a / 10, a % 10, unit);
        OutString(text);
    }
    return true;
}
