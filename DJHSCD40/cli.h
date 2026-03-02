#ifndef __CLI_H_
#define __CLI_H_

// Serial Command line supports commands:
// info x            - displays network status
// ssid network      - sets the WiFi network, default is Wokwi-GUEST (pay attention to uppercase and lowercase letters)
// pass password     - sets the password
// conn              - connects to ssid with password pass
// woff              - disables WiFi
// load              - loads configuration from file
// save              - saves configuration to file
// show              - displays configuration file contents
// clrc              - clears configuration file
// apik apikey       - sets the API key


#include <Arduino.h>

class Cli {
public: 
  void loop();
  void WiFi_Status(String& s);
  String ssid, pass, apikey;
  bool internet = false;

private:
  String input;
  void help();
};

extern Cli cli;

#endif