#include "api_service.h"
#include "../config/settings.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>
#include <esp_system.h>

void ApiService::begin(WifiManager* wifiManager, SensorManager* sensorManager)
{
    wifi = wifiManager;
    sensors = sensorManager;
    lastPublishMs = 0;
}

void ApiService::loop()
{
    if (wifi == nullptr || sensors == nullptr)
    {
        return;
    }

    if (!wifi->isConnected())
    {
        return;
    }

    unsigned long now = millis();

    if (lastPublishMs != 0 && now - lastPublishMs < SENSOR_PUBLISH_INTERVAL_MS)
    {
        return;
    }

    lastPublishMs = now;
    if (isoNow().isEmpty()) configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    publish(sensors->read());
}

String ApiService::isoNow()
{
    time_t now = time(nullptr);
    if (now < 1600000000)
    {
        return "";
    }

    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
    return String(buf);
}

void ApiService::publish(const SensorData& data)
{
    String base = wifi->getBackendUrl();
    base.trim();

    while (base.endsWith("/"))
    {
        base.remove(base.length() - 1);
    }

    if (base.length() == 0)
    {
        Serial.println("API skip: no backend URL");
        return;
    }

    if (base.indexOf("localhost") >= 0 || base.indexOf("127.0.0.1") >= 0)
    {
        Serial.println("API skip: localhost is the ESP itself — set backend to PC LAN IP");
        return;
    }

    String deviceCode = wifi->getDeviceCode();
    String measuredAt = isoNow();
    if (measuredAt.isEmpty()) { Serial.println("API skip: clock not synchronized"); return; }

    JsonDocument doc;
    JsonArray measurements = doc["measurements"].to<JsonArray>();

    auto add = [&](const char* suffix, float value, const char* unit) {
        JsonObject item = measurements.add<JsonObject>();
        item["deviceCode"] = deviceCode;
        item["sensorCode"] = deviceCode + suffix;
        item["value"] = value;
        item["unit"] = unit;
        item["ipAddress"] = WiFi.localIP().toString();
        item["measuredAt"] = measuredAt;
        char eventId[33];
        snprintf(eventId, sizeof(eventId), "%08lx%08lx%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random(), (unsigned long)esp_random());
        item["eventId"] = eventId;
    };

    if (data.temperatureValid) add(SENSOR_CODE_TEMP_SUFFIX, data.temperature, "C");
    if (data.phValid) add(SENSOR_CODE_PH_SUFFIX, data.ph, "pH");
    if (data.salinityValid) add(SENSOR_CODE_TDS_SUFFIX, data.tdsPpt, "ppt");
    if (measurements.size() == 0) { Serial.println("API skip: no valid measurements"); return; }

    String payload;
    serializeJson(doc, payload);

    String url = base + "/api/iot/sensor-data/batch";

    HTTPClient http;
    WiFiClientSecure secure;
    int code = -1;

    if (url.startsWith("https://"))
    {
#ifdef CRABSENSE_CA_PEM
        secure.setCACert(CRABSENSE_CA_PEM);
        if (!http.begin(secure, url)) return;
#else
        Serial.println("API skip: configure trusted CA for HTTPS");
        return;
#endif
    }
    else
    {
#ifdef CRABSENSE_ALLOW_INSECURE_LAB_HTTP
        if (!http.begin(url)) return;
#else
        Serial.println("API skip: HTTPS required");
        return;
#endif
    }

    http.setConnectTimeout(3000);
    http.setTimeout(4000);
    http.addHeader("Content-Type", "application/json");
    const String edgeKey = wifi->getEdgeKey();
    if (edgeKey.length() > 0)
    {
        http.addHeader("X-Device-Key", edgeKey);
        http.addHeader("X-Edge-Protocol", "2");
    }
    else { http.end(); Serial.println("API skip: device credential required"); return; }
    code = http.POST(payload);

    Serial.print("API ingest ");
    Serial.print(code);
    Serial.println();

    http.end();
}
