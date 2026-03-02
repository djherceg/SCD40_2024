#define CMD_ERR_GENERALERROR -1
#define JSONDOC_SIZE 500

#include <ArduinoJson.h>
#include "SPIFFS.h"
#include "cli.h"
#include "config.h"

extern Cli cli;
Config config;


int Config::ShowFile() {
  // SPIFFS load from stream and print
  if (!SPIFFS.begin(true)) {
    Serial.println("An error has occurred while mounting SPIFFS");
    return CMD_ERR_GENERALERROR;
  }

  File file = SPIFFS.open("/config.txt");
  if ((!file) || (file.size() == 0)) {
    Serial.println("An error has occured opening the file \"config.txt\" for reading");
    return CMD_ERR_GENERALERROR;
  }

  Serial.println("Config read from SPIFFS:");
  while (file.available()) {
    Serial.write(file.read());
  }

  file.close();
  Serial.println();
  return 0;
}

int Config::Load() {
  // SPIFFS load from stream
  if (!SPIFFS.begin(true)) {
    Serial.println("An error has occurred while mounting SPIFFS");
    return CMD_ERR_GENERALERROR;
  }

  File file = SPIFFS.open("/config.txt");
  if ((!file) || (file.size() == 0)) {
    Serial.println("An error has occured opening the file \"config.txt\" for reading");
    return CMD_ERR_GENERALERROR;
  }

  DynamicJsonDocument doc(JSONDOC_SIZE);
  DeserializationError err = deserializeJson(doc, file);
  // Serial.println(err.c_str());
  if (err) {
    Serial.print(F("deserializeJson() failed with code "));
    Serial.println(err.c_str());
    return CMD_ERR_GENERALERROR;
  } else {
    try {
      if (doc.containsKey("wifi_ssid") && doc.containsKey("wifi_password")) {
        cli.ssid = String(doc["wifi_ssid"]);
        cli.pass = String(doc["wifi_password"]);
        cli.internet = doc["internet"];
        cli.apikey = String(doc["apikey"]);
      }
      //model.isLoaded = true; // configuration has been loaded from the config file
    } catch (...) {
      Serial.println("cli_configLoad() has encountered an error paring JSON");
      return CMD_ERR_GENERALERROR;
    }
  }

  file.close();

  Serial.println("Config read from SPIFFS");

  return 0;
}

int Config::Save() {
  // Allocate the JSON generator
  // Inside the brackets, 200 is the RAM allocated to this document.
  // Don't forget to change this value to match your requirement.
  // Use arduinojson.org/v6/assistant to compute the capacity.
  Serial.println("Config::save() - init JsonDocument...");
  StaticJsonDocument<JSONDOC_SIZE> doc;
  // Add values in the document
  Serial.println("Config::save() - Populate JSON content...");
  doc["wifi_ssid"] = cli.ssid;
  doc["wifi_password"] = cli.pass;
  doc["internet"] = cli.internet;
  doc["apikey"] = cli.apikey;
  // Generate the minified JSON and send it to the Serial port.
  Serial.println("Config::save() - Serialize JSON...");
  serializeJson(doc, Serial);

  // SPIFFS save to stream
  Serial.println("Config::save() - Init SPIFFS...");
  if (!SPIFFS.begin(true)) {
    Serial.println("An error has occurred while mounting SPIFFS");
    return CMD_ERR_GENERALERROR;
  }

  Serial.println("Config::save() - Create file...");
  File file = SPIFFS.open("/config.txt", FILE_WRITE);
  if (!file) {
    Serial.println("An error has occured opening the file \"config.txt\" for writing");
    return CMD_ERR_GENERALERROR;
  }
  Serial.println("Config::save() - Write JSON to file...");
  serializeJson(doc, file);
  file.close();

  Serial.println("\nConfig saved to SPIFFS");

  return 0;
}

void Config::Clear() {
  SPIFFS.remove("/config.txt");
  Serial.println("Config cleared from SPIFFS");
}