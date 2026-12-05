//  ui.h 



// Top screen:
// Shows engine & voice mode
// Preset number
// Preset name
// Which voices are playing, HOLD, ARP, and current tempo

// Lower screen:
//  When a knob is turned, it shows the setting (or envelope), it goes back
//  to showing envelope and a volume meter after 2.5s
#pragma once
#include <Arduino.h>
#include "display.h"
#include "params.h"

namespace UI {

// Data for the top screen
struct Status {
  const char *presetName = "INIT";
  int   presetNumber = -1;        // -1 = don't show a number
  bool  modified = false;        // show the * (unsaved preset)
  bool  browsing = false;      // turning DATA to choose a preset
  int   browseNumber = 0;
  const char *browseName = "";
  bool  saveConfirm = false;    // SAVE pressed once, waiting for a 2nd press
  int   saveNumber = 0;
  bool  arpOn = false;
  const char *arpMode = "";
  bool  hold = false;
  int   tempo = 120;
  bool  externalClock = false;    // following tempo from music software
  bool  shift = false;      // SHIFT is being held
  bool  midiActivity = false;    // MIDI data just arrived (blinks a dot)
  uint8_t voiceMask = 0;     // one bit per voice that's playing
  const char *learnParam = nullptr;  // MIDI learn: the setting waiting for a keyboard knob
};
Status status;

const uint16_t PARAM_SHOW_MS = 2500;  // how long a changed setting stays on the lower screen

uint8_t  touchedParam = P_NONE;  // the setting most recently touched
uint32_t touchedAt = 0;
char     msgLine1[24] = ""; // popup message text
char     msgLine2[24] = "";
uint32_t msgUntil = 0;    // when the popup disappears
uint32_t lastSig[2] = { 0, 0 };  // trakcs what each screen showed last
uint32_t lastDraw[2] = { 0, 0 };  // when each screen was last drawn

// Shows a setting on the lower screen
void touch(uint8_t id) {
  if (id == P_NONE) return;
  touchedParam = id;
  touchedAt = millis();
}

// Shows a popup message on the top screen for a while for x ms
void message(const char *line1, const char *line2 = "", uint16_t ms = 1500) {
  strncpy(msgLine1, line1, sizeof(msgLine1) - 1);
  msgLine1[sizeof(msgLine1) - 1] = 0;
  strncpy(msgLine2, line2, sizeof(msgLine2) - 1);
  msgLine2[sizeof(msgLine2) - 1] = 0;
  msgUntil = millis() + ms;
}

// Stores a fingerprint, a number of all info that's on the screen. If this number
// is changed then the screen updates, otherwise it stays the same
inline uint32_t mix(uint32_t h, uint32_t x) { return (h ^ x) * 16777619u; }  // mixes in one value into the fingerprint
uint32_t mixStr(uint32_t h, const char *s) {   // mixes in a piece of text
  if (!s) return mix(h, 0);
  while (*s) h = mix(h, (uint8_t)*s++);
  return h;
}

// A small label box. inverted makes it a white box with black text, returns the width
int drawTag(U8G2 &d, int x, int y, const char *text, bool inverted) {
  int w = d.getStrWidth(text) + 4;
  if (inverted) {
    d.drawBox(x, y - 8, w, 10);
    d.setDrawColor(0);
    d.drawStr(x + 2, y, text);
    d.setDrawColor(1);
  } else {
    d.drawFrame(x, y - 8, w, 10);
    d.drawStr(x + 2, y, text);
  }
  return w;
}
// Draws an envelope. base is which envelope (P_F_ATK or P_A_ATK), and
// highlight is which part (attack, decay, sustain, release) gets drawn thicker
void drawEnvelope(U8G2 &d, uint8_t base, int highlight, int x, int y, int w, int h) {
  int a = Params::get(base), dc = Params::get(base + 1), r = Params::get(base + 3);
  float s = Params::get(base + 2) / 127.0f;
  int seg = w / 4;     // the max length of one segment
  int aw = 1 + a * (seg - 1) / 127;   // attack width
  int dw = 1 + dc * (seg - 1) / 127;   // decay width
  int sw = w - aw - dw - (1 + r * (seg - 1) / 127); // sustain gets whatever space is left
  int rw = 1 + r * (seg - 1) / 127;   // release width
  int bottom = y + h - 1;
  int sy = bottom - (int)(s * (h - 1)); // height of the sustain level
  int x1 = x + aw, x2 = x1 + dw, x3 = x2 + sw, x4 = x3 + rw;
  // The 5 corner points of the shape
  int px[5] = { x, x1, x2, x3, x4 };
  int py[5] = { bottom, y, sy, sy, bottom };
  for (int i = 0; i < 4; i++) {
    d.drawLine(px[i], py[i], px[i + 1], py[i + 1]);
    if (i == highlight) {   // draw extra lines so it's thicker
      d.drawLine(px[i], py[i] - 1, px[i + 1], py[i + 1] - 1);
      d.drawLine(px[i] + 1, py[i], px[i + 1] + 1, py[i + 1]);
    }
  }
  d.drawHLine(x, bottom, w);  // a flat line along the bottom
}

//  Top screen. Shows whichever of these applies (whichever is highest priority)
//  pop up message > MIDI learn > save prompt > preset browser > normal page
void drawTop(U8G2 &d) {
  d.clearBuffer();
  d.setFont(u8g2_font_6x10_tr);
  char buf[24];

  // 1. pop up
  if (millis() < msgUntil) {
    d.drawFrame(0, 0, 128, 64);
    d.setFont(u8g2_font_helvB14_tr);
    if (d.getStrWidth(msgLine1) > 124) d.setFont(u8g2_font_6x10_tr); // uses smaller letters if it's too wide
    Display::drawCentered(d, 30, msgLine1);
    d.setFont(u8g2_font_6x10_tr);
    Display::drawCentered(d, 50, msgLine2);
    return;
  }

  // 2. MIDI learn
  if (status.learnParam) {
    Display::drawHeader(d, "MIDI LEARN");
    d.setFont(u8g2_font_helvB14_tr);
    if (d.getStrWidth(status.learnParam) > 124) d.setFont(u8g2_font_6x10_tr);
    Display::drawCentered(d, 34, status.learnParam);
    d.setFont(u8g2_font_6x10_tr);
    Display::drawCentered(d, 50, "move a knob on your");
    Display::drawCentered(d, 61, "keyboard (push = cancel)");
    return;
  }

  // 3. save confirmation prompt
  if (status.saveConfirm) {
    Display::drawHeader(d, "SAVE PRESET");
    snprintf(buf, sizeof(buf), "into slot %02d ?", status.saveNumber + 1);
    Display::drawCentered(d, 30, buf);
    d.setFont(u8g2_font_helvB10_tr);
    Display::drawCentered(d, 46, status.presetName);
    d.setFont(u8g2_font_6x10_tr);
    Display::drawCentered(d, 61, "press SAVE again");
    return;
  }

  // 4. choosing a preset with DATA
  if (status.browsing) {
    Display::drawHeader(d, "LOAD PRESET");
    snprintf(buf, sizeof(buf), "%02d", status.browseNumber + 1);
    d.drawStr(2, 24, buf);
    d.setFont(u8g2_font_helvB14_tr);
    Display::drawCentered(d, 42, status.browseName);
    d.setFont(u8g2_font_6x10_tr);
    Display::drawCentered(d, 61, "push DATA to load");
    return;
  }

  // 5. the normal status page
  const char *engine = Synth::ENGINE_NAMES[Params::get(P_ENGINE)];
  const char *mode = VOICE_MODE_NAMES[Params::get(P_VOICE_MODE)];
  Display::drawHeader(d, engine, status.shift ? ">> SHIFT <<" : mode);

  if (status.presetNumber >= 0) {
    snprintf(buf, sizeof(buf), "%02d", status.presetNumber + 1); 
    d.drawStr(2, 23, buf);
  }
  if (status.midiActivity) d.drawDisc(123, 18, 2); // small dot that blinks when MIDI data arrives

  d.setFont(u8g2_font_helvB14_tr);
  snprintf(buf, sizeof(buf), "%s%s", status.presetName, status.modified ? "*" : "");
  if (d.getStrWidth(buf) > 126) d.setFont(u8g2_font_6x10_tr);
  Display::drawCentered(d, 41, buf);

  // bottom row, one small box per voice, filled ones are playing voices
  d.setFont(u8g2_font_6x10_tr);
  for (uint8_t i = 0; i < NUM_VOICES; i++) {
    int x = 2 + i * 8;
    if (status.voiceMask & (1 << i)) d.drawBox(x, 54, 6, 8);
    else                             d.drawFrame(x, 54, 6, 8);
  }
  int x = 4 + NUM_VOICES * 8; // labels go after the boxes
  if (status.hold)  x += drawTag(d, x, 62, "HOLD", true) + 2;
  if (status.arpOn) {
    x += drawTag(d, x, 62, "ARP", true) + 2;
    if (status.externalClock) snprintf(buf, sizeof(buf), "EXT"); // tempo comes from music software
    else snprintf(buf, sizeof(buf), "%d", status.tempo);
    d.drawStr(127 - d.getStrWidth(buf), 62, buf);
  }
}

// The top screen fingerprint
uint32_t topSignature() {
  uint32_t h = 2166136261u; // starting number
  bool msg = millis() < msgUntil;
  h = mix(h, msg);
  if (msg) { h = mixStr(h, msgLine1); h = mixStr(h, msgLine2); }
  h = mixStr(h, status.presetName);
  h = mix(h, status.presetNumber); h = mix(h, status.modified);
  h = mix(h, status.browsing); h = mix(h, status.browseNumber); h = mixStr(h, status.browseName);
  h = mix(h, status.saveConfirm); h = mix(h, status.saveNumber);
  h = mix(h, status.arpOn); h = mix(h, status.hold); h = mix(h, status.tempo);
  h = mix(h, status.externalClock);h = mix(h, status.shift); h = mix(h, status.midiActivity);
  h = mix(h, status.voiceMask); h = mixStr(h, status.learnParam);
  h = mix(h, Params::get(P_ENGINE)); h = mix(h, Params::get(P_VOICE_MODE));
  return h;
}

//  Lower screen
// Checks if a setting has been touched in the last 2.5s
bool showingParam() {
  return touchedParam != P_NONE && (millis() - touchedAt) < PARAM_SHOW_MS;
}

// Shows one setting: name at the top, value in big letters, and a picture under it
void drawParam(U8G2 &d, uint8_t id) {
  char buf[24];
  const ParamDef &def = PARAMS[id];
  Display::drawHeader(d, Params::name(id), status.shift ? "SHIFT" : nullptr);

  Params::format(id, buf, sizeof(buf));
  d.setFont(u8g2_font_helvB14_tr);
  Display::drawCentered(d, 34, buf);
  d.setFont(u8g2_font_6x10_tr);

  if (id >= P_F_ATK && id <= P_A_REL) {
    // envelope knobs: draws the whole shape, with the part getting updated thicker
    uint8_t base = (id <= P_F_REL) ? P_F_ATK : P_A_ATK;
    drawEnvelope(d, base, id - base, 4, 40, 120, 23);
  } else if (def.format == F_OPTION) {
    // word lists: one dot per choice, the chosen one filled in
    int count = def.max - def.min + 1;
    int spacing = 12;
    int x0 = 64 - (count - 1) * spacing / 2; // center the row of dots
    for (int i = 0; i < count; i++) {
      if (i == Params::get(id) - def.min) d.drawDisc(x0 + i * spacing, 52, 4);
      else d.drawCircle(x0 + i * spacing, 52, 3);
    }
  } else if (def.format == F_BIPOLAR || def.min < 0) {
    // the bar grows from the middle for settings that can go negative
    int limit = (def.max > -def.min) ? def.max : -def.min; // the bigger side of the range
    float amount = (float)Params::get(id) / (float)limit;
    Display::drawBipolarBar(d, 4, 46, 120, 12, amount);
  } else {
    // everything else is a normal bar
    Display::drawBar(d, 4, 46, 120, 12, Params::normalized(id));
  }
}

// Lower screen when idle
void drawIdle(U8G2 &d) {
  char buf[24];
  Params::format(P_CUTOFF, buf, sizeof(buf));
  Display::drawHeader(d, "FILTER  ENV    AMP", nullptr);
  d.setFont(u8g2_font_6x10_tr);
  drawEnvelope(d, P_F_ATK, -1, 2, 16, 60, 26); // filter envelope on the left
  drawEnvelope(d, P_A_ATK, -1, 66, 16, 60, 26); // volume envelope on the right
  // brightness value and output volume meter along the bottom
  d.drawStr(2, 62, buf);
  Display::drawBar(d, 56, 54, 70, 9, sqrtf(Synth::peakLevel()));
}

// Lower screen fingerprint
uint32_t bottomSignature() {
  uint32_t h = 2166136261u;
  if (showingParam()) {
    h = mix(h, 1); h = mix(h, touchedParam); h = mix(h, Params::get(touchedParam));
    h = mix(h, status.shift); h = mix(h, Params::get(P_ENGINE));
    if (touchedParam >= P_F_ATK && touchedParam <= P_A_REL) {
      for (uint8_t i = P_F_ATK; i <= P_A_REL; i++) h = mix(h, Params::get(i));
    }
  } else {
    h = mix(h, 2);
    for (uint8_t i = P_F_ATK; i <= P_A_REL; i++) h = mix(h, Params::get(i));
    h = mix(h, Params::get(P_CUTOFF));
    h = mix(h, (uint32_t)(sqrtf(Synth::peakLevel()) * 30.0f)); // the meter moves in 30 steps
  }
  return h;
}

// Redraw a screen if it changed and once a second
void update() {
  uint32_t now = millis();
  // top screen
  if (Display::canDraw(Display::TOP)) {
    uint32_t sig = topSignature();
    if (sig != lastSig[0] || now - lastDraw[0] > 1000) {
      lastSig[0] = sig; lastDraw[0] = now;
      drawTop(Display::get(Display::TOP));
      Display::send(Display::TOP);
    }
  }
  // lower screen
  if (Display::canDraw(Display::BOTTOM)) {
    uint32_t sig = bottomSignature();
    if (sig != lastSig[1] || now - lastDraw[1] > 1000) {
      lastSig[1] = sig; lastDraw[1] = now;
      U8G2 &d = Display::get(Display::BOTTOM);
      d.clearBuffer();
      if (showingParam()) drawParam(d, touchedParam);
      else                drawIdle(d);
      Display::send(Display::BOTTOM);
    }
  }
}

} // namespace UI
