#pragma once

#include <Arduino.h>

#include "alert_led.h"
#include "../modules/sensor_manager.h"

struct AlertLimits {
    float tempDangerLow;
    float tempWarnLow;
    float tempWarnHigh;
    float tempDangerHigh;
    float phDangerLow;
    float phWarnLow;
    float phWarnHigh;
    float phDangerHigh;
};

struct AlertResult {
    AlertLevel level;
    AlertLevel tempLevel;
    AlertLevel phLevel;
    bool tempFault;
    bool phFault;
};

class WaterAlert {
public:
    void begin();

    const AlertLimits& limits() const { return _limits; }
    bool setLimits(const AlertLimits& limits);
    const AlertResult& last() const { return _last; }

    AlertResult evaluate(const SensorData& data);

private:
    AlertLimits _limits{};
    AlertResult _last{};

    void load();
    void save() const;
    static AlertLimits defaults();
    static bool bandsOk(const AlertLimits& limits);
    static AlertLevel classify(float value, float dangerLow, float warnLow, float warnHigh, float dangerHigh);
};
