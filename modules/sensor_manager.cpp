#include "sensor_manager.h"
#include "../config/pins.h"
#include "../config/settings.h"
#include <cmath>

SensorManager::SensorManager()
    : phSensor(PH_PIN),
      tdsSensor(TDS_PIN) {}

void SensorManager::begin() {

    temperatureReady = temperatureSensor.begin();
    phSensor.begin();
    tdsSensor.begin();
}

SensorData SensorManager::read() {

    SensorData data{};

    data.temperature =
        temperatureSensor.readTemperature();
    data.rtdOhm =
        temperatureSensor.lastRtdOhm();
    data.rtdFault =
        temperatureSensor.lastFault();

    data.ph =
        phSensor.readPH();
    data.phMilliVolts =
        phSensor.lastMilliVolts();

    data.tdsPpm =
        tdsSensor.readTdsPpm(data.temperature);
    data.tdsInRange =
        tdsSensor.isInRange();
    data.tdsMilliVolts =
        tdsSensor.lastMilliVolts();
    data.salinitySaturated =
        tdsSensor.isSaturated();
    data.ecMs =
        tdsSensor.readEcFromLast(data.temperature);
    data.tdsPpt =
        data.ecMs * EC_TO_PPT;

    data.temperatureValid = temperatureReady && data.rtdFault == 0 && std::isfinite(data.temperature)
        && data.temperature >= 0 && data.temperature <= 60 && data.rtdOhm >= 70 && data.rtdOhm <= 200;
    data.phValid = std::isfinite(data.ph) && data.ph >= 0 && data.ph <= 14
        && data.phMilliVolts >= 100 && data.phMilliVolts < 3000;
    // EC->salinity is an estimate, not TDS ppm. Never publish saturation or
    // compensation using a failed temperature probe.
    data.salinityValid = data.temperatureValid && data.temperature <= 40
        && !data.salinitySaturated && data.tdsMilliVolts >= 50
        && std::isfinite(data.tdsPpt) && data.tdsPpt >= 0;
    return data;
}