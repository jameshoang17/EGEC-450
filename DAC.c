#include "DAC.h"
#include "Hardware.h"
#include "driver/gpio.h"
#include "soc/gpio_struct.h"
#include "esp_attr.h"

#define GPIO_BIT(pin) (1UL << (pin))
#define DAC_MASK (GPIO_BIT(DAC_PIN_D0) | GPIO_BIT(DAC_PIN_D1) | \
                  GPIO_BIT(DAC_PIN_D2) | GPIO_BIT(DAC_PIN_D3))

void DAC_Init(void) {
  gpio_config_t cfg = {0};
  cfg.pin_bit_mask = (uint64_t)DAC_MASK;
  cfg.mode = GPIO_MODE_OUTPUT;
  cfg.pull_up_en = GPIO_PULLUP_DISABLE;
  cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
  cfg.intr_type = GPIO_INTR_DISABLE;
  gpio_config(&cfg);
  DAC_Out(0);
}

void IRAM_ATTR DAC_Out(uint8_t value) {
  value &= 0x0F;
  uint32_t set_mask =
      ((value & 0x01U) ? GPIO_BIT(DAC_PIN_D0) : 0U) |
      ((value & 0x02U) ? GPIO_BIT(DAC_PIN_D1) : 0U) |
      ((value & 0x04U) ? GPIO_BIT(DAC_PIN_D2) : 0U) |
      ((value & 0x08U) ? GPIO_BIT(DAC_PIN_D3) : 0U);

  GPIO.out_w1tc = DAC_MASK;
  GPIO.out_w1ts = set_mask;
}
