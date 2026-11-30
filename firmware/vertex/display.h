//  display.h  —  the two small screens

//  Top screen   = OLED2 (J6), on I2C connection 2 (pins 25 and 24)
//  Lower screen = OLED1 (J5), on I2C connection 0 (pins 18 and 19,
//                shared with the audio board)

// u8G2 library is used to draw to the screen. Because we want inputs to be as 
// instant as possible, we don't write the entire picture at once, doing a thin 
// 8px tall strip every time (64/8 = 8 so 8 trips)
//  How to draw something (the stage sketches have real examples):

#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config.h"

// U8g2 already recognizes i2c connections 0 and 1, but this function 
// makes sure it understands connection 2 (the top screen one)

static uint8_t u8x8_byte_teensy_wire2(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr) {
  switch (msg) {
    case U8X8_MSG_BYTE_INIT:         // "get ready" (on start up)
      Wire2.begin();
      Wire2.setClock(OLED_I2C_CLOCK);
      break;
    case U8X8_MSG_BYTE_START_TRANSFER:  // "start talking to the screen"
      // U8g2 keeps the ID doubled (0x78); the Teensy wants the normal one (0x3C), so half it to match correctly
      Wire2.beginTransmission(u8x8_GetI2CAddress(u8x8) >> 1);
      break;
    case U8X8_MSG_BYTE_SEND:     // "send these bytes"
      Wire2.write((const uint8_t *)arg_ptr, arg_int);
      break;
    case U8X8_MSG_BYTE_END_TRANSFER:  // "done talking"
      Wire2.endTransmission();
      break;
    case U8X8_MSG_BYTE_SET_DC:     // only for other screen types, nothing to do
      break;
    default:
      return 0;     // a message that isn't recognized
  }
  return 1;     // done, no errors
}

class U8G2_SH1106_128X64_WIRE2 : public U8G2 {
 public:
  U8G2_SH1106_128X64_WIRE2(const u8g2_cb_t *rotation) : U8G2() {
    u8g2_Setup_sh1106_i2c_128x64_noname_f(&u8g2, rotation, u8x8_byte_teensy_wire2, u8x8_gpio_and_delay_arduino);
  }
};

namespace Display {

enum ScreenId : uint8_t { TOP = 0, BOTTOM = 1 };

// The two screens. "_F_" means the whole picture is kept in memory.
// The "? :" picks the upside-down setting if config.h asks for it.
U8G2_SH1106_128X64_WIRE2           topScreen(OLED_TOP_ROTATE_180 ? U8G2_R2 : U8G2_R0);
U8G2_SH1106_128X64_NONAME_F_HW_I2C bottomScreen(OLED_BOTTOM_ROTATE_180 ? U8G2_R2 : U8G2_R0, U8X8_PIN_NONE);

// What we track for each screen
struct ScreenState {
  U8G2    *dev;      // the screen itself
  bool     found;     // did it answer at start-up?
  int8_t   nextRow; // -1 = not sending; 0-7 = which strip out of the 8 we need to send next
  uint32_t lastFrame;   // when we last started sending a picture
};
ScreenState screens[2] = {
  { &topScreen,    false, -1, 0 },
  { &bottomScreen, false, -1, 0 },
};
uint8_t serviceTurn = 0;   // whose turn it is to send a strip (we take turns)

U8G2 &get(ScreenId s) { return *screens[s].dev; }
bool  found(ScreenId s) { return screens[s].found; }

// is a screen answering at this id and connection?
bool ping(TwoWire &bus, uint8_t address) {
  bus.beginTransmission(address);
  return bus.endTransmission() == 0;
}

// Sets the screens up, runs at startup
void begin() {
  Wire.begin();
  Wire.setClock(OLED_I2C_CLOCK);
  Wire2.begin();
  Wire2.setClock(OLED_I2C_CLOCK);

  screens[TOP].found    = ping(Wire2, OLED_I2C_ADDRESS);
  screens[BOTTOM].found = ping(Wire,  OLED_I2C_ADDRESS);

  for (uint8_t i = 0; i < 2; i++) {
    U8G2 &d = *screens[i].dev;
    d.setI2CAddress(OLED_I2C_ADDRESS * 2); // U8g2 wants the ID doubled (like earlier)
    if (i == BOTTOM) d.setBusClock(OLED_I2C_CLOCK);
    if (screens[i].found) {
      d.begin();
      d.setContrast(255); // full brightness
    }
    d.clearBuffer();
    d.setFontMode(1);  // so letters don't erase what's behind them
    d.setFont(u8g2_font_6x10_tr);
  }
}

// Checks if a new picture can be drawn, requires the last picture to finish sending
// and minFrameMs have passed so we don't update too often
bool canDraw(ScreenId s, uint16_t minFrameMs = 40) {
  return screens[s].nextRow < 0 && (millis() - screens[s].lastFrame) >= minFrameMs;
}

// start sending the picture (it goes out a strip at a time, see service())
void send(ScreenId s) {
  screens[s].lastFrame = millis();
  if (screens[s].found) screens[s].nextRow = 0;
}

// sends the entire picture, only used in special cases like startup where 
// inputs aren't used/slight delays are okay
void sendNow(ScreenId s) {
  if (screens[s].found) screens[s].dev->sendBuffer();
  screens[s].nextRow = -1;
  screens[s].lastFrame = millis();
}

// sends one strip when called
void service() {
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t s = (serviceTurn + i) % 2;
    ScreenState &st = screens[s];
    if (st.nextRow < 0) continue;            // this screen has nothing to send
    st.dev->updateDisplayArea(0, st.nextRow, 16, 1);   // send one strip: full width, 8 pixels tall
    if (++st.nextRow >= 8) st.nextRow = -1;  // checks if 8 strips are done, restarts if so
    serviceTurn = (s + 1) % 2;   // switches to the next screen after
    return;
  }
}

//  helper functions for drawing different elements that the screens use (shortens code)

// --------------

// Write text centred left to right, y = where the bottom of the letters sit
void drawCentered(U8G2 &d, int y, const char *text) {
  int w = d.getStrWidth(text);
  d.drawStr((128 - w) / 2, y, text);
}

// A white bar across the top of the screen w/ black writing on it
void drawHeader(U8G2 &d, const char *left, const char *right = nullptr) {
  d.setFont(u8g2_font_6x10_tr);
  d.setDrawColor(1);          // 1 = white
  d.drawBox(0, 0, 128, 11);       // the white bar
  d.setDrawColor(0);           // 0 = black text
  d.drawStr(2, 9, left);
  if (right) d.drawStr(126 - d.getStrWidth(right), 9, right);
  d.setDrawColor(1);              // back to white
}

// A progress bar 0.0 empty, 1.0 is full
void drawBar(U8G2 &d, int x, int y, int w, int h, float amount) {
  if (amount < 0) amount = 0;
  if (amount > 1) amount = 1;
  d.drawFrame(x, y, w, h);           // the outline
  int fill = (int)((w - 4) * amount + 0.5f);
  if (fill > 0) d.drawBox(x + 2, y + 2, fill, h - 4);  // the filled part
}

// A bar that grows left or right from the middle, for settings that
// can be negative or positive. goes from -1.0 to +1.0
void drawBipolarBar(U8G2 &d, int x, int y, int w, int h, float amount) {
  if (amount < -1) amount = -1;
  if (amount > 1) amount = 1;
  d.drawFrame(x, y, w, h);
  int mid = x + w / 2;
  d.drawVLine(mid, y - 2, h + 4);   // a line marking the middle (at 0.0)
  int len = (int)((w / 2 - 2) * fabsf(amount) + 0.5f);
  if (len > 0) {
    if (amount > 0) d.drawBox(mid, y + 2, len, h - 4);      // grows right
    else            d.drawBox(mid - len, y + 2, len, h - 4);   // grows left
  }
}

// welcome screen, says vertex synth 
void drawSplash(const char *bottomLine) {
  U8G2 &t = get(TOP);
  t.clearBuffer();
  t.setFont(u8g2_font_helvB14_tr);  // big bold letters
  drawCentered(t, 30, "vertex");
  t.setFont(u8g2_font_6x10_tr);   // small letters
  drawCentered(t, 44, "SYNTH");
  drawCentered(t, 62, "prototype 1 // 2026");
  sendNow(TOP);

  U8G2 &b = get(BOTTOM);
  b.clearBuffer();
  b.setFont(u8g2_font_6x10_tr);
  drawCentered(b, 16, "6-voice polyphonic synthesizer");
  drawCentered(b, 44, bottomLine);
  sendNow(BOTTOM);
}

} // namespace Display
