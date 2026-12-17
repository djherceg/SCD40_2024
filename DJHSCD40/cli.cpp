#include "cli.h"
#include <WiFi.h>
#include "WiFiManager.h"
#include "config.h"
#include "BIPApi.h"


#define SPRINTF1(str, val) \
  do { \
    val.toCharArray(buf2, sizeof(buf2)); \
    snprintf(buf, sizeof(buf), str, buf2); \
    Serial.print(buf); \
  } while (0)


Cli cli;

void Cli::loop() {
  char buf[100], buf2[100];
  String s;
  s.reserve(100);
  //char buf[100];  // za razna štampanja stringova

  if (Serial.available()) {
    input = Serial.readString();
    input.trim();  // remove trailing spaces, \r and \n characters
    //Serial.println(input);
    int n = input.length();
    if (n >= 4) {
      String cmd = input.substring(0, 4);
      SPRINTF1("cmd: %s\n", cmd);
      //Serial.printf("cmd: %s\n", cmd);

      if (cmd == "ssid") {
        if (n >= 6) {
          String arg = input.substring(5);
          ssid = arg;
          pass = "";
          SPRINTF1("SSID set to %s, password is empty.\n", ssid);
        } else {
          SPRINTF1("SSID: %s\n", ssid);
        }
      } else if (cmd == "pass") {
        if (n >= 6) {
          String arg = input.substring(5);
          pass = arg;
          SPRINTF1("WiFi password set to %s\n", pass);
        } else {
          SPRINTF1("WiFi password: %s\n", pass);
        }
      } else if (cmd == "conn") {
        SPRINTF1("WIFI connecting to %s\n", ssid);
        //WiFi.begin(ssid, pass);
        WiFiManager::begin(ssid, pass);   // UPDATE: WiFiManager
      } else if (cmd == "info") {
        WiFi_Status(s);
        Serial.println(s);
      } else if (cmd == "woff") {
        //WiFi.disconnect();
        WiFiManager::disconnect();        // UPDATE: WiFiManager
        Serial.println("WiFi disconnected");
      } else if (cmd == "show") {
        Serial.println("Config file:");
        config.ShowFile();
      } else if (cmd == "save") {
        if (config.Save() == 0) {
          Serial.println("Configuration saved.");
        }
      } else if (cmd == "load") {
        if (config.Load() == 0) {
          Serial.println("Configuration loaded.");
          SPRINTF1("SSID: %s, ", ssid);
          SPRINTF1("password: %s\n", pass);
        }
      } else if (cmd == "clrc") {
        config.Clear();
        Serial.print("Configuration deleted.");
      } else if (cmd == "post") {
        if (n >= 6) {
          String arg = input.substring(5);
          if (arg == "on") {
            internet = true;
            api.setPostCounter(5);
            Serial.println("Internet POST on");
          } else {
            internet = false;
            Serial.println("Internet POST off");
          }
        } else {
          Serial.printf("Internet POST: %s\n", internet ? "on" : "off");
        }
      } else if (cmd == "apik") {
        if (n >= 6) {
          String arg = input.substring(5);
          apikey = arg;
          SPRINTF1("API key set to %s\n", apikey);
        } else {
          SPRINTF1("API key: %s\n", apikey);
        }
      }
    } else {
      Serial.print("Input too short. Must be at least 4 characters.");
      Cli::help();
    }
  }
}

void Cli::help() {
  Serial.println("\nHELP\nssid [ssid]\npass [pass]\nconn        WiFi connect\nwoff        WiFi off\nshow        WiFi status\nsave        Config save\nload        Config load\nclrc        Config clear\nshow        Config show\npost on/off Upload data on/off\napik [key]  API key\n\n");
}

void Cli::WiFi_Status(String& s) {
  //Serial.print("WIFI STATUS ----------\n");
  //Serial.printf("SSID: %s, PASS: %s\n", ssid, pass);
  // Check WiFi status
  //wl_status_t status = WiFi.status();
  wl_status_t status = WiFiManager::status();     // UPDATE: WiFiManager
  switch (status) {
    case WL_IDLE_STATUS:
      //Serial.println("WiFi Status: Idle");
      s = "Idle";
      break;
    case WL_NO_SSID_AVAIL:
      //Serial.println("WiFi Status: No SSID Available");
      s = "No SSID available";
      break;
    case WL_SCAN_COMPLETED:
      //Serial.println("WiFi Status: Scan Completed");
      s = "Scan completed";
      break;
    case WL_CONNECTED:
      //Serial.println("WiFi Status: Connected");
      s = "Connected";
      break;
    case WL_CONNECT_FAILED:
      //Serial.println("WiFi Status: Connect Failed");
      s = "Connect failed";
      break;
    case WL_CONNECTION_LOST:
      //Serial.println("WiFi Status: Connection Lost");ž
      s = "Connection lost";
      break;
    case WL_DISCONNECTED:
      //Serial.println("WiFi Status: Disconnected");
      s = "Disconnected";
      break;
    default:
      //Serial.println("WiFi Status: Unknown");
      s = "Unknown";
      break;
  }
}
