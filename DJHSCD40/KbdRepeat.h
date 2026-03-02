#ifndef __KBDREPEAT_H_
#define __KBDREPEAT_H_

class KbdRepeat {


public:
  KbdRepeat();    // constructor
  ~KbdRepeat();   // destructor

  void init(int pincount, int *pinarray);
  void loop();
  int getKey();
  bool isPressed(int key);
  bool isRepeating();


private:
  // autorepeat timings
  int repeatStart = 750;
  int repeatDelay = 60;

  // Array of pins connected to physical keys
  int pinCount;
  int *pins;

  // Keypress indicators
  bool *keypressed;
  int keyindex = -1;
  bool repeating = false;
};



#endif