#pragma once

// =======================
// ST7789 1.3" IPS 240x240, SPI chung voi MAX31865.
// SCL/SCK = 12, SDA/MOSI = 11, MISO = 13 (chi MAX31865)
// RST = 14, DC = 15. Module khong co CS. BLK noi 3V3 neu mach chiu 3.3V.
// =======================
#define MAX31865_CS    10
#define MAX31865_MOSI  11
#define MAX31865_SCK   12
#define MAX31865_MISO  13

#define TFT_CS   -1
#define TFT_DC   15
#define TFT_RST  14
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// =======================
// Analog: Gravity pH V2 + Gravity TDS V1.0
// =======================
#define PH_PIN   4
#define TDS_PIN  5

// LED cảnh báo 3 màu, module HIGH, điện trở hạn dòng sẵn.
// DevKitC-1 đưa cả ba chân ra header. Không trùng SPI / ADC.
#define LED_RED     18
#define LED_YELLOW  21
#define LED_GREEN   38
