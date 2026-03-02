#ifndef __DISPLAY_HPP_
#define __DISPLAY_HPP_

enum class DispMode {off, splash, table, graph, wifi, manualPost};

enum class DispPower {on, off};

struct DispData {
  DispMode displayMode = DispMode::off;
  DispPower displayPower = DispPower::off;
  float displayTemp, displayHumi, displayCo2, displayLight;
};

extern DispData dispData;

void displaySetup();

void displayLoop();

void setMode(unsigned long delay, DispMode newMode);
 
void setDelay(unsigned long delay);

void touch();

#endif