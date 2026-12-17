#include "WiFiManager.h"

namespace WiFiManager {

bool desiredOn = false;

namespace {
String ssid;
String password;

bool radioOn = false;
bool connectionAttempted = false;
unsigned long lastCheck = 0;
constexpr unsigned long CHECK_INTERVAL = 10000;  // 10 seconds
}

// void begin(const char* wifiSSID, const char* wifiPassword) {
//     ssid = wifiSSID;
//     password = wifiPassword;
//     connect();
// }

void begin(const String& wifiSSID, const String& wifiPassword) {
    begin(wifiSSID.c_str(), wifiPassword.c_str());
}

void begin(const char* wifiSSID, const char* wifiPassword) {
  // No action needed if credentials haven't changed
  if (ssid == wifiSSID && password == wifiPassword) {
    connect();
    return;
  }

  // Disconnect from the previous network
  if (radioOn) {
    WiFi.disconnect();
  }

  // Store new credentials
  ssid = wifiSSID;
  password = wifiPassword;

  // Request a fresh connection
  connect();
}

void connect() {
  desiredOn = true;
  connectionAttempted = false;
}

void disconnect() {
  desiredOn = false;
}

bool isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

wl_status_t status() {
  return WiFi.status();
}

void checkWiFi() {
  // WiFi should be OFF
  if (!desiredOn) {
    if (radioOn) {
      Serial.println("WiFi: Turning OFF");
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      radioOn = false;
      connectionAttempted = false;
    }
    return;
  }

  // WiFi should be ON
  if (!radioOn) {
    Serial.println("WiFi: Turning ON");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    radioOn = true;
    connectionAttempted = false;
  }

  if (isConnected())
    return;

  // Make the first connection attempt immediately, then retry periodically.
  if (connectionAttempted && millis() - lastCheck < CHECK_INTERVAL)
    return;

  lastCheck = millis();

  if (!connectionAttempted) {
    Serial.println("WiFi: Connecting...");
    WiFi.begin(ssid.c_str(), password.c_str());
    connectionAttempted = true;
  } else {
    Serial.println("WiFi: Reconnecting...");
    WiFi.reconnect();
  }
}

}  // namespace WiFiManager
