#include <Arduino.h>
#include "pinDef.h"
#include "pir.hpp"
#include "display.hpp"

int pircnt = 0;

void pirSetup() {
  pinMode(PIR, INPUT);
}

void pirLoop() {
  // delay
  static unsigned long mils = millis();
  if (millis() - mils < 300) return;
  mils = millis();

  bool b = digitalRead(PIR);
  //digitalWrite(LED, b);
  if (b) {
    touch();
    pircnt++;
  }
}

int getPirCount() {
  return pircnt;
}

void resetPirCount() {
  pircnt = 0;
}