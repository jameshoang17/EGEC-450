
#include "Piano.h"
#include "Hardware.h"
#include "driver/gpio.h"

void Piano_Init(void) {
  gpio_config_t cfg = {0};

  cfg.pin_bit_mask = (1ULL << PIANO_PIN_C4) |
                     (1ULL << PIANO_PIN_E4) |
                     (1ULL << PIANO_PIN_G4);

  cfg.mode = GPIO_MODE_INPUT;

  cfg.pull_up_en = GPIO_PULLUP_DISABLE;
  cfg.pull_down_en = GPIO_PULLDOWN_ENABLE;

  cfg.intr_type = GPIO_INTR_DISABLE;

  gpio_config(&cfg);
}

uint8_t Piano_In(void) {
  if (gpio_get_level((gpio_num_t)PIANO_PIN_C4) == 1) return 1;
  if (gpio_get_level((gpio_num_t)PIANO_PIN_E4) == 1) return 2;
  if (gpio_get_level((gpio_num_t)PIANO_PIN_G4) == 1) return 3;

  return 0;  // No buttons pressed
}
