//  params.h 

// Stores every parameter (cutoff, wave shape, reverb time, etc.)
// Stored as a whole number with a min/max value and a starting value 

// When a knob is turned, the value changes, and applyParam() translates
// it into a usable unit (hz, ms, etc.)


#pragma once
#include <Arduino.h>
#include "config.h"
#include "synth.h"
#include "voices.h"

// A name for every setting
enum ParamId : uint8_t {
  // oscillators
  P_OSC1_WAVE, P_OSC1_OCT, P_OSC2_WAVE, P_OSC2_OCT, P_OSC2_SEMI, P_OSC2_FINE,
  P_OSC_MIX, P_NOISE, P_PW, P_PWM, P_GLIDE, P_UNISON_DETUNE,
  // LFOs
  P_LFO_RATE, P_LFO_WAVE, P_LFO_PITCH, P_LFO_AMP, P_LFO_FILTER,
  // effects (delay & reverb)
  P_DLY_TIME, P_DLY_FDBK, P_DLY_MIX, P_REV_SIZE, P_REV_DAMP, P_REV_MIX,
  // filter
  P_CUTOFF, P_FILTER_MODE, P_RESO, P_VEL_FILTER, P_ENV_AMT, P_VEL_AMP, P_KEYTRACK,
  // envelopes
  P_F_ATK, P_F_DEC, P_F_SUS, P_F_REL,
  P_A_ATK, P_A_DEC, P_A_SUS, P_A_REL,
  // playing
  P_BEND_RANGE, P_ARP_MODE, P_ARP_RATE, P_ARP_OCT, P_ARP_GATE,
  P_ENGINE, P_VOICE_MODE,
  // global settings
  P_TEMPO, P_MIDI_CH,
  P_COUNT,  // how many settings there are
  P_NONE = 255      
};

// Settings for units to be displayed on the screen
enum ParamFormat : uint8_t {
  F_NUMBER, // plain number
  F_PERCENT, // 0-100% 
  F_BIPOLAR, // with + or - sign
  F_OPTION,  // a word from a list (square, sine, etc.)
  F_ENV_TIME,  // a time in ms or seconds
  F_GLIDE,   // a time, or OFF
  F_CUTOFF,    // Hz or kHz
  F_LFO_HZ,  // wobbles per second
  F_DELAY_MS, // delay time in ms
  F_SEMITONES, // ___ st
  F_CENTS,   // __ ct
  F_OCTAVE,    // oct
  F_PULSE,     // pulse width in %
  F_BPM,     // beats per minute
  F_MIDI_CH,   // MIDI channel
  F_RESO    // resonance amount
};

// Data for one parameter
struct ParamDef {
  const char *name;        // short name for the screen
  int16_t min, max, def;     // min, max, and default value for it
  ParamFormat format;      // what format/unit it shows in
  const char *const *options; // the list of words, for F_OPTION settings
  bool global;   // true = whole-instrument setting, not saved in presets
};

// Word lists for the arp
const char *const ARP_MODE_NAMES[] = { "UP", "DOWN", "UP-DOWN", "RANDOM", "AS PLAYED" };
const char *const ARP_RATE_NAMES[] = { "1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32" };
const uint8_t NUM_ARP_MODES = 5;
const uint8_t NUM_ARP_RATES = 6;

// The big table, one row per setting, in the same order as ParamDef above
// Columns: name, min, max, starting value, unit/format, word list, whole instrument?
const ParamDef PARAMS[P_COUNT] = {
  { "OSC1 WAVE",     0,   4,   2, F_OPTION,    Synth::WAVE_NAMES,        false },
  { "OSC1 OCTAVE",  -2,   2,   0, F_OCTAVE,    nullptr,                  false },
  { "OSC2 WAVE",     0,   4,   2, F_OPTION,    Synth::WAVE_NAMES,        false },
  { "OSC2 OCTAVE",  -2,   2,   0, F_OCTAVE,    nullptr,                  false },
  { "OSC2 SEMI",   -12,  12,   0, F_SEMITONES, nullptr,                  false },
  { "OSC2 FINE",   -50,  50,   7, F_CENTS,     nullptr,                  false },
  { "OSC MIX",       0, 127,  64, F_PERCENT,   nullptr,                  false },
  { "NOISE",         0, 127,   0, F_PERCENT,   nullptr,                  false },
  { "PULSE WIDTH",   0, 127,   0, F_PULSE,     nullptr,                  false },
  { "LFO > PWM",     0, 127,   0, F_PERCENT,   nullptr,                  false },
  { "GLIDE",         0, 127,   0, F_GLIDE,     nullptr,                  false },
  { "UNISON DETUNE", 0,  50,  15, F_CENTS,     nullptr,                  false },

  { "LFO RATE",      0, 127,  64, F_LFO_HZ,    nullptr,                  false },
  { "LFO WAVE",      0,   4,   0, F_OPTION,    Synth::LFO_WAVE_NAMES,    false },
  { "LFO > PITCH",   0, 127,   0, F_PERCENT,   nullptr,                  false },
  { "LFO > AMP",     0, 127,   0, F_PERCENT,   nullptr,                  false },
  { "LFO > FILTER",  0, 127,   0, F_PERCENT,   nullptr,                  false },

  { "DELAY TIME",    0, 127,  80, F_DELAY_MS,  nullptr,                  false },
  { "DELAY FDBK",    0, 127,  45, F_PERCENT,   nullptr,                  false },
  { "DELAY MIX",     0, 127,   0, F_PERCENT,   nullptr,                  false },
  { "REVERB SIZE",   0, 127,  80, F_PERCENT,   nullptr,                  false },
  { "REVERB DAMP",   0, 127,  50, F_PERCENT,   nullptr,                  false },
  { "REVERB MIX",    0, 127,  20, F_PERCENT,   nullptr,                  false },

  { "CUTOFF",        0, 127,  90, F_CUTOFF,    nullptr,                  false },
  { "FILTER TYPE",   0,   2,   0, F_OPTION,    Synth::FILTER_MODE_NAMES, false },
  { "RESONANCE",     0, 127,  15, F_RESO,      nullptr,                  false },
  { "VELO > FILTER", 0, 127,   0, F_PERCENT,   nullptr,                  false },
  { "ENV AMOUNT",  -63,  63,  20, F_BIPOLAR,   nullptr,                  false },
  { "VELO > AMP",    0, 127,  64, F_PERCENT,   nullptr,                  false },
  { "KEY TRACK",     0, 127,  64, F_PERCENT,   nullptr,                  false },

  { "F.ENV ATTACK",  0, 127,   0, F_ENV_TIME,  nullptr,                  false },
  { "F.ENV DECAY",   0, 127,  70, F_ENV_TIME,  nullptr,                  false },
  { "F.ENV SUSTAIN", 0, 127,  40, F_PERCENT,   nullptr,                  false },
  { "F.ENV RELEASE", 0, 127,  70, F_ENV_TIME,  nullptr,                  false },
  { "AMP ATTACK",    0, 127,   0, F_ENV_TIME,  nullptr,                  false },
  { "AMP DECAY",     0, 127,  70, F_ENV_TIME,  nullptr,                  false },
  { "AMP SUSTAIN",   0, 127, 100, F_PERCENT,   nullptr,                  false },
  { "AMP RELEASE",   0, 127,  70, F_ENV_TIME,  nullptr,                  false },

  { "BEND RANGE",    0,  12,   2, F_SEMITONES, nullptr,                  false },
  { "ARP MODE",      0,   4,   0, F_OPTION,    ARP_MODE_NAMES,           false },
  { "ARP RATE",      0,   5,   3, F_OPTION,    ARP_RATE_NAMES,           false },
  { "ARP OCTAVES",   1,   4,   1, F_NUMBER,    nullptr,                  false },
  { "ARP GATE",      5, 100,  50, F_NUMBER,    nullptr,                  false },
  { "ENGINE",        0,   3,   0, F_OPTION,    Synth::ENGINE_NAMES,      false },
  { "VOICE MODE",    0,   2,   0, F_OPTION,    VOICE_MODE_NAMES,         false },

  { "TEMPO",        40, 240, 120, F_BPM,       nullptr,                  true  },
  { "MIDI CHANNEL",  0,  16,   0, F_MIDI_CH,   nullptr,                  true  },
};

// The layout of the panel. The normal function of each knob and then what
// they do when the SHIFT button is held
// ---------------------------------------------------------------------
struct KnobAssign { ParamId normal; ParamId shift; };
const KnobAssign KNOB_MAP[NUM_KNOBS] = {
  // Left block:
  // back row: oscillators
  { P_OSC1_WAVE,  P_OSC1_OCT      },  // K0 ENC1
  { P_OSC2_WAVE,  P_OSC2_OCT      },  // K1 ENC2
  { P_OSC2_SEMI,  P_OSC2_FINE     },  // K2 ENC3
  // row 2: tone shaping
  { P_OSC_MIX,    P_NOISE         },  // K3 ENC4
  { P_PW,         P_PWM           },  // K4 ENC17
  { P_GLIDE,      P_UNISON_DETUNE },  // K5 ENC18
  // row 3: LFO
  { P_LFO_RATE,   P_LFO_WAVE      },  // K6 ENC19
  { P_LFO_PITCH,  P_LFO_AMP       },  // K7 ENC20
  { P_LFO_FILTER, P_BEND_RANGE    },  // K8 ENC21
  // front row: delay/reverb
  { P_DLY_TIME,   P_REV_SIZE      },  // K9  ENC22
  { P_DLY_FDBK,   P_REV_DAMP      },  // K10 ENC23
  { P_DLY_MIX,    P_REV_MIX       },  // K11 ENC24
  // Right block:
  // 3 columns (dif encoder format than ^), filter, filter env, and volume env 
  { P_CUTOFF,     P_FILTER_MODE   },  // K12 ENC5
  { P_F_ATK,      P_ARP_MODE      },  // K13 ENC9
  { P_A_ATK,      P_TEMPO         },  // K14 ENC13
  { P_RESO,       P_VEL_FILTER    },  // K15 ENC6
  { P_F_DEC,      P_ARP_RATE      },  // K16 ENC10
  { P_A_DEC,      P_MIDI_CH       },  // K17 ENC14
  { P_ENV_AMT,    P_VEL_AMP       },  // K18 ENC7
  { P_F_SUS,      P_ARP_OCT       },  // K19 ENC11
  { P_A_SUS,      P_NONE          },  // K20 ENC15
  { P_KEYTRACK,   P_NONE          },  // K21 ENC8
  { P_F_REL,      P_ARP_GATE      },  // K22 ENC12
  { P_A_REL,      P_NONE          },  // K23 ENC16
};

// Translates knob pos (0-127) to correct units
// Many of them use curves instead of a straight line
namespace Units {
  // Envelope times: 0 is 1ms, 127 is 10s
    inline float envMs(int v)    { return powf(10000.0f, v / 127.0f); }
  // Glide: 0 is off, and then 5ms-2s
  inline float glideMs(int v)  { return v <= 0 ? 0.0f : 5.0f * powf(400.0f, v / 127.0f); }
  // Cutoff: 0 is 20hz, 127 is ~17,000 Hz 
  inline float cutoffHz(int v) { return 20.0f * powf(2.0f, v * 9.75f / 127.0f); }
  // LFO speed: 0 is 0.05 Hz, 127 is 20hz
  inline float lfoHz(int v)    { return 0.05f * powf(400.0f, v / 127.0f); }
  // Delay: 0 is 20 ms, 127 is 1 second
  inline float delayMs(int v)  { return 20.0f * powf(50.0f, v / 127.0f); }
  // Pulse width: 0 is 50% (square wave), 127 is 95% (very thin)
  inline float pulseDuty(int v){ return 0.5f + 0.45f * v / 127.0f; }
  // Resonance: 0 is 0.7 (none), 127 is 4.7
  inline float resoQ(int v)    { return 0.7f + 4.0f * v / 127.0f; }
  // Vibrato depth, max of 12 semitones
  inline float lfoPitchSemis(int v) { float x = v / 127.0f; return x * x * 12.0f; }
  // 0-127 -> 0.0-1.0
  inline float unit(int v)     { return v / 127.0f; }
}

namespace Params {

int16_t  values[P_COUNT];   // the current value of each setting
bool     modified = false;      // whether the preset has unsaved changes
bool     globalsChanged = false; // a global setting changed
uint32_t globalsChangedAt = 0;

inline bool valid(uint8_t id) { return id < P_COUNT; }
inline int16_t get(uint8_t id) { return valid(id) ? values[id] : 0; } // read a setting
inline const ParamDef &def(uint8_t id) { return PARAMS[id]; }

// The name to show for a setting for each engine
const char *name(uint8_t id) {
  if (!valid(id)) return "-";
  if (id == P_OSC_MIX) {
    switch (values[P_ENGINE]) {
      case Synth::ENGINE_FM:    return "FM AMOUNT";
      case Synth::ENGINE_RING:  return "RING MIX";
      case Synth::ENGINE_PLUCK: return "BODY";
      default:                  return "OSC MIX";
    }
  }
  if (values[P_ENGINE] == Synth::ENGINE_FM) {
    if (id == P_OSC2_WAVE) return "MOD WAVE";
    if (id == P_OSC2_OCT)  return "MOD OCTAVE";
    if (id == P_OSC2_SEMI) return "MOD SEMI";
    if (id == P_OSC2_FINE) return "MOD FINE";
  }
  return PARAMS[id].name;
}

// Where a setting is 0-1.0 for bar graphs
float normalized(uint8_t id) {
  if (!valid(id)) return 0;
  const ParamDef &d = PARAMS[id];
  return (float)(values[id] - d.min) / (float)(d.max - d.min);
}

// Sends one setting to the sound engine in real units
void applyParam(uint8_t id) {
  int v = get(id);
  switch (id) {
    case P_OSC1_WAVE:     Synth::setOscWave(1, v); break;
    case P_OSC2_WAVE:     Synth::setOscWave(2, v); break;
    case P_OSC1_OCT:      Synth::setOsc1Octave(v); break;
    case P_OSC2_OCT:      Synth::setOsc2Octave(v); break;
    case P_OSC2_SEMI:     Synth::setOsc2Semi(v); break;
    case P_OSC2_FINE:     Synth::setOsc2Fine(v); break;
    case P_OSC_MIX:       Synth::setOscMix(Units::unit(v)); break;
    case P_NOISE:         Synth::setNoise(Units::unit(v)); break;
    case P_PW:            Synth::setPulseWidth(Units::pulseDuty(v)); break;
    case P_PWM:           Synth::setLfoToPwm(Units::unit(v)); break;
    case P_GLIDE:         voices.setGlide(Units::glideMs(v)); break;
    case P_UNISON_DETUNE: voices.setUnisonDetune(v); break;

    case P_LFO_RATE:      Synth::setLfoRate(Units::lfoHz(v)); break;
    case P_LFO_WAVE:      Synth::setLfoWave(v); break;
    case P_LFO_PITCH:     Synth::setLfoToPitch(Units::lfoPitchSemis(v)); break;
    case P_LFO_AMP:       Synth::setLfoToAmp(Units::unit(v)); break;
    case P_LFO_FILTER:    Synth::setLfoToFilter(Units::unit(v)); break;

    // The three delay settings sent together
    case P_DLY_TIME: case P_DLY_FDBK: case P_DLY_MIX:
      Synth::setDelay(Units::delayMs(get(P_DLY_TIME)), Units::unit(get(P_DLY_FDBK)) * 0.9f,
                      Units::unit(get(P_DLY_MIX)));
      break;
    // The three reverb settings are also sent together
    case P_REV_SIZE: case P_REV_DAMP: case P_REV_MIX:
      Synth::setReverb(Units::unit(get(P_REV_SIZE)), Units::unit(get(P_REV_DAMP)),
                       Units::unit(get(P_REV_MIX)));
      break;

    case P_CUTOFF:        Synth::setCutoff(Units::cutoffHz(v)); break;
    case P_FILTER_MODE:   Synth::setFilterMode(v); break;
    case P_RESO:          Synth::setResonance(Units::resoQ(v)); break;
    case P_VEL_FILTER:    Synth::setVelToFilter(Units::unit(v)); break;
    case P_ENV_AMT:       Synth::setEnvAmount(v / 63.0f); break;
    case P_VEL_AMP:       Synth::setVelToAmp(Units::unit(v)); break;
    case P_KEYTRACK:      Synth::setKeyTrack(Units::unit(v)); break;

    // The four filter env settings are sent together
    case P_F_ATK: case P_F_DEC: case P_F_SUS: case P_F_REL:
      Synth::setFilterEnv(Units::envMs(get(P_F_ATK)), Units::envMs(get(P_F_DEC)),
                          Units::unit(get(P_F_SUS)), Units::envMs(get(P_F_REL)));
      break;
    // The four volume env settings are also sent together
    case P_A_ATK: case P_A_DEC: case P_A_SUS: case P_A_REL:
      Synth::setAmpEnv(Units::envMs(get(P_A_ATK)), Units::envMs(get(P_A_DEC)),
                       Units::unit(get(P_A_SUS)), Units::envMs(get(P_A_REL)));
      break;

    case P_ENGINE:        Synth::setEngine(v); break;
    case P_VOICE_MODE:    voices.setMode(v); break;

    case P_BEND_RANGE: case P_ARP_MODE: case P_ARP_RATE: case P_ARP_OCT:
    case P_ARP_GATE: case P_TEMPO: case P_MIDI_CH:
    default:
      break;
  }
}
// When a setting is changed, keep it in it's range and send it
void set(uint8_t id, int value, bool markModified = true) {
  if (!valid(id)) return;
  const ParamDef &d = PARAMS[id];
  if (value < d.min) value = d.min;
  if (value > d.max) value = d.max;
  if (values[id] == value) return; // no change
  values[id] = value;
  applyParam(id);
  if (markModified) {
    if (d.global) { globalsChanged = true; globalsChangedAt = millis(); }
    else          modified = true;
  }
}

// Changes a setting x steps
void change(uint8_t id, int steps) { if (valid(id)) set(id, values[id] + steps); }

// Reset a setting to its default value
void reset(uint8_t id) { if (valid(id)) set(id, PARAMS[id].def); }

// Sends every setting (e.g. when loading a preset)
void applyAll() { for (uint8_t i = 0; i < P_COUNT; i++) applyParam(i); }

// Set all settings to their default values (INIT preset)
void loadDefaults(bool includeGlobals) {
  for (uint8_t i = 0; i < P_COUNT; i++) {
    if (PARAMS[i].global && !includeGlobals) continue;
    values[i] = PARAMS[i].def;
  }
  applyAll();
  modified = false;
}

// Setup function
void begin() { loadDefaults(true); }
// Formats a settings value as readable text in a box
void format(uint8_t id, char *out, size_t size) {
  if (!valid(id)) { snprintf(out, size, "-"); return; }
  const ParamDef &d = PARAMS[id];
  int v = values[id];
  switch (d.format) {
    case F_NUMBER:    snprintf(out, size, "%d%s", v, id == P_ARP_GATE ? " %" : ""); break;
    case F_PERCENT:   snprintf(out, size, "%d %%", (v - d.min) * 100 / (d.max - d.min)); break;
    case F_BIPOLAR:   snprintf(out, size, "%+d", v); break;
    case F_OPTION:    snprintf(out, size, "%s", d.options[v - d.min]); break;
    case F_SEMITONES: snprintf(out, size, "%+d st", v); break;
    case F_CENTS:     snprintf(out, size, "%+d ct", v); break;
    case F_OCTAVE:    snprintf(out, size, "%+d oct", v); break;
    case F_PULSE:     snprintf(out, size, "%d %%", (int)(Units::pulseDuty(v) * 100.0f + 0.5f)); break;
    case F_BPM:       snprintf(out, size, "%d BPM", v); break;
    case F_MIDI_CH:   if (v == 0) snprintf(out, size, "OMNI (all)"); else snprintf(out, size, "CH %d", v); break;
    case F_RESO:      snprintf(out, size, "%.1f", Units::resoQ(v)); break;
    case F_LFO_HZ:    snprintf(out, size, "%.2f Hz", Units::lfoHz(v)); break;
    case F_DELAY_MS:  snprintf(out, size, "%d ms", (int)Units::delayMs(v)); break;
    case F_CUTOFF: {
      float hz = Units::cutoffHz(v);
      if (hz < 1000.0f) snprintf(out, size, "%d Hz", (int)hz);
      else              snprintf(out, size, "%.1f kHz", hz / 1000.0f);
      break;
    }
    case F_GLIDE:
    case F_ENV_TIME: {
      if (d.format == F_GLIDE && v == 0) { snprintf(out, size, "OFF"); break; }
      float ms = (d.format == F_GLIDE) ? Units::glideMs(v) : Units::envMs(v);
      if (ms < 1000.0f) snprintf(out, size, "%d ms", (int)(ms + 0.5f));
      else              snprintf(out, size, "%.2f s", ms / 1000.0f);
      break;
    }
    default: snprintf(out, size, "%d", v); break;
  }
}

// Print every setting
void printAll(Stream &out) {
  char buf[20];
  for (uint8_t i = 0; i < P_COUNT; i++) {
    format(i, buf, sizeof(buf));
    out.printf("  %2d %-14s %5d  %s\n", i, name(i), values[i], buf);
  }
}

} // namespace Params
