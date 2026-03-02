#include <Arduino.h>
#include "KbdRepeat.h"

//#define KEY1 39
//#define KEY2 36


// Key states
enum keystate { released,
                pressed,
                debouncing,
                firsttime,
                repeat };


KbdRepeat::KbdRepeat()
  : keypressed(nullptr), pins(nullptr), pinCount(0) {}

KbdRepeat::~KbdRepeat() {
  delete[] keypressed;
}

void KbdRepeat::init(int pincount, int *pinarray) {
  delete[] keypressed;  // delete previously allocated array
  pinCount = pincount;
  keypressed = new bool[pinCount];  // allocate a new array
  // keep a pointer to pin numbers in the 'pins' variable
  pins = pinarray;

  // initialize input pins
  for (int i = 0; i < pinCount; i++) {
    pinMode(pins[i], INPUT_PULLUP);
  }
}


bool KbdRepeat::isPressed(int key) {
  // Use this to read keypressed in your main program.
  bool result = keypressed[key];
  keypressed[key] = false;
  return result;
}

// returns the pressed key index or -1 if no key pressed
int KbdRepeat::getKey() {
  if ((keyindex == -1) || (!keypressed[keyindex])) {
    return -1;
  } else {
    keypressed[keyindex] = false;
    return keyindex;
  }
}

bool KbdRepeat::isRepeating() {
  return repeating;
}

void KbdRepeat::loop() {

  static unsigned long mils;
  static unsigned long time;
  static enum keystate ks = released;

  int p[pinCount];
  bool detected = false;
  // read all physical keys
  for (int i = 0; i < pinCount; i++) {
    p[i] = !digitalRead(pins[i]);  // HIGH - pressed, LOW - released
    detected |= p[i];
  }

  // We have two possible situations here:
  //
  // A) No key was pressed before, keyindex == -1
  //    If no key has been pressed now, nothing changes
  //    If a key has been pressed now, assign its index to keyindex
  //      and change state to 'pressed'.
  //
  // B) A key was pressed before, keyindex != -1
  //    If that key has been released now, keyindex becomes -1 and state becomes 'released'.
  //    If the key is still pressed, nothing changes
  //
  if (keyindex == -1) {
    if (detected)
      for (int i = 0; i < pinCount; i++) {
        if (p[i]) {
          keyindex = i;
          ks = pressed;
          //Serial.print("Pressed ");
          //Serial.println(keyindex);
        }
      }
  } else {
    if (!p[keyindex]) {
      ks = released;
      keyindex = -1;
      //Serial.print("Released ");
      //Serial.println(keyindex);
    }
  }

  // Check if a key is pressed (ks != released) and if the current delay has passed.
  // If no key is pressed, or the delay has not passed yet, exit.
  if ((ks == released) || ((ks != released) && (millis() - mils < time)))
    return;
  // Mark the current time for a new delay (which will be set below)
  mils = millis();

  // If we get here, then one key is pressed and enough time has passed
  // in the current state.
  // Now we transition to another state.
  switch (ks) {
    case pressed:
      ks = debouncing;
      time = 20;
      break;
    case debouncing:
      ks = firsttime;
      time = repeatStart;
      keypressed[keyindex] = true;
      repeating = false;
      break;
    case firsttime:
      ks = repeat;
      time = repeatDelay;
      keypressed[keyindex] = true;
      repeating = true;
      break;
    case repeat:
      keypressed[keyindex] = true;
      repeating = true;
      break;
  }
}