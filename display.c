#include "display.h"
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

#define DIGIT_COUNT 4
#define SEGMENT_COUNT 8
#define MAX_CHARS 32
#define SCROLL_US 450000LL
// Exact Lab 3 pinout: A B C D E F G DP; D1 D2 D3 D4.
static const uint8_t segmentPins[SEGMENT_COUNT] = {26,25,22,21,13,33,27,32};
static const uint8_t digitPins[DIGIT_COUNT] = {14,8,19,20};
static const uint8_t sevenSeg[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
static portMUX_TYPE displayMux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t pending[MAX_CHARS], pendingLen = 0;
static int64_t changedAt = 0;
static uint8_t frame[DIGIT_COUNT], activeDigit = 0;
static bool fahrenheit = false;
static esp_timer_handle_t displayTimer;

static uint8_t Encode(char c) {
    if (c >= '0' && c <= '9') return sevenSeg[c-'0'];
    switch (c) {
        case 'A': case 'a': return 0x77;
        case 'B': case 'b': return 0x7C;
        case 'C': return 0x39;
        case 'c': return 0x58;
        case 'D': case 'd': return 0x5E;
        case 'E': case 'e': return 0x79;
        case 'F': case 'f': return 0x71;
        case 'H': case 'h': return 0x76;
        case 'L': case 'l': return 0x38;
        case 'N': case 'n': return 0x54;
        case 'O': case 'o': return 0x5C;
        case 'P': case 'p': return 0x73;
        case 'R': case 'r': return 0x50;
        case 'S': case 's': return 0x6D;
        case 'T': case 't': return 0x78;
        case 'U': case 'u': return 0x3E;
        case '-': case '*': return 0x40; // '*' approximated by a dash.
        default: return 0x00;
    }
}

void Display_Init(void) {
    for (int i=0; i<SEGMENT_COUNT; i++) {
        ESP_ERROR_CHECK(gpio_reset_pin(segmentPins[i]));
        gpio_set_level(segmentPins[i], 1);
        ESP_ERROR_CHECK(gpio_set_direction(segmentPins[i], GPIO_MODE_OUTPUT));
    }
    for (int i=0; i<DIGIT_COUNT; i++) {
        ESP_ERROR_CHECK(gpio_reset_pin(digitPins[i]));
        gpio_set_level(digitPins[i], 0);
        ESP_ERROR_CHECK(gpio_set_direction(digitPins[i], GPIO_MODE_OUTPUT));
    }
}

// NULL-terminated text; decimals attach to the previous digit.
// Short strings right-align; longer strings scroll across four digits.
void OutString(char *pt) {
    if (!pt) return;
    uint8_t next[MAX_CHARS] = {0};
    uint8_t len = 0;
    while (*pt) {
        char c = *pt++;
        if (c == '.' && len && !(next[len-1] & 0x80)) {
            next[len-1] |= 0x80;
        } else if (len < MAX_CHARS) {
            next[len++] = (c == '.') ? 0x80 : Encode(c);
        } else break;
    }
    int64_t now = esp_timer_get_time();
    portENTER_CRITICAL(&displayMux);
    if (len != pendingLen || memcmp(next,pending,len) != 0) {
        memcpy(pending,next,len);
        pendingLen = len;
        changedAt = now;
    }
    portEXIT_CRITICAL(&displayMux);
}

// Unsigned decimal, 1-10 digits, with no leading zeroes.
void OutUDec(uint32_t n) {
    char text[11];
    snprintf(text,sizeof(text),"%lu",(unsigned long)n);
    OutString(text);
}

void Display_SetFahrenheit(bool enabled) { fahrenheit = enabled; }

// Fixed point: input 187 -> 18.7; valid input 0-9999.
void OutUFix(uint32_t number) {
    char text[8];
    if (number >= 10000U) { OutString("*.*"); return; }
    snprintf(text,sizeof(text),"%lu.%lu%s",(unsigned long)(number/10U),
             (unsigned long)(number%10U), (fahrenheit && number < 1000U) ? "F" : "");
    OutString(text);
}

// Refresh one digit. Latch an entire display frame at D1 to avoid tearing.
void Display_Refresh(void) {
    if (activeDigit == 0) {
        int64_t now = esp_timer_get_time();
        portENTER_CRITICAL(&displayMux);
        memset(frame,0,sizeof(frame));
        if (pendingLen <= DIGIT_COUNT) {
            memcpy(frame+DIGIT_COUNT-pendingLen,pending,pendingLen);
        } else {
            unsigned offset = (unsigned)((now-changedAt)/SCROLL_US) % (pendingLen-DIGIT_COUNT+1U);
            memcpy(frame,pending+offset,DIGIT_COUNT);
        }
        portEXIT_CRITICAL(&displayMux);
    }
    for (int i=0; i<DIGIT_COUNT; i++) gpio_set_level(digitPins[i],0);
    for (int i=0; i<SEGMENT_COUNT; i++)
        gpio_set_level(segmentPins[i], (frame[activeDigit] & (1U<<i)) ? 0 : 1);
    gpio_set_level(digitPins[activeDigit],1);
    activeDigit = (activeDigit+1U)%DIGIT_COUNT;
}

static void DisplayCallback(void *arg) { (void)arg; Display_Refresh(); }
void Display_StartTimer(void) {
    esp_timer_create_args_t cfg = {
        .callback = DisplayCallback, .dispatch_method = ESP_TIMER_TASK, .name = "display"
    };
    ESP_ERROR_CHECK(esp_timer_create(&cfg,&displayTimer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(displayTimer,1000));
}
