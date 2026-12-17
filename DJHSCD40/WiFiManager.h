#pragma once

#include <Arduino.h>
#include <WiFi.h>

namespace WiFiManager {

    // Desired WiFi state
    extern bool desiredOn;

    void begin(const char* wifiSSID, const char* wifiPassword);
    void begin(const String& wifiSSID, const String& wifiPassword);
    void connect();
    void disconnect();

    bool isConnected();
    wl_status_t status();

    void checkWiFi();

}