// Arduino IDE entry point; all lab logic is implemented in C.
extern "C" {
#include "main.h"
}
void setup() {
  Serial.begin(115200);
  LabSetup();
}
void loop() {
  LabLoop();
}
