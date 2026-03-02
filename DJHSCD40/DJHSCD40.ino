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
#include <SensirionI2CScd4x.h>
#include <Wire.h>
#include <WiFi.h>

#include "pinDef.h"
#include "display.hpp"
#include "pir.hpp"
#include "KbdRepeat.h"
#include "cli.h"
#include "BIPApi.h"
#include "config.h"

SensirionI2CScd4x scd4x;

int keys[] = { KEY1, KEY2 };
KbdRepeat kbd;
//Cli cli;      // defined in Cli.cpp
//BIPApi api;   // defined in BIPApi.cpp

void printUint16Hex(uint16_t value) {
  Serial.print(value < 4096 ? "0" : "");
  Serial.print(value < 256 ? "0" : "");
  Serial.print(value < 16 ? "0" : "");
  Serial.print(value, HEX);
}

void printSerialNumber(uint16_t serial0, uint16_t serial1, uint16_t serial2) {
  Serial.print("Serial: 0x");
  printUint16Hex(serial0);
  printUint16Hex(serial1);
  printUint16Hex(serial2);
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
    WiFi.begin(cli.ssid, cli.pass);
  }

  Serial.println("setup() complete.");  // DEBUG
}

void scdSetup() {

  uint16_t error;
  char errorMessage[256];

  scd4x.begin(Wire);

  // stop potentially previously started measurement
  error = scd4x.stopPeriodicMeasurement();
  if (error) {
    Serial.print("Error trying to execute stopPeriodicMeasurement(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
  }

  uint16_t serial0;
  uint16_t serial1;
  uint16_t serial2;
  error = scd4x.getSerialNumber(serial0, serial1, serial2);
  if (error) {
    Serial.print("Error trying to execute getSerialNumber(): ");
    errorToString(error, errorMessage, 256);
    Serial.println(errorMessage);
  } else {
    printSerialNumber(serial0, serial1, serial2);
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
  error = scd4x.getDataReadyFlag(isDataReady);
  if (error) {
    Serial.print("! Error trying to execute getDataReadyFlag(): ");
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




