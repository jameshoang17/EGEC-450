#define DIGIT_COUNT   4
#define SEGMENT_COUNT 8
#define BUTTON_COUNT  4
#define DEBOUNCE_US   30000UL

// A,  B,  C,  D,  E,  F,  G, DP
static const uint8_t segmentPins[SEGMENT_COUNT] = {
  26, 25, 22, 21, 13, 33, 27, 32
};

static const uint8_t digitPins[DIGIT_COUNT] = {
  14, 8, 19, 20   // D1, D2, D3, D4
};

static const uint8_t buttonPins[BUTTON_COUNT] = {
  37, 38, 34, 35  // start, stop, increment, reset
};
enum {BTN_START, BTN_STOP, BTN_INCREMENT, BTN_RESET};
static uint8_t buttonIds[BUTTON_COUNT] = {0, 1, 2, 3};

static const uint8_t sevenSeg[10] = {
  0x3F, // 0
  0x06, // 1
  0x5B, // 2
  0x4F, // 3
  0x66, // 4
  0x6D, // 5
  0x7D, // 6
  0x07, // 7
  0x7F, // 8
  0x6F  // 9
};

static volatile uint32_t elapsedMs = 0;
static volatile bool running = false;
static volatile uint8_t activeDigit = 0;
static volatile uint32_t frameMs = 0;

static uint32_t lastPressUs[BUTTON_COUNT] = {0, 0, 0, 0};
static portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;

static hw_timer_t *displayTimer = NULL;
static hw_timer_t *stopwatchTimer = NULL;

void ARDUINO_ISR_ATTR onStopwatchTimer(void) {
  portENTER_CRITICAL_ISR(&stateMux);
  if (running) {
    elapsedMs = (elapsedMs + 1U) % 10000U;
  }
  portEXIT_CRITICAL_ISR(&stateMux);
}

void ARDUINO_ISR_ATTR onDisplayTimer(void) {
  uint8_t digit = activeDigit;
  if (digit == 0) {
    portENTER_CRITICAL_ISR(&stateMux);
    frameMs = elapsedMs;
    portEXIT_CRITICAL_ISR(&stateMux);
  }
  uint32_t shown = frameMs;
  uint8_t value;
  switch (digit) {
    case 0:  value = (shown / 1000U) % 10U; break;
    case 1:  value = (shown / 100U)  % 10U; break;
    case 2:  value = (shown / 10U)   % 10U; break;
    default: value = shown % 10U;           break;
  }

  uint8_t pattern = sevenSeg[value];
  if (digit == 0) {
    pattern |= 0x80U;  // places the decimal point
  }

  for (uint8_t i = 0; i < DIGIT_COUNT; ++i) {
    digitalWrite(digitPins[i], LOW);
  }

  // LOW -> ON, HIGH -> OFF
  for (uint8_t i = 0; i < SEGMENT_COUNT; ++i) {
    digitalWrite(segmentPins[i],
                 (pattern & (1U << i)) ? LOW : HIGH);
  }

  digitalWrite(digitPins[digit], HIGH);
  activeDigit = (digit + 1U) % DIGIT_COUNT;
}

void ARDUINO_ISR_ATTR onButtonPress(void *arg) {
  uint8_t id = *(uint8_t *)arg;
  if (digitalRead(buttonPins[id]) != LOW) {
    return;
  }
  uint32_t now = micros();
  if (lastPressUs[id] != 0U &&
      (uint32_t)(now - lastPressUs[id]) < DEBOUNCE_US) {
    return;
  }
  lastPressUs[id] = now;

  portENTER_CRITICAL_ISR(&stateMux);
  switch (id) {
    case BTN_START:
      running = true;
      break;
    case BTN_STOP:
      running = false;
      break;
    case BTN_INCREMENT:
      if (!running) {
        elapsedMs = (elapsedMs + 1U) % 10000U;
      }
      break;
    case BTN_RESET:
      running = false;
      elapsedMs = 0;
      break;
    default:
      break;
  }
  portEXIT_CRITICAL_ISR(&stateMux);
}

void setup(void) {
  Serial.begin(115200);

  for (uint8_t i = 0; i < SEGMENT_COUNT; ++i) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], HIGH);
  }
  for (uint8_t i = 0; i < DIGIT_COUNT; ++i) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], LOW);
  }
  for (uint8_t i = 0; i < BUTTON_COUNT; ++i) {
    pinMode(buttonPins[i], INPUT);
    attachInterruptArg(buttonPins[i], onButtonPress,
                       (void *)&buttonIds[i], FALLING);
  }

  displayTimer = timerBegin(1000000);
  stopwatchTimer = timerBegin(1000000);

  timerAttachInterrupt(displayTimer, &onDisplayTimer);
  timerAttachInterrupt(stopwatchTimer, &onStopwatchTimer);

  timerAlarm(displayTimer, 300, true, 0);
  timerAlarm(stopwatchTimer, 1000, true, 0);
}

void loop(void) {
  delay(1000);
}
