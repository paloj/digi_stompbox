#include <Arduino.h>

namespace {
// WeAct 64-pin F405 CoreBoard: blue user LED, active HIGH.
constexpr uint32_t kLedPin = PB2;
uint32_t lastBlink = 0;
uint32_t lastHello = 0;
bool ledOn = false;
}

void setup() {
    digitalWrite(kLedPin, LOW);
    pinMode(kLedPin, OUTPUT);
    Serial.begin(115200); // USB CDC, enabled in platformio.ini.
    // Do not wait for a host: the LED must also blink without a serial monitor.
}

void loop() {
    const uint32_t now = millis();
    if (now - lastBlink >= 500) {
        lastBlink = now;
        ledOn = !ledOn;
        digitalWrite(kLedPin, ledOn ? HIGH : LOW);
    }
    if (now - lastHello >= 1000) {
        lastHello = now;
        if (Serial) {
            Serial.print("Hello World from WeAct STM32F405! uptime_ms=");
            Serial.println(now);
        }
    }
}
