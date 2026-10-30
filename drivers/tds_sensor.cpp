#include "tds_sensor.h"
#include "../config/settings.h"

TDSSensor::TDSSensor(uint8_t pin) {
    _pin = pin;
}

void TDSSensor::begin() {
    pinMode(_pin, INPUT);
    analogSetPinAttenuation(_pin, ADC_11db);
}

float TDSSensor::readVoltage() {
    const int samples = 30;
    uint32_t totalMv = 0;

    for (int i = 0; i < samples; i++) {
        totalMv += analogReadMilliVolts(_pin);
        delay(10);
    }

    _lastMv = totalMv / (float)samples;
    return _lastMv / 1000.0f;
}

bool TDSSensor::isSaturated() const {
    return _lastMv >= EC_SAT_MV;
}

float TDSSensor::readTdsPpm(float temperature) {
    const float voltage = readVoltage();

    float t = temperature;
    if (t < 0.0f || t > 60.0f)
    {
        t = 25.0f;
    }

    const float compensationCoefficient = 1.0f + 0.02f * (t - 25.0f);
    const float v = voltage / compensationCoefficient;
    float ppm =
        (133.42f * v * v * v
        - 255.86f * v * v
        + 857.39f * v)
        * 0.5f;
    if (ppm < 0.0f)
    {
        ppm = 0.0f;
    }

    _inRange = _lastMv >= 50.0f
        && _lastMv < TDS_VALID_MAX_MV
        && ppm <= TDS_VALID_MAX_PPM;
    return ppm;
}

float TDSSensor::readEcMs(float temperature) {
    readVoltage();
    return readEcFromLast(temperature);
}

float TDSSensor::readEcFromLast(float temperature) {
    float t = temperature;
    if (t < 0.0f || t > 40.0f)
    {
        t = 25.0f;
    }

    float rawEc = 1000.0f * _lastMv / EC_RES2 / EC_REF * EC_KVALUE;
    float ec = rawEc * EC_KVALUE;
    return ec / (1.0f + 0.0185f * (t - 25.0f));
}

float TDSSensor::readSalinityPpt(float temperature) {
    return readEcMs(temperature) * EC_TO_PPT;
}
