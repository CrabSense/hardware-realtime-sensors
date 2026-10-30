#pragma once

#include <Arduino.h>

#include "../config/pins.h"

enum AlertLevel {
    NORMAL,
    WARNING,
    DANGER,
    SENSOR_ERROR
};

class AlertLED {
public:
    void begin() {
        pinMode(LED_RED, OUTPUT);
        pinMode(LED_YELLOW, OUTPUT);
        pinMode(LED_GREEN, OUTPUT);
        allOff();
    }

    void allOff() {
        digitalWrite(LED_RED, LOW);
        digitalWrite(LED_YELLOW, LOW);
        digitalWrite(LED_GREEN, LOW);
    }

    void setLevel(AlertLevel level) {
        allOff();

        switch (level) {
            case NORMAL:
                digitalWrite(LED_GREEN, HIGH);
                break;

            case WARNING:
                digitalWrite(LED_YELLOW, HIGH);
                break;

            case DANGER:
                digitalWrite(LED_RED, HIGH);
                break;

            case SENSOR_ERROR:
                digitalWrite(LED_RED, HIGH);
                digitalWrite(LED_YELLOW, HIGH);
                break;
        }
    }
};
