//  vertex SYNTH firmware 1.0


// Current state:
// All 24 knobs change the sound
// SHIFT changes each knob's function
// pushing a knob shows it's value, SHIFT and push resets it
// ENGINE changes the engine
// HOLD makes notes keep playing after being let go
// SHIFT + HOLD stops all sounds
// turning a knob faster makes it more sensitive

#include "config.h"
#include "inputs.h"
#include "display.h"
#include "synth.h"
#include "voices.h"
#include "midi_in.h"
#include "params.h"
#include "ui.h"

bool     holdOn = false;  // whether the HOLD button is pressed
bool     pedalDown = false; // whether sustain pedal is held down
uint32_t lastTurnMs[NUM_KNOBS]; // when each knob last turned (to increase sensitivity)
elapsedMicros controlTimer; // stopwatch for the 2 ms updates

bool shiftHeld() { return Inputs::buttonHeld(BTN_SHIFT); }
// Which setting a knob controls right now (shift or regular function)
uint8_t knobParam(uint8_t knob) { return shiftHeld() ? KNOB_MAP[knob].shift : KNOB_MAP[knob].normal; }

void updateLatch() { voices.setSustain(holdOn || pedalDown); }

// MIDI
// Whether to listen to a MIDI channel, 0 listens to all channels
bool channelOk(uint8_t ch) {
  int want = Params::get(P_MIDI_CH);
  return want == 0 || want == ch;
}
void onNoteOn(uint8_t ch, uint8_t note, uint8_t vel) { if (channelOk(ch)) voices.noteOn(note, vel); }
void onNoteOff(uint8_t ch, uint8_t note)             { if (channelOk(ch)) voices.noteOff(note); }
void onControlChange(uint8_t ch, uint8_t cc, uint8_t value) {
  if (!channelOk(ch)) return;
  if (cc == 1)  Synth::setModWheel(value / 127.0f); // mod wheel
  if (cc == 64) { pedalDown = value >= 64; updateLatch(); } // sustain pedal
  if (cc == 120 || cc == 123) voices.allNotesOff(); // stop all notes
}
void onPitchBend(uint8_t ch, int value) {
  if (channelOk(ch)) Synth::setPitchBend(value / 8192.0f * Params::get(P_BEND_RANGE));
}

// Front panel
// Makes faster turning more sensitive, except for knobs which have a few options
int accelerate(uint8_t knob, uint8_t param, int detents) {
  uint32_t now = millis();
  uint32_t dt = now - lastTurnMs[knob]; // time since a knob changed
  lastTurnMs[knob] = now;
  int range = PARAMS[param].max - PARAMS[param].min;
  if (range < 24) return detents;
  if (dt < 30) return detents * 4; // 4x sensitivity
  if (dt < 70) return detents * 2; // 2x sensitivity
  return detents;
}

// Handles every event on the to do list
void handleEvent(const Inputs::Event &e) {
  using namespace Inputs;
  bool shift = shiftHeld();

  if (e.type == EV_TURN && e.id < NUM_KNOBS) { // a knob turned
    uint8_t p = knobParam(e.id);
    if (p == P_NONE) return;
    Params::change(p, accelerate(e.id, p, e.value));
    UI::touch(p);
  } else if (e.type == EV_PRESS && e.id < NUM_KNOBS) { // a knob was pushed
    uint8_t p = knobParam(e.id);
    if (p == P_NONE) return;
    if (shift) Params::reset(p);
    UI::touch(p);
  } else if (e.type == EV_BUTTON_DOWN) { // a front button was pressed
    switch (e.id) {
      case BTN_ENGINE: {
        int n = Synth::NUM_ENGINES;
        Params::set(P_ENGINE, (Params::get(P_ENGINE) + (shift ? n - 1 : 1)) % n);
        UI::touch(P_ENGINE);
        break;
      }
      case BTN_VOICE:
        Params::set(P_VOICE_MODE, (Params::get(P_VOICE_MODE) + 1) % NUM_VOICE_MODES);
        UI::touch(P_VOICE_MODE);
        break;
      case BTN_HOLD:
        if (shift) { holdOn = false; pedalDown = false; updateLatch(); voices.allNotesOff();
                     UI::message("ALL NOTES OFF", "", 1000); }
        else       { holdOn = !holdOn; updateLatch(); }
        break;
      case BTN_SAVE: UI::message("PRESETS", "not implemented", 1000); break;
      case BTN_ARP:  UI::message("ARPEGGIATOR", "not implemented", 1000); break;
      default: break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Inputs::begin();
  Display::begin();
  Display::drawSplash("firmware 1.0");

  Synth::begin();
  voices.begin();
  Params::begin(); // every setting to its starting value, sent to the sound
  Synth::setMasterVolume(Inputs::volume());

  MidiIn::Handlers h = { onNoteOn, onNoteOff, onControlChange, onPitchBend, nullptr, nullptr, nullptr };
  MidiIn::begin(h);
  delay(800);
  Serial.println(F("\n=== vertexSYNTH firmware 1.0 ===  (type p to list parameters)"));
}

void loop() {
  // knobs and buttons
  Inputs::update();
  Inputs::Event e;
  while (Inputs::getEvent(e)) handleEvent(e);
  if (Inputs::volumeChanged()) Synth::setMasterVolume(Inputs::volume());

  // MIDI
  MidiIn::poll();

  // every 2 ms: LFO, sliding notes, pitch
  if (controlTimer >= 2000) {
    float dtMs = controlTimer / 1000.0f;
    controlTimer = 0;
    if (dtMs > 50) dtMs = 50;
    voices.update(dtMs);
    Synth::update(dtMs);
  }

  // tell the screens what to show, then let them draw
  UI::status.presetName   = "INIT";
  UI::status.presetNumber = -1;
  UI::status.modified     = Params::modified;
  UI::status.hold         = holdOn || pedalDown;
  UI::status.shift        = shiftHeld();
  UI::status.midiActivity = MidiIn::recentlyActive();
  UI::status.voiceMask    = voices.activeMask();
  UI::update();
  Display::service();

  // Serial Monitor letters: p = list settings, r = raw pins, c = processor use
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'p') Params::printAll(Serial);
    if (c == 'r') Inputs::printRaw(Serial);
    if (c == 'c') Serial.printf("CPU %.1f%% (max %.1f%%)\n", Synth::cpuUsage(), Synth::cpuUsageMax());
  }
}
