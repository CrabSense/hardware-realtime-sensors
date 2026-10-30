#pragma once

#include <Arduino.h>
#include <Adafruit_MAX31865.h>

class TemperatureSensor {
public:
    TemperatureSensor();

    bool begin();
    float readTemperature();
    float lastRtdOhm() const { return _rtdOhm; }
    uint8_t lastFault() const { return _fault; }

private:
    Adafruit_MAX31865 max31865;
    float _rtdOhm = 0;
    uint8_t _fault = 0;
};