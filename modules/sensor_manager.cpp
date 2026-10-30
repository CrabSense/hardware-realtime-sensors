#include "sensor_manager.h"
#include "../config/pins.h"
#include "../config/settings.h"

SensorManager::SensorManager()
    : phSensor(PH_PIN),
      tdsSensor(TDS_PIN) {}

void SensorManager::begin() {

    temperatureSensor.begin();
    phSensor.begin();
    tdsSensor.begin();
}

SensorData SensorManager::read() {

    SensorData data;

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

    return data;
}