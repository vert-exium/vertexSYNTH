//  voices.h - manager for the voices, decides which one to use for a pressed note

// There are 3 modes (changed w/ the VOICE button):

// Poly: up to 6 different notes at once, if all are being used then the
//       voice that's been active for the longest gets replaced with the new note

// Mono: one note at a time. If you hold a a note and press another, 
//       it'll slide to the new note

// Unison: like mono but 6 voices play the same note with a slight 
//          variation in pitch for each voice

//  Also handled in this script:
//    glide: notes slide smoothly from one pitch to the next
//    sustain: notes keep ringing after you let go of the key (the
//    sustain pedal or the HOLD button), until sustain is turned off

#pragma once
#include <Arduino.h>
#include "config.h"
#include "synth.h"

enum VoiceMode : uint8_t { MODE_POLY, MODE_MONO, MODE_UNISON, NUM_VOICE_MODES }; // tracks current mode
const char* const VOICE_MODE_NAMES[NUM_VOICE_MODES] = { "POLY", "MONO", "UNISON" };


class VoiceManager {
 public:
  // Clears everything and starts in poly mode
  void begin() {
    for (uint8_t i = 0; i < NUM_VOICES; i++) {
      voice_[i] = Voice();
    }
    for (uint8_t n = 0; n < 128; n++) keyDown_[n] = false;
    setMode(MODE_POLY);
  }

  // notes coming in (from the keyboard/arp)
  // note = 0-127, velocity = 1-127
  void noteOn(uint8_t note, uint8_t velocity) {
    if (note > 127) return;
    if (velocity == 0) { noteOff(note); return; }   // velocity 0 means note is let go
    keyDown_[note] = true;
    float vel = velocity / 127.0f;                  // turn 1-127 into 0.0-1.0
    if (mode_ == MODE_POLY) polyNoteOn(note, vel);
    else                    monoNoteOn(note, vel);
  }

  void noteOff(uint8_t note) {
    if (note > 127) return;
    keyDown_[note] = false;
    if (mode_ == MODE_POLY) polyNoteOff(note);
    else                    monoNoteOff(note);
  }

  // Handles sustain (on bool)
  void setSustain(bool on) {
    if (on == sustain_) return;
    sustain_ = on;
    if (on) return;
    // Release every key not being held when sustain is off
    if (mode_ == MODE_POLY) {
      for (uint8_t i = 0; i < NUM_VOICES; i++) {
        if (voice_[i].sustained && !keyDown_[voice_[i].note]) release(i);
      }
    } else if (stackSize_ == 0) {
      releaseMono();
    }
  }
  bool sustain() const { return sustain_; }

  // Lets go of every note
  void allNotesOff() {
    for (uint8_t i = 0; i < NUM_VOICES; i++) release(i);
    for (uint8_t n = 0; n < 128; n++) keyDown_[n] = false;
    stackSize_ = 0;
    monoGate_ = false;
  }

  // Switch between poly, mono, and unison
  void setMode(uint8_t m) {
    if (m >= NUM_VOICE_MODES) return;
    allNotesOff();
    mode_ = (VoiceMode)m;
    // Adjust each voice's volume so every mode is about equally loud
    if (mode_ == MODE_POLY)       Synth::setVoiceGain(0.28f);
    else if (mode_ == MODE_MONO)  Synth::setVoiceGain(0.45f);
    else                          Synth::setVoiceGain(0.18f);
  }
  VoiceMode mode() const { return mode_; }

  void setGlide(float ms) { glideMs_ = ms; }      // slide time
  void setUnisonDetune(float cents) { unisonCents_ = cents; }

  // Moves sliding notes slightly closer to their target
  void update(float dtMs) {
    // k = how much of the remaining distance to cover this time
    float k = 1.0f;
    if (glideMs_ > 0.5f) k = 1.0f - expf(-dtMs / (glideMs_ / 3.0f));
    for (uint8_t i = 0; i < NUM_VOICES; i++) {
      Voice &v = voice_[i];
      v.pitch += (v.target - v.pitch) * k;
      Synth::voiceSetPitch(i, v.pitch + detuneFor(i));
    }
  }

  // Checks which voices are making sound right now
  uint8_t activeMask() const {
    uint8_t m = 0;
    for (uint8_t i = 0; i < NUM_VOICES; i++) if (Synth::voiceActive(i)) m |= (1 << i);
    return m;
  }

 private:
  // Stores info for every voice
  struct Voice {
    int8_t   note = -1; // which note it's playing (-1 = none)
    bool     gate = false;  // whether the key is still held down
    bool     sustained = false; // if the key is let go, but sustain is keeping it on
    uint32_t age = 0;  // when it started (larger # is more recent)
    float    pitch = 60;   // the current pitch
    float    target = 60;   // the pitch it's sliding toward
  };

  Voice     voice_[NUM_VOICES];
  bool      keyDown_[128];   // which keyboard keys are held right now
  VoiceMode mode_ = MODE_POLY;
  bool      sustain_ = false;
  float     glideMs_ = 0;
  float     unisonCents_ = 15;
  uint32_t  ageCounter_ = 0;  // goes up by one for each new note
  float     lastPitch_ = -1;   // the last note played (glide starts from here)

  // For mono & unison: the list of keys being held, newest at the end
  uint8_t   stack_[16];
  uint8_t   stackSize_ = 0;
  bool      monoGate_ = false; // is the mono/unison note sounding?

  // Unison: spread the 6 voices evenly
  float detuneFor(uint8_t i) const {
    if (mode_ != MODE_UNISON || NUM_VOICES < 2) return 0;
    float spread = (i - (NUM_VOICES - 1) / 2.0f) / ((NUM_VOICES - 1) / 2.0f);  // -1 ... +1
    return spread * unisonCents_ / 100.0f;
  }

  // Start voice i. "from" = the pitch to slide from (-1 = no earlier note)
  void start(uint8_t i, uint8_t note, float vel, float from) {
    Voice &v = voice_[i];
    v.note = note;
    v.gate = true;
    v.sustained = false;
    v.age = ++ageCounter_;
    v.target = note;
    // With glide on, start at the previous note and slide; otherwise start right on the note
    v.pitch = (glideMs_ > 0.5f && from >= 0) ? from : note;
    Synth::voiceOn(i, v.pitch + detuneFor(i), vel);
  }

  // Let voice i release & fade
  void release(uint8_t i) {
    voice_[i].gate = false;
    voice_[i].sustained = false;
    Synth::voiceOff(i);
  }

  // Poly mode:
  // Pick a voice for a new note
  uint8_t findVoice() {
    // Priority of voices to use/replace:
    // 1: a voice that's completely silent (the one silent longest)
    // 2: a voice that's fading out
    // 3: take the voice that's been playing longest
    int best = -1;
    uint32_t bestAge = 0xFFFFFFFF;
    for (uint8_t pass = 0; pass < 3 && best < 0; pass++) {
      for (uint8_t i = 0; i < NUM_VOICES; i++) {
        const Voice &v = voice_[i];
        bool ok = (pass == 0) ? (!v.gate && !Synth::voiceActive(i))
                : (pass == 1) ? (!v.gate)
                : true;
        if (ok && v.age < bestAge) { best = i; bestAge = v.age; }
      }
    }
    return (uint8_t)best;
  }

  void polyNoteOn(uint8_t note, float vel) {
    // Checks if the note is already playing, if so it'll reuse that voice
    for (uint8_t i = 0; i < NUM_VOICES; i++) {
      if (voice_[i].note == (int8_t)note && (voice_[i].gate || Synth::voiceActive(i))) {
        start(i, note, vel, lastPitch_);
        lastPitch_ = note;
        return;
      }
    }
    start(findVoice(), note, vel, lastPitch_);
    lastPitch_ = note;
  }

  void polyNoteOff(uint8_t note) {
    for (uint8_t i = 0; i < NUM_VOICES; i++) {
      Voice &v = voice_[i];
      if (v.note != (int8_t)note || !v.gate) continue;
      if (sustain_) v.sustained = true; // sustain is on: keep it ringing
      else          release(i);
    }
  }

  // Mono/unison:
  
  uint8_t monoVoiceCount() const { return (mode_ == MODE_UNISON) ? NUM_VOICES : 1; }

  // Take a note out of the held keys list
  void stackRemove(uint8_t note) {
    uint8_t j = 0;
    for (uint8_t i = 0; i < stackSize_; i++) if (stack_[i] != note) stack_[j++] = stack_[i];
    stackSize_ = j;
  }

  // Move the playing note to a new pitch without restarting it
  void monoGlideTo(uint8_t note) {
    for (uint8_t i = 0; i < monoVoiceCount(); i++) {
      voice_[i].note = note;
      voice_[i].target = note;
      if (glideMs_ <= 0.5f) voice_[i].pitch = note;   // no glide = jump to the pitch
    }
    lastPitch_ = note;
  }

  void monoNoteOn(uint8_t note, float vel) {
    stackRemove(note);
    if (stackSize_ < sizeof(stack_)) stack_[stackSize_++] = note;  // add it to the end of the list
    if (monoGate_) {
      monoGlideTo(note); // already playing: just move to the new note
    } else {
      monoGate_ = true;   // nothing playing: start new note
      for (uint8_t i = 0; i < monoVoiceCount(); i++) start(i, note, vel, lastPitch_);
      lastPitch_ = note;
    }
  }

  void monoNoteOff(uint8_t note) {
    stackRemove(note);
    if (stackSize_ > 0) {
      if (monoGate_) monoGlideTo(stack_[stackSize_ - 1]);   // go back to the key still held
      return;
    }
    if (!sustain_) releaseMono();   // no keys left: fade out (unless sustain is on)
  }

  void releaseMono() {
    if (!monoGate_) return;
    monoGate_ = false;
    for (uint8_t i = 0; i < monoVoiceCount(); i++) release(i);
  }
};


VoiceManager voices;
