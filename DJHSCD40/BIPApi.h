#ifndef __BIPAPI_H_
#define __BIPAPI_H_

#include <HTTPClient.h>
#include <ArduinoJson.h>

class BIPApi {
public:
  void send_message(String& json);
  void send_telemetry(float co2, float temp, float humi, float light, int pirCount);
  int getPostCounter();
  int decPostCounter();
  void resetPostCounter();
  void setPostCounter(int cnt);
  String postResult;
  int httpCode;

private:
  // Cloud server address
  String server = "https://server.xyz/api/";
  // Authorization key
  const char* api_key = "secretkey";  
  const char* api_recipient = "recipient";
  int postcnt = 10;
};

extern BIPApi api;

#endif