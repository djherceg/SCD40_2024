#include "WiFi.h"
#include "BIPApi.h"
#include "esp_mac.h"
#include <stdio.h>
#include "cli.h"
#define BUF_SIZE 200

BIPApi api;

void BIPApi::send_message(String& json) {
  if (WiFi.status() != WL_CONNECTED)
    return;

  HTTPClient http;
  Serial.println(server);

  http.begin(server);
  http.addHeader("x-functions-key", cli.apikey, true, true);    // Security header for Azure

  Serial.print("[HTTPS] POST...\n");
  Serial.println(json.c_str());

  // start connection and send HTTP request
  httpCode = http.POST(json.c_str());

  // httpCode will be negative on error
  if (httpCode > 0) {
    // HTTP request has been sent and the server response header has been received
    Serial.printf("[HTTPS] POST... code: %d\n", httpCode);
    if (httpCode == HTTP_CODE_OK) {
      Serial.println("POST was successful. This is the response:");
      String response = http.getString();
      Serial.println(response);
    } else {
      Serial.println("POST failed. This is the response:");
      String response = http.getString();
      Serial.println(response);
    }
  } else {
    Serial.printf("[HTTPS] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
  }
  http.end();
}


void BIPApi::send_telemetry(float co2, float temp, float humi, float light, int pirCount) {
  // Creates and sends a test message to BIP API

  StaticJsonDocument<BUF_SIZE> doc;

  char strbuf[30];
  char txtbuf[80];
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  snprintf(strbuf, sizeof(strbuf), "ESP32-%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);     // generate Sender ID
  snprintf(txtbuf, sizeof(txtbuf), "co2:%.1f,temp:%.1f,humi:%.1f,light:%.1f,pircount:%d", co2, temp, humi, light, pirCount);   // generate message payload

  doc["sender"] = strbuf;
  doc["recipient"] = api_recipient;     // TODO: replace in BIPApi.h
  doc["messageText"] = txtbuf; 

  String jsonstring;
  size_t n = serializeJson(doc, jsonstring);

  send_message(jsonstring);
}

int BIPApi::getPostCounter() {
  return postcnt;
}

int BIPApi::decPostCounter() {
  return --postcnt;
}

void BIPApi::setPostCounter(int cnt) {
  postcnt = cnt;
}

void BIPApi::resetPostCounter() {
  setPostCounter(300);
}
