#include "Sound.h"
#include "DAC.h"
#include <stdint.h>
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "esp_err.h"

#define WAVE_SAMPLES 32
static DRAM_ATTR const uint8_t sine_wave[WAVE_SAMPLES] = {
   8, 9,10,12,13,14,14,15,
  15,15,14,14,13,12,10, 9,
   8, 6, 5, 3, 2, 1, 1, 0,
   0, 0, 1, 1, 2, 3, 5, 6
};

static gptimer_handle_t audio_timer = NULL;
static volatile uint8_t wave_index = 0;
static bool timer_running = false;

static bool IRAM_ATTR on_sample_timer(gptimer_handle_t timer,
                                      const gptimer_alarm_event_data_t *event,
                                      void *context) {
  (void)timer;
  (void)event;
  (void)context;
  DAC_Out(sine_wave[wave_index]);
  wave_index = (wave_index + 1U) & (WAVE_SAMPLES - 1U);
  return false; 
}

bool Sound_Init(void) {
  DAC_Init();

  gptimer_config_t config = {0};
  config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  config.direction = GPTIMER_COUNT_UP;
  config.resolution_hz = 1000000;
  if (gptimer_new_timer(&config, &audio_timer) != ESP_OK) return false;

  gptimer_event_callbacks_t callbacks = {0};
  callbacks.on_alarm = on_sample_timer;
  if (gptimer_register_event_callbacks(audio_timer, &callbacks, NULL) != ESP_OK)
    return false;
  if (gptimer_enable(audio_timer) != ESP_OK) return false;
  DAC_Out(0);
  return true;
}

void Sound_Play(piano_note_t note) {
  if (audio_timer == NULL) return;

  if (timer_running) {
    gptimer_stop(audio_timer);
    timer_running = false;
  }
  DAC_Out(0);
  if (note == NOTE_OFF) return;

  uint32_t interval_us;
  switch (note) {
    case NOTE_C4: interval_us = 119; break;
    case NOTE_E4: interval_us =  95; break;
    case NOTE_G4: interval_us =  80; break;
    default: return;
  }

  wave_index = 0;
  gptimer_alarm_config_t alarm = {0};
  alarm.alarm_count = interval_us;
  alarm.reload_count = 0;
  alarm.flags.auto_reload_on_alarm = true;

  if (gptimer_set_raw_count(audio_timer, 0) != ESP_OK) return;
  if (gptimer_set_alarm_action(audio_timer, &alarm) != ESP_OK) return;
  if (gptimer_start(audio_timer) == ESP_OK) timer_running = true;
}
