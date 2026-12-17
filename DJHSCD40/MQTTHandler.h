#ifndef MQTTHANDLER_H
#define MQTTHANDLER_H

#include <Arduino.h>
#include "mqtt_client.h"

// #include <WiFiClientSecure.h>
// #include <MQTTClient.h>

// Namespace to wrap everything
namespace MqttHandler {
struct ParsedMessage {
  String siteGuid;
  String locationId;
  String deviceId;
  String channel;
  String message;
  bool valid;
};

// Channel constants
extern const char* CHN_CMD_POLL;
extern const char* CHN_RESP_POLL;
extern const char* CHN_CMD_CMD;
extern const char* CHN_RESP_CMD;
extern const char* CHN_STATUS;
extern const char* CHN_ALARMS;

extern esp_mqtt_client_handle_t client;

// extern WiFiClientSecure network;
// extern MQTTClient mqtt;

void begin(const char* broker, int port, const char* site, const char* location, const char* clientId, const char* username, const char* password);
bool connect();
void subscribe(const char* topic);
void subscribe();
bool publish(const char* channelSuffix, const String& payload);
bool publishLocationAlarm(const String& payload);
ParsedMessage parseTopic(const String& topic);
void loop();

// // New: allow user to set their own callback
// void setMessageHandler(MQTTClientCallbackSimple cb);
// void setMessageHandlerAdvanced(MQTTClientCallbackAdvanced cb);

// Register event handler
void setMessageHandler(esp_event_handler_t cb);
}


#endif
