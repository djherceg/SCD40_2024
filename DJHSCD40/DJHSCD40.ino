/*
  Description:
    An internet-enabled CO2 sensing device that supports sending measurements to a WebAPI
    Includes a motion sensor to blank the display after a period of inactivity
    Configurable via command line over serial (115200 baud)

  Author: 
    Djordje Herceg
    October 2024

  Hardware:
    MCU: ESP32 Dev Module
    Photoresistor connected over voltage divider to D34:     VCC ---[10k]---(D34)---[photor]--- GND
    Omron pushbuttons A and B on pins 16 and 17
    SR602 PIR on 23
    SH1106 monochrome OLED 128x64 on I2C
    SCD40 by Sensirion

  Libraries:
    ArduinoJSON
    WiFi
    HTTPClient
    U8G2lib by Oli Kraus
    Sensirion I2C SCD4x by Sensirion

  Serial Command line supports commands:
    ssid network      - sets the WiFi network, default is Wokwi-GUEST (pay attention to uppercase and lowercase letters)
    pass password     - sets the password
    apik apikey       - sets the API key
    conn              - connects to ssid with password pass
    info x            - displays network status
    woff              - disables WiFi
    load              - loads configuration from file
    save              - saves configuration to file
    show              - displays configuration file contents
    clrc              - clears configuration file
    
*/

#include <Arduino.h>
#include <SensirionI2cScd4x.h>
#include <Wire.h>
//#include <WiFi.h>
#include "WiFiManager.h"

#include "pinDef.h"
#include "display.hpp"
#include "pir.hpp"
#include "KbdRepeat.h"
#include "cli.h"
#include "BIPApi.h"
#include "config.h"

#include "mqtt_client.h"
#include "mqttHandler.h"

SensirionI2cScd4x scd4x;

int keys[] = { KEY1, KEY2 };
KbdRepeat kbd;
//Cli cli;      // defined in Cli.cpp
//BIPApi api;   // defined in BIPApi.cpp

// MQTT parameters
const char MQTT_BROKER_ADRRESS[] = "jfb1e0a7.ala.eu-central-1.emqxsl.com";  // CHANGE TO MQTT BROKER'S ADDRESS
const int MQTT_PORT = 8883;
const char MQTT_CLIENT_ID[] = "fanctl";      // CHANGE IT AS YOU DESIRE
const char MQTT_SITE[] = "nsbip";
const char MQTT_LOCATION[] = "novisad";
const char MQTT_USERNAME[] = "novisad";
const char MQTT_PASSWORD[] = "novisad";
// The MQTT topics that ESP32 should publish/subscribe
// sites/nsbip/locations/novisad/devices/fanctl



void printUint16Hex(uint16_t value) {
  Serial.print(value < 4096 ? "0" : "");
  Serial.print(value < 256 ? "0" : "");
  Serial.print(value < 16 ? "0" : "");
  Serial.print(value, HEX);
}

// void printSerialNumber(uint16_t serial0, uint16_t serial1, uint16_t serial2) {
//   Serial.print("Serial: 0x");
//   printUint16Hex(serial0);
//   printUint16Hex(serial1);
//   printUint16Hex(serial2);
//   Serial.println();
// }

void printSerialNumber(uint64_t serialNumber) {
    Serial.print("Serial: 0x");
    Serial.printf("%012llX", (unsigned long long)serialNumber);
    Serial.println();
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(100);
  }

  //pinMode(KEY1, INPUT_PULLUP);
  //pinMode(KEY2, INPUT_PULLUP);
  pinMode(PHOTOR, INPUT);
  pinMode(LED, OUTPUT);

  Wire.begin();

  pirSetup();
  displaySetup();
  scdSetup();
  kbd.init(2, keys);

  // load config if it exists and start wifi
  if (config.Load() == 0) {
    //WiFi.begin(cli.ssid, cli.pass);
    WiFiManager::begin(cli.ssid, cli.pass);    // UPDATE: WifiManager
  }

  // Set up MQTT client
  MqttHandler::begin(MQTT_BROKER_ADRRESS, 8883, MQTT_SITE, MQTT_LOCATION, MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD);
  MqttHandler::setMessageHandler(mqtt_event_handler);

  Serial.println("setup() complete.");  // DEBUG
}

void scdSetup() {

  uint16_t error;
  char errorMessage[256];

  scd4x.begin(Wire, 0x62);

  // stop potentially previously started measurement
  error = scd4x.stopPeriodicMeasurement();
  if (error) {
    Serial.print("Error trying to execute stopPeriodicMeasurement(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
  }

  // uint16_t serial0;
  // uint16_t serial1;
  // uint16_t serial2;
  uint64_t serialNumber;    // Breaking change in Sensirion: Serial is returned as a single 64-bit value
  error = scd4x.getSerialNumber(serialNumber);
  if (error) {
    Serial.print("Error trying to execute getSerialNumber(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
  } else {
    printSerialNumber(serialNumber);
  }


  // Start Measurement
  error = scd4x.startPeriodicMeasurement();
  if (error) {
    Serial.print("Error trying to execute startPeriodicMeasurement(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
  }

  Serial.println("Waiting for first measurement... (5 sec)");
}

void loop() {
  kbd.loop();

  int k = kbd.getKey();
  switch (k) {
    case 0:
      if ((kbd.isRepeating()) && (WiFi.status() == WL_CONNECTED)) {
        api.httpCode = 0;
        api.setPostCounter(1);
        setMode(1, DispMode::manualPost);
      } else {
        setMode(1, DispMode::wifi);
      }
      break;
    case 1:
      setMode(1, DispMode::table);
      break;
  }

  cli.loop();

  photorLoop();

  //Serial.print("calling displayLoop()");  // DEBUG
  displayLoop();

  //Serial.print("calling scdLoop()");  // DEBUG
  scdLoop();

  //Serial.print("calling pirLoop()");   // DEBUG
  pirLoop();

  serialLoop();

  WiFiManager::checkWiFi();
}

void photorLoop() {
  // delay
  static unsigned long mils = millis();
  if (millis() - mils < 1000) return;
  mils = millis();

  // function body
  dispData.displayLight = analogRead(PHOTOR);
}



void serialLoop() {
  // delay
  static unsigned long mils = millis();
  if (millis() - mils < 3000) return;  // print to serial every 30 seconds
  mils = millis();

  int pirc = getPirCount();

  if (cli.internet && (api.decPostCounter() <= 0)) {
    api.send_telemetry(dispData.displayCo2, dispData.displayTemp, dispData.displayHumi, dispData.displayLight, pirc);
    api.resetPostCounter();
  }

  //Serial.print("co2, ");
  Serial.printf("%.02f, ", dispData.displayCo2);
  //Serial.print("temp, ");
  Serial.printf("%.02f, ", dispData.displayTemp);
  //Serial.print("humi, ");
  Serial.printf("%.02f, ", dispData.displayHumi);
  //Serial.print("light, ");
  Serial.printf("%.02f, ", dispData.displayLight);
  // Serial.print("pir count, ");
  Serial.printf("%d", pirc);
  Serial.println();
  resetPirCount();
}

void scdLoop() {
  // delay
  static unsigned long mils = millis();
  if (millis() - mils < 3000) return;
  mils = millis();

  // function body
  uint16_t error;
  char errorMessage[256];

  //delay(100);

  // Read Measurement
  uint16_t co2 = 0;
  float temperature = 0.0f;
  float humidity = 0.0f;

  //uint16_t measureSingleShot(bool blocking = true);


  bool isDataReady = false;
  //Serial.print("scd4x.getDataReadyFlag(isDataReady);");  // DEBUG
  delay(50);
  error = scd4x.getDataReadyStatus(isDataReady);
  if (error) {
    Serial.print("! Error trying to execute getDataReadyStatus(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
    return;
  }
  if (!isDataReady) {
    return;
  }


  //Serial.print("scd4x.readMeasurement(co2, temperature, humidity);");  // DEBUG
  //delay(50);
  error = scd4x.readMeasurement(co2, temperature, humidity);
  if (error) {
    Serial.print("! Error trying to execute readMeasurement(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
    dispData.displayCo2 = -88;
    dispData.displayTemp = -88;
    dispData.displayLight = -88;
  } else if (co2 == 0) {
    Serial.println("! Invalid sample detected, skipping.");
    dispData.displayCo2 = -88;
    dispData.displayTemp = -88;
    dispData.displayLight = -88;
  } else {
    // Serial.print("Co2:");
    // Serial.print(co2);
    // Serial.print("\t");
    // Serial.print("Temperature:");
    // Serial.print(temperature);
    // Serial.print("\t");
    // Serial.print("Humidity:");
    // Serial.println(humidity);

    dispData.displayCo2 = co2;
    dispData.displayTemp = temperature;
    dispData.displayHumi = humidity;
  }
}





static void mqtt_event_handler(void* handler_args,
                               esp_event_base_t base,
                               int32_t event_id,
                               void* event_data) {
  esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

  int msg_id;
  esp_mqtt_client_handle_t client = event->client;

  switch (event->event_id) {
    case MQTT_EVENT_CONNECTED:
      Serial.println("MQTT_EVENT_CONNECTED");
      // Subscribe once connected
      //esp_mqtt_client_subscribe(event->client, (String("sites/") + MQTT_SITE + "/locations/" + MQTT_LOCATION + "/devices/" + MQTT_DEVICE + "/req/#").c_str(), 0);
      MqttHandler::subscribe();
      break;

    case MQTT_EVENT_DISCONNECTED:
      Serial.println("MQTT_EVENT_DISCONNECTED");
      break;

    case MQTT_EVENT_SUBSCRIBED:
      Serial.printf("MQTT_EVENT_SUBSCRIBED, msg_id=%d, return code=0x%02x \n", event->msg_id, (uint8_t)*event->data);
      //msg_id = esp_mqtt_client_publish(client, "/topic/qos0", "data", 0, 0, 0);
      //Serial.printf("sent publish successful, msg_id=%d\n", msg_id);
      break;
    case MQTT_EVENT_UNSUBSCRIBED:
      Serial.printf("MQTT_EVENT_UNSUBSCRIBED, msg_id=%d\n", event->msg_id);
      break;
    case MQTT_EVENT_PUBLISHED:
      Serial.printf("MQTT_EVENT_PUBLISHED, msg_id=%d\n", event->msg_id);
      break;

    case MQTT_EVENT_DATA:
      {
        String topic = String(event->topic).substring(0, event->topic_len);
        String payload = String(event->data).substring(0, event->data_len);

        Serial.printf("MQTT message received:\n  Topic: %s\n  Payload: %s\n",
                      topic.c_str(), payload.c_str());

        // Parse with your helper
        MqttHandler::ParsedMessage msg = MqttHandler::parseTopic(topic);
        if (msg.valid) {
          Serial.printf("Parsed site=%s, location=%s, device=%s, channel=%s\n",
                        msg.siteGuid.c_str(),
                        msg.locationId.c_str(),
                        msg.deviceId.c_str(),
                        msg.channel.c_str());

          // TODO: process payload here
          
        }
        break;
      }

    case MQTT_EVENT_ERROR:
      Serial.println("MQTT_EVENT_ERROR");
      if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
        Serial.printf("Last error code reported from esp-tls: 0x%x \n", event->error_handle->esp_tls_last_esp_err);
        Serial.printf("Last tls stack error number: 0x%x \n", event->error_handle->esp_tls_stack_err);
        Serial.printf("Last captured errno : %d (%s)\n", event->error_handle->esp_transport_sock_errno,
                      strerror(event->error_handle->esp_transport_sock_errno));
      } else if (event->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) {
        Serial.printf("Connection refused error: 0x%x \n", event->error_handle->connect_return_code);
      } else {
        Serial.printf("Unknown error type: 0x%x \n", event->error_handle->error_type);
      }
      break;

    default:
      Serial.printf("Other MQTT event id: %d\n", event->event_id);
      break;
  }
}