# Internet-Enabled CO₂ Sensing Device

An ESP32-based IoT device for monitoring CO₂ levels and sending measurements to a WebAPI.  
It features a motion sensor to blank the display after inactivity and supports configuration via a serial command-line interface.

---

## Description

* Internet-enabled CO₂ sensing device with WebAPI integration
* Motion sensor blanks OLED display after inactivity
* Configurable via serial command line (115200 baud)

---

## Author

**Djordje Herceg**  
October 2024

---

## Hardware

* **MCU:** ESP32 Dev Module
* **Photoresistor (LDR):** connected via voltage divider to pin D34  VCC ---\[10k]---(D34)---\[photor]--- GND
* **Pushbuttons:** Omron A and B on pins 16 and 17
* **PIR Sensor:** SR602 on pin 23
* **Display:** SH1106 monochrome OLED 128x64 (I²C)
* **CO₂ Sensor:** SCD40 by Sensirion

---

## Libraries

* [ArduinoJSON](https://arduinojson.org/)
* [WiFi](https://www.arduino.cc/en/Reference/WiFi)
* [HTTPClient](https://www.arduino.cc/reference/en/libraries/httpclient/)
* [U8G2lib](https://github.com/olikraus/u8g2) by Oli Kraus
* [Sensirion I²C SCD4x](https://github.com/Sensirion/arduino-i2c-scd4x) by Sensirion

---

## Serial Command Line

The device supports configuration via serial commands (115200 baud):

|Command|Description|
|-|-|
|ssid network|Sets WiFi SSID (default: `Wokwi-GUEST`)|
|pass password|Sets WiFi password|
|apik apikey|Sets API key|
|conn|Connects to WiFi using SSID and password|
|info|Displays network status|
|woff|Disables WiFi|
|load|Loads configuration from file|
|save|Saves configuration to file|
|show|Displays configuration file contents|
|clrc|Clears configuration file|

---

## 📜 License

This project is released under the MIT License.  
See [LICENSE](LICENSE) for details.

