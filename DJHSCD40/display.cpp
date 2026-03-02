#include "cli.h"
#include "BIPApi.h"

extern Cli cli;
extern BIPApi api;

#include "display.hpp"
#include "esp_mac.h"
uint8_t mac[6];

#include "U8g2lib.h"
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE);

// local variables
DispData dispData;
DispMode newMode = DispMode::off;
unsigned long modeDelay = 0, modeMils;
unsigned long powerDelay = 30000, powerMils;
float co2data[64];

// forward declarations
void displaySplash();
void displayTable();
void displayWiFi();
void displayManualPost();
void printwords(const char *msg, int xloc, int yloc /*bottom*/);


// functions
void displaySetup() {
  esp_efuse_mac_get_default(mac);  // get the MAC address
  u8g2.begin();
  setMode(1, DispMode::splash);
}



void setPower(DispPower p) {
  dispData.displayPower = p;
  if (p == DispPower::off) {
    u8g2.setPowerSave(1);
  } else if (p == DispPower::on) {
    u8g2.setPowerSave(0);
    u8g2.setContrast(255);
  }
}

void touch() {
  powerMils = millis();
  setPower(DispPower::on);
}

void setMode(unsigned long delay, DispMode newMode) {
  dispData.displayMode = newMode;
  setDelay(delay);
}

void setDelay(unsigned long delay) {
  modeMils = millis();
  modeDelay = delay;
}

void displayLoop() {
  // if the display is on and the delay has passed, turn it off
  if ((millis() - powerMils >= powerDelay) && (dispData.displayPower == DispPower::on)) {
    setPower(DispPower::off);
  }

  if ((modeDelay <= 0) || (millis() - modeMils < modeDelay))
    return;

  // Next, enter here in one quarter second. Until the next time setMode(..) is invoked.
  modeMils = millis();
  modeDelay = 250;

  switch (dispData.displayMode) {
    case DispMode::off:
      break;

    case DispMode::splash:
      displaySplash();
      break;

    case DispMode::table:
      displayTable();
      break;

    case DispMode::graph:
      break;

    case DispMode::wifi:
      displayWiFi();
      break;

    case DispMode::manualPost:
      displayManualPost();
      break;
  }
}

void displaySplash() {
  u8g2.clearBuffer();
  u8g2.setFontMode(1);
  u8g2.setFont(u8g2_font_6x13_tr);  // 9 pixel height
  //u8g2.setFont(u8g2_font_cu12_tr);
  u8g2.setCursor(0, 12);
  u8g2.print(F("SCD40/41 SR601"));
  u8g2.setCursor(0, 24);
  u8g2.print(F("Djordje Herceg"));
  u8g2.setCursor(0, 36);
  u8g2.print(F("V2.3 - Dec 8, 2024"));
  u8g2.sendBuffer();

  setMode(6000, DispMode::table);
}

void displayTable() {
  u8g2.clearBuffer();
  u8g2.setFontMode(1);
  //u8g2.setFont(u8g2_font_cu12_tr);
  u8g2.setFont(u8g2_font_crox4h_tf);
  u8g2.setCursor(0, 16);
  u8g2.print(F("CO2: "));
  u8g2.print(dispData.displayCo2);
  u8g2.setFont(u8g2_font_6x13_tr);  // 9 pixel height
  u8g2.setCursor(0, 32 + 4);
  u8g2.print(F("Temp:"));
  u8g2.print(dispData.displayTemp);
  u8g2.setCursor(64, 32 + 4);
  u8g2.print(F("Humi:"));
  u8g2.print(dispData.displayHumi);

  u8g2.setCursor(0, 48 + 8);
  u8g2.print(F("Light: "));
  u8g2.print(dispData.displayLight);

  u8g2.sendBuffer();

  setDelay(250);
}

void displayManualPost() {
  u8g2.clearBuffer();
  u8g2.setFontMode(1);
  //u8g2.setFont(u8g2_font_cu12_tr);
  u8g2.setFont(u8g2_font_crox4h_tf);
  u8g2.setCursor(0, 32);
  u8g2.print(F("MANUAL"));
  u8g2.setCursor(0, 48);
  u8g2.print(F("POST"));

  u8g2.sendBuffer();

  setMode(500, DispMode::wifi);
}

void displayWiFi() {
  u8g2.clearBuffer();
  u8g2.setFontMode(1);
  u8g2.setFont(u8g2_font_6x13_tr);  // 9 pixel height
  u8g2.setCursor(0, 12);
  String s;
  s.reserve(100);
  char buf[100];
  cli.WiFi_Status(s);
  char buf2[100];
  s.toCharArray(buf2, sizeof(buf2));
  snprintf(buf, sizeof(buf), "WIFI: %s", buf2);
  u8g2.setCursor(0, 12);
  u8g2.print(buf);
  cli.ssid.toCharArray(buf2, sizeof(buf2));
  snprintf(buf, sizeof(buf), "SSID: %s", buf2);
  u8g2.setCursor(0, 24);
  u8g2.print(buf);

  //s.toCharArray(buf, 99);
  //printwords(buf, 0, 12);

  snprintf(buf, sizeof(buf), "MAC %x:%x:%x:%x:%x:%x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  u8g2.setCursor(0, 36);
  u8g2.print(buf);

  if (cli.internet) {
    int cnt = api.getPostCounter();
    if (cnt >= 1) {
      snprintf(buf, 100, "POST in %d", cnt);
      u8g2.setCursor(0, 52);
      u8g2.print(buf);
    } else {
      u8g2.setCursor(0, 52);
      u8g2.print("POSTing...");
    }
    snprintf(buf, 100, "Last HTTP result: %d", api.httpCode);
    u8g2.setCursor(0, 64);
    u8g2.print(buf);
  } else {
    u8g2.setCursor(0, 53);
    u8g2.print("Internet POST off");
  }

  u8g2.sendBuffer();

  setDelay(1000);
}




// display a string on multiple text lines, keeping words intact where possible,
// and accepting \n to force a new line
// SOURCE: https://github.com/olikraus/u8g2/discussions/1479
// xloc, yloc --> The screen location, in x and y coordinates, of the lower left corner of the first character you want drawn.
void printwords(const char *msg, int xloc, int yloc /*bottom*/) {
  int dspwidth = u8g2.getDisplayWidth();  // display width in pixels
  int strwidth = 0;                       // string width in pixels
  char glyph[2];
  glyph[1] = 0;
  for (const char *ptr = msg, *lastblank = NULL; *ptr; ++ptr) {
    while (xloc == 0 && (*msg == ' ' || *msg == '\n'))
      if (ptr == msg++) ++ptr;  // skip blanks and newlines at the left edge
    glyph[0] = *ptr;
    strwidth += u8g2.getStrWidth(glyph);  // accumulate the pixel width
    if (*ptr == ' ') lastblank = ptr;     // remember where the last blank was
    else ++strwidth;                      // non-blanks will be separated by one additional pixel
    if (*ptr == '\n' ||                   // if we found a newline character,
        xloc + strwidth > dspwidth) {     // or if we ran past the right edge of the display
      int starting_xloc = xloc;
      // print to just before the last blank, or to just before where we got to
      while (msg < (lastblank ? lastblank : ptr)) {
        glyph[0] = *msg++;
        xloc += u8g2.drawStr(xloc, yloc, glyph);
      }
      strwidth -= xloc - starting_xloc;  // account for what we printed
      yloc += u8g2.getMaxCharHeight();   // advance to the next line
      xloc = 0;
      lastblank = NULL;
    }
  }
  while (*msg) {  // print any characters left over
    glyph[0] = *msg++;
    xloc += u8g2.drawStr(xloc, yloc, glyph);
  }
}
