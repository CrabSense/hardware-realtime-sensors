#include "status_display.h"
#include "../config/pins.h"

#include <SPI.h>
#include <stdio.h>

// ST7789 1.3" IPS 240x240. Giu offset dong 80 cua Adafruit.
// Reset lai roi gui lenh o 8 MHz de day cam khong mat xung.
static const uint8_t PROGMEM kSt7789_130[] = {
    17,
    ST77XX_SWRESET, ST_CMD_DELAY, 150,
    ST77XX_SLPOUT, ST_CMD_DELAY, 120,
    ST77XX_COLMOD, 1 + ST_CMD_DELAY, 0x55, 10,
    0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33,
    0xB7, 1, 0x35,
    0xBB, 1, 0x19,
    0xC0, 1, 0x2C,
    0xC2, 1, 0x01,
    0xC3, 1, 0x12,
    0xC4, 1, 0x20,
    0xC6, 1, 0x0F,
    0xD0, 2, 0xA4, 0xA1,
    0xE0, 14,
        0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F,
        0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23,
    0xE1, 14,
        0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F,
        0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23,
    ST77XX_INVON, ST_CMD_DELAY, 10,
    ST77XX_NORON, ST_CMD_DELAY, 10,
    ST77XX_DISPON, ST_CMD_DELAY, 120,
};

void St7789Panel::init130() {
    init(240, 240, SPI_MODE0);
    setSPISpeed(8000000);

    pinMode(_rst, OUTPUT);
    digitalWrite(_rst, HIGH);
    delay(10);
    digitalWrite(_rst, LOW);
    delay(20);
    digitalWrite(_rst, HIGH);
    delay(120);

    displayInit(kSt7789_130);
    setRotation(0);
}

namespace {
constexpr uint16_t kBg = ST77XX_BLACK;
constexpr uint16_t kDim = 0x7BEF;
constexpr uint16_t kOk = 0x07E0;
constexpr uint16_t kWarn = 0xFFE0;
constexpr uint16_t kDanger = 0xF800;
constexpr uint16_t kValue = ST77XX_WHITE;

uint16_t colorFor(AlertLevel level) {
    switch (level) {
        case NORMAL:
            return kOk;
        case WARNING:
            return kWarn;
        case DANGER:
            return kDanger;
        case SENSOR_ERROR:
            return kDanger;
    }
    return kValue;
}

const char* labelFor(AlertLevel level) {
    switch (level) {
        case NORMAL:
            return "BINH THUONG";
        case WARNING:
            return "CANH BAO";
        case DANGER:
            return "NGUY HIEM";
        case SENSOR_ERROR:
            return "LOI CAM BIEN";
    }
    return "";
}
}

StatusDisplay::StatusDisplay()
    : _tft(TFT_CS, TFT_DC, TFT_RST) {}

void StatusDisplay::begin() {
    pinMode(MAX31865_CS, OUTPUT);
    digitalWrite(MAX31865_CS, HIGH);
    pinMode(TFT_DC, OUTPUT);
    digitalWrite(TFT_DC, HIGH);
    pinMode(TFT_RST, OUTPUT);

    Serial.println("TFT 1.3 IPS 240x240, no CS");
    _tft.init130();
    _tft.fillScreen(ST77XX_RED);
    delay(400);
    drawStatic();
    digitalWrite(TFT_DC, HIGH);
    _ready = true;
    Serial.println("TFT frame drawn");
}

void StatusDisplay::drawStatic() {
    _tft.fillScreen(kBg);
    _tft.setTextWrap(false);

    _tft.setTextColor(kValue);
    _tft.setTextSize(2);
    _tft.setCursor(12, 14);
    _tft.print("CrabSense");

    _tft.setTextColor(kDim);
    _tft.setTextSize(1);
    _tft.setCursor(12, 42);
    _tft.print("REALTIME WATER MONITOR");

    _tft.drawFastHLine(12, 58, 216, 0x3186);

    _tft.setTextColor(kDim);
    _tft.setCursor(12, 70);
    _tft.print("TEMP");
    _tft.setCursor(12, 122);
    _tft.print("pH");
    _tft.setCursor(12, 174);
    _tft.print("TDS");

}

void StatusDisplay::paintLine(int16_t y, const char* text, uint16_t color) {
    _tft.fillRect(12, y, 216, 28, kBg);
    _tft.setTextColor(color);
    _tft.setTextSize(3);
    _tft.setCursor(12, y);
    _tft.print(text);
}

void StatusDisplay::show(const SensorData& data, bool online, const AlertResult& alert) {
    if (!_ready) {
        return;
    }

    _tft.fillRect(150, 12, 78, 18, kBg);
    _tft.setTextSize(1);
    _tft.setTextColor(online ? kOk : kWarn);
    _tft.setCursor(156, 16);
    _tft.print(online ? "ONLINE" : "OFFLINE");

    char line[20];
    snprintf(line, sizeof(line), "%.1f C", data.temperature);
    paintLine(86, line, alert.tempFault ? kDanger : colorFor(alert.tempLevel));

    snprintf(line, sizeof(line), "%.2f", data.ph);
    paintLine(138, line, alert.phFault ? kDanger : colorFor(alert.phLevel));

    if (data.tdsInRange) {
        snprintf(line, sizeof(line), "%d ppm", (int)(data.tdsPpm + 0.5f));
        paintLine(190, line, kValue);
    } else {
        snprintf(line, sizeof(line), "%d mV", (int)(data.tdsMilliVolts + 0.5f));
        paintLine(190, line, kDim);
    }

    _tft.fillRect(0, 218, 240, 22, kBg);
    _tft.setTextSize(1);
    _tft.setTextColor(colorFor(alert.level));
    _tft.setCursor(12, 224);
    _tft.print(labelFor(alert.level));
    digitalWrite(TFT_DC, HIGH);
}
