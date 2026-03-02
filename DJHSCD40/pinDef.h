#ifndef __PINDEF_H__
#define __PINDEF_H__

#define PIR 23
#define LED 2
#define KEY1 16
#define KEY2 17
#define PHOTOR 34

// MCU: ESP32 Wroom Dev board
//
// Photoresistor connected over voltage divider to D34
// VCC ---[10k]---(D34)---[photor]--- GND
//
// Pushbuttons A and B on pins 16 and 17
// SR602 PIR on 23
// SH1106 monochrome OLED 128x64 on I2C
// SCD40 by Sensirion



#endif