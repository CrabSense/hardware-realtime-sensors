#include "water_alert.h"
#include "../config/settings.h"

#include <Preferences.h>
#include <math.h>

AlertLimits WaterAlert::defaults() {
    AlertLimits limits;
    limits.tempDangerLow = ALERT_TEMP_DANGER_LOW;
    limits.tempWarnLow = ALERT_TEMP_WARN_LOW;
    limits.tempWarnHigh = ALERT_TEMP_WARN_HIGH;
    limits.tempDangerHigh = ALERT_TEMP_DANGER_HIGH;
    limits.phDangerLow = ALERT_PH_DANGER_LOW;
    limits.phWarnLow = ALERT_PH_WARN_LOW;
    limits.phWarnHigh = ALERT_PH_WARN_HIGH;
    limits.phDangerHigh = ALERT_PH_DANGER_HIGH;
    return limits;
}

bool WaterAlert::bandsOk(const AlertLimits& limits) {
    const float values[] = {
        limits.tempDangerLow,
        limits.tempWarnLow,
        limits.tempWarnHigh,
        limits.tempDangerHigh,
        limits.phDangerLow,
        limits.phWarnLow,
        limits.phWarnHigh,
        limits.phDangerHigh
    };
    for (float value : values) {
        if (!isfinite(value)) {
            return false;
        }
    }

    return limits.tempDangerLow < limits.tempWarnLow
        && limits.tempWarnLow < limits.tempWarnHigh
        && limits.tempWarnHigh < limits.tempDangerHigh
        && limits.phDangerLow < limits.phWarnLow
        && limits.phWarnLow < limits.phWarnHigh
        && limits.phWarnHigh < limits.phDangerHigh;
}

void WaterAlert::load() {
    _limits = defaults();

    Preferences preferences;
    if (!preferences.begin("alerts", true)) {
        return;
    }
    if (!preferences.getBool("set", false)) {
        preferences.end();
        return;
    }

    AlertLimits stored = _limits;
    stored.tempDangerLow = preferences.getFloat("tdlo", stored.tempDangerLow);
    stored.tempWarnLow = preferences.getFloat("twlo", stored.tempWarnLow);
    stored.tempWarnHigh = preferences.getFloat("twhi", stored.tempWarnHigh);
    stored.tempDangerHigh = preferences.getFloat("tdhi", stored.tempDangerHigh);
    stored.phDangerLow = preferences.getFloat("pdlo", stored.phDangerLow);
    stored.phWarnLow = preferences.getFloat("pwlo", stored.phWarnLow);
    stored.phWarnHigh = preferences.getFloat("pwhi", stored.phWarnHigh);
    stored.phDangerHigh = preferences.getFloat("pdhi", stored.phDangerHigh);
    preferences.end();

    if (bandsOk(stored)) {
        _limits = stored;
    }
}

void WaterAlert::save() const {
    Preferences preferences;
    if (!preferences.begin("alerts", false)) {
        return;
    }
    preferences.putBool("set", true);
    preferences.putFloat("tdlo", _limits.tempDangerLow);
    preferences.putFloat("twlo", _limits.tempWarnLow);
    preferences.putFloat("twhi", _limits.tempWarnHigh);
    preferences.putFloat("tdhi", _limits.tempDangerHigh);
    preferences.putFloat("pdlo", _limits.phDangerLow);
    preferences.putFloat("pwlo", _limits.phWarnLow);
    preferences.putFloat("pwhi", _limits.phWarnHigh);
    preferences.putFloat("pdhi", _limits.phDangerHigh);
    preferences.end();
}

void WaterAlert::begin() {
    load();
    _last.level = SENSOR_ERROR;
    _last.tempLevel = SENSOR_ERROR;
    _last.phLevel = SENSOR_ERROR;
    _last.tempFault = true;
    _last.phFault = true;
}

bool WaterAlert::setLimits(const AlertLimits& limits) {
    if (!bandsOk(limits)) {
        return false;
    }
    _limits = limits;
    save();
    return true;
}

AlertLevel WaterAlert::classify(
    float value,
    float dangerLow,
    float warnLow,
    float warnHigh,
    float dangerHigh
) {
    if (value < dangerLow || value > dangerHigh) {
        return DANGER;
    }
    if (value < warnLow || value > warnHigh) {
        return WARNING;
    }
    return NORMAL;
}

AlertResult WaterAlert::evaluate(const SensorData& data) {
    AlertResult result{};

    const bool tempReadingOk = isfinite(data.temperature)
        && data.rtdFault == 0
        && data.rtdOhm >= 70.0f
        && data.rtdOhm <= 200.0f
        && data.temperature > -20.0f
        && data.temperature < 80.0f;
    const bool phReadingOk = isfinite(data.ph)
        && isfinite(data.phMilliVolts)
        && data.ph >= 0.0f
        && data.ph <= 14.0f
        && data.phMilliVolts >= 100.0f
        && data.phMilliVolts <= 3200.0f;

    result.tempFault = !tempReadingOk;
    result.phFault = !phReadingOk;
    result.tempLevel = result.tempFault
        ? SENSOR_ERROR
        : classify(
            data.temperature,
            _limits.tempDangerLow,
            _limits.tempWarnLow,
            _limits.tempWarnHigh,
            _limits.tempDangerHigh
        );
    result.phLevel = result.phFault
        ? SENSOR_ERROR
        : classify(
            data.ph,
            _limits.phDangerLow,
            _limits.phWarnLow,
            _limits.phWarnHigh,
            _limits.phDangerHigh
        );

    if (result.tempFault || result.phFault) {
        result.level = SENSOR_ERROR;
    } else if (result.tempLevel == DANGER || result.phLevel == DANGER) {
        result.level = DANGER;
    } else if (result.tempLevel == WARNING || result.phLevel == WARNING) {
        result.level = WARNING;
    } else {
        result.level = NORMAL;
    }

    _last = result;
    return result;
}
