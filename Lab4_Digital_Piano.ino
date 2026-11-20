#include <Arduino.h>
#include "Piano.h"
#include "Sound.h"

void setup() {
  Serial.begin(115200);
  Piano_Init();
  if (!Sound_Init()) {
    while (true) delay(1000);   // waits for audio timer to initialize
  }
}

void loop() {
  static uint8_t previous_key = 255;
  uint8_t key = Piano_In();

  if (key != previous_key) {
    delay(10);
    if (Piano_In() == key) {
      Sound_Play((piano_note_t)key);  // 0=off, 1=C4, 2=E4, 3=G4
      previous_key = key;
    }
  }
  delay(2);
}
