#include "temperature_sensor.h"
#include "../config/pins.h"

#include <SPI.h>

#define RREF      430.0
#define RNOMINAL  100.0

TemperatureSensor::TemperatureSensor()
    : max31865(MAX31865_CS, &SPI) {}

bool TemperatureSensor::begin() {
    // PT100 2 dây (đỏ + xanh). 3WIRE làm RTD đọc hở → khoảng -242 °C.
    const bool ok = max31865.begin(MAX31865_2WIRE);
    max31865.enable50Hz(true);
    return ok;
}

float TemperatureSensor::readTemperature() {
    const uint16_t rtd = max31865.readRTD();
    _rtdOhm = (rtd / 32768.0f) * RREF;
    _fault = max31865.readFault();
    if (_fault != 0) {
        max31865.clearFault();
    }
    return max31865.temperature(RNOMINAL, RREF);
}