#pragma once

#include <Adafruit_ST7789.h>

#include "../modules/sensor_manager.h"
#include "water_alert.h"

// 1.3" IPS ST7789 240x240. GRAM 240x320, vung kinh bat dau o dong 80.
class St7789Panel : public Adafruit_ST7789 {
public:
    St7789Panel(int8_t cs, int8_t dc, int8_t rst)
        : Adafruit_ST7789(cs, dc, rst) {}

    void init130();
};

class StatusDisplay {
public:
    StatusDisplay();

    void begin();
    void show(const SensorData& data, bool online, const AlertResult& alert);

private:
    St7789Panel _tft;
    bool _ready = false;

    void drawStatic();
    void paintLine(int16_t y, const char* text, uint16_t color);
};
