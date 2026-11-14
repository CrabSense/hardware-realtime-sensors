#pragma once

#include "../drivers/temperature_sensor.h"
#include "../drivers/ph_sensor.h"
#include "../drivers/tds_sensor.h"

struct SensorData {
    float temperature;
    float ph;
    float tdsPpm;
    float tdsPpt;
    float phMilliVolts;
    float tdsMilliVolts;
    float ecMs;
    bool salinitySaturated;
    bool tdsInRange;
    float rtdOhm;
    uint8_t rtdFault;
    bool temperatureValid;
    bool phValid;
    bool salinityValid;
};

class SensorManager {
public:
    SensorManager();

    void begin();
    SensorData read();

private:
    bool temperatureReady = false;
    TemperatureSensor temperatureSensor;
    PHSensor phSensor;
    TDSSensor tdsSensor;
};