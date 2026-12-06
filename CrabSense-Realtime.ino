#include <Arduino.h>
#include <SPI.h>

#include "config/pins.h"
#include "modules/sensor_manager.h"
#include "services/wifi_manager.h"
#include "services/provisioning_server.h"
#include "services/api_service.h"
#include "drivers/status_display.h"
#include "drivers/alert_led.h"
#include "drivers/water_alert.h"

SensorManager sensors;
WifiManager wifi;
ProvisioningServer provisioning;
ApiService api;
StatusDisplay display;
AlertLED alertLed;
WaterAlert waterAlert;

const char* alertLevelName(AlertLevel level)
{
    switch (level)
    {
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

void printReading(const SensorData& data, const AlertResult& alert)
{
    Serial.println("------ SENSOR DATA ------");

    Serial.print("Temperature: ");
    Serial.print(data.temperature, 2);
    Serial.print(" C  (RTD ");
    Serial.print(data.rtdOhm, 1);
    Serial.print(" ohm");
    if (data.rtdFault != 0)
    {
        Serial.print(", fault 0x");
        Serial.print(data.rtdFault, HEX);
    }
    Serial.println(")");

    Serial.print("pH: ");
    Serial.print(data.ph, 2);
    Serial.print("  (");
    Serial.print(data.phMilliVolts, 0);
    Serial.println(" mV)");

    Serial.print("TDS: ");
    if (data.tdsInRange)
    {
        Serial.print(data.tdsPpm, 0);
        Serial.println(" ppm");
    }
    else
    {
        Serial.print(data.tdsMilliVolts, 0);
        Serial.println(" mV  ngoai dai 0-1000 ppm");
    }

    Serial.print("Alert: ");
    Serial.println(alertLevelName(alert.level));

    Serial.println("-------------------------");
    Serial.println();
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("==========================");
    Serial.println(" CrabSense Realtime");
    Serial.println("==========================");

    pinMode(MAX31865_CS, OUTPUT);
    digitalWrite(MAX31865_CS, HIGH);
    pinMode(TFT_DC, OUTPUT);
    digitalWrite(TFT_DC, HIGH);
    SPI.begin(MAX31865_SCK, MAX31865_MISO, MAX31865_MOSI);

    sensors.begin();
    alertLed.begin();
    waterAlert.begin();
    display.begin();
    wifi.begin();

    bool online = wifi.connect();

    provisioning.begin(&wifi, &waterAlert);
    api.begin(&wifi, &sensors);

    if (online)
    {
        configTime(0, 0, "pool.ntp.org", "time.nist.gov");
        Serial.print("Device: ");
        Serial.println(wifi.getDeviceCode());
        Serial.print("Backend: ");
        Serial.println(wifi.getBackendUrl());
    }
    else
    {
        Serial.println("Waiting for Owner provisioning...");
        Serial.println("Connect to the CrabSense-XXXX AP, then");
        Serial.println("POST http://192.168.4.1/api/provision");
    }
}

void loop()
{
    wifi.loop();
    provisioning.loop();
    api.loop();

    static unsigned long lastPrint = 0;
    if (millis() - lastPrint < 2000)
    {
        return;
    }

    lastPrint = millis();

    const SensorData data = sensors.read();
    const AlertResult alert = waterAlert.evaluate(data);
    alertLed.setLevel(alert.level);
    display.show(data, wifi.isConnected(), alert);
    printReading(data, alert);
}
