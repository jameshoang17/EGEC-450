#define BLYNK_TEMPLATE_ID "TMPL2pJlifpku"
#define BLYNK_TEMPLATE_NAME "Lab 6 Temperature"
#define BLYNK_AUTH_TOKEN "D7ZTYS0du1PmMqekh2ckIWoJTyNhPU5v"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

extern "C" {
#include "main.h"
}

static const char ssid[] = "James's Wifi";
static const char pass[] = "James0825";

static BlynkTimer timer;

static void SendTemperature() {
    int32_t temperature10;

    if (LabReadTemperature(false, &temperature10)) {
        Blynk.virtualWrite(V0, temperature10 / 10.0);
    }
}

void setup() {
    Serial.begin(115200);
    LabSetup();

    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
    timer.setInterval(1000L, SendTemperature);
}

void loop() {
    Blynk.run();
    timer.run();
}