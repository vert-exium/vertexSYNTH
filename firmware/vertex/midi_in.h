//  midi_in.h

// Listens to input from the Teensy's onboard USB and the USB host port
//
// It sends messages to the rest of the program, all it does is detects keypresses
#pragma once
#include <Arduino.h>
#include <USBHost_t36.h>

#if !defined(MIDI_INTERFACE)
#error "Set tools -> USB type to serial + MIDI + audio & recompile"
#endif

namespace MidiIn {

// Defining where to send each action:
struct Handlers {
  void (*noteOn)(uint8_t channel, uint8_t note, uint8_t velocity);   // key pressed
  void (*noteOff)(uint8_t channel, uint8_t note);              // key let go
  void (*controlChange)(uint8_t channel, uint8_t cc, uint8_t value); // a knob/slider moved
  void (*pitchBend)(uint8_t channel, int value);   // pitch wheel: -8192 to +8191 
  void (*clock)();
  void (*start)();     // music software pressed play
  void (*stop)();      // music software pressed stop
};

USBHost              usbHost;      // the USB host port
USBHub               hub1(usbHost);      // allows a USB hub between the Teensy and keyboard
MIDIDevice_BigBuffer hostMidi(usbHost);   // a USB keyboard plugged into the host port

Handlers handlers = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
uint32_t lastMessageMs = 0;
uint8_t  lastSource = 0;  // 0 = nothing, 1 = computer USB, 2 = keyboard on host port
char     lastText[28] = "no MIDI yet";  // the last message as text, for the screen

// Deals with one message from either port
template <typename Port>
void handle(Port &port, uint8_t source) {
  uint8_t type = port.getType();      // what type of message
  uint8_t ch   = port.getChannel();   // which MIDI channel (1-16)
  uint8_t d1   = port.getData1();     // first number (e.g. which note)
  uint8_t d2   = port.getData2();     // second number (e.g. how hard)

  if (type != port.Clock) {
    lastMessageMs = millis();
    lastSource = source;
  }

  if (type == port.NoteOn && d2 > 0) {
    snprintf(lastText, sizeof(lastText), "NOTE ON  %3d v%3d", d1, d2);
    if (handlers.noteOn) handlers.noteOn(ch, d1, d2);
  } else if (type == port.NoteOff || type == port.NoteOn) {   // excludes "note on" w/ zero velocity 
    snprintf(lastText, sizeof(lastText), "NOTE OFF %3d", d1);
    if (handlers.noteOff) handlers.noteOff(ch, d1);
  } else if (type == port.ControlChange) {
    snprintf(lastText, sizeof(lastText), "CC %3d = %3d", d1, d2);
    if (handlers.controlChange) handlers.controlChange(ch, d1, d2);
  } else if (type == port.PitchBend) {
    int value = ((int)d1 | ((int)d2 << 7)) - 8192;  // joins two halfs of the wheel pos
    snprintf(lastText, sizeof(lastText), "BEND %+5d", value);
    if (handlers.pitchBend) handlers.pitchBend(ch, value);
  } else if (type == port.Clock) {
    if (handlers.clock) handlers.clock();
  } else if (type == port.Start || type == port.Continue) {
    snprintf(lastText, sizeof(lastText), "START");
    if (handlers.start) handlers.start();
  } else if (type == port.Stop) {
    snprintf(lastText, sizeof(lastText), "STOP");
    if (handlers.stop) handlers.stop();
  }
}

// Starts host port and sets up where to send messages
void begin(const Handlers &h) {
  handlers = h;
  usbHost.begin();
}

// Checks both ports for new messages
void poll() {
  // Limits it to 32 messages at time to avoid lag/freezing
  for (uint8_t i = 0; i < 32 && usbMIDI.read(); i++) handle(usbMIDI, 1);
  usbHost.Task();
  for (uint8_t i = 0; i < 32 && hostMidi.read(); i++) handle(hostMidi, 2);
}

// For the screens:
const char *lastMessage() { return lastText; }
const char *lastSourceName() {
  return lastSource == 1 ? "USB" : lastSource == 2 ? "KEYBOARD" : "-";
}
// Shows an activity dot on the screen if a message arrived in the past 150ms
bool recentlyActive(uint32_t ms = 150) { return lastSource != 0 && (millis() - lastMessageMs) < ms; }

} // namespace MidiIn
