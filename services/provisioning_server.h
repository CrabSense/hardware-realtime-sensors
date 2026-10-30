#pragma once

#include <WebServer.h>
#include "wifi_manager.h"
#include "../drivers/water_alert.h"

class ProvisioningServer {
public:
    ProvisioningServer();
    void begin(WifiManager* wifi, WaterAlert* alerts);
    void loop();

private:
    WebServer server;
    WifiManager* wifi = nullptr;
    WaterAlert* alerts = nullptr;
    bool applyPending = false;
    unsigned long applyAt = 0;
    bool restartPending = false;
    unsigned long restartAt = 0;
    String pendingSsid;
    String pendingPassword;
    String pendingBackend;

    void sendCors();
    void handleInfo();
    void handleAlertConfigGet();
    void handleAlertConfigPost();
    void handleProvision();
    void handleRestart();
    void handleNotFound();
};
