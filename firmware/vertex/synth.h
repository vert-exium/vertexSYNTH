//  We use the free Teensy Audio Library. It works like a modular synth
//  with patch cables: you create sound "boxes" (tone makers, filters,
//  volume shapers, mixers...) and connect them with virtual cables, and the library makes the sound
//
// different synth engines can make different sounds by working differently
  
// The LFO is managed in our own code (in update()) and fed into the
//  sound through "DC" boxes (boxes that just output one number), so one LFO can
// control many things
//
//  The rest of the program only changes the sound through the functions
//  at the bottom of this file (setCutoff(), voiceOn() ...).

#pragma once
#include <Arduino.h>
#include <Audio.h>
#include "config.h"

// safety check when compiling
static_assert(NUM_VOICES <= 8, "The voice mixers are wired for up to 8 voices");

namespace Synth {

//  lists of various choices (waves/engines)
enum Engine : uint8_t { ENGINE_CLASSIC, ENGINE_FM, ENGINE_RING, ENGINE_PLUCK, NUM_ENGINES };
const char* const ENGINE_NAMES[NUM_ENGINES] = { "CLASSIC", "FM", "RING", "PLUCK" };

enum Wave : uint8_t { WAVE_SINE, WAVE_TRIANGLE, WAVE_SAW, WAVE_SQUARE, WAVE_PULSE, NUM_WAVES };
const char* const WAVE_NAMES[NUM_WAVES] = { "SINE", "TRIANGLE", "SAW", "SQUARE", "PULSE" };
// The library's codes for each wave, "BANDLIMIT" versions sound
// less harsh on high notes 
const short WAVE_TYPES[NUM_WAVES] = {
  WAVEFORM_SINE, WAVEFORM_TRIANGLE, WAVEFORM_BANDLIMIT_SAWTOOTH,
  WAVEFORM_BANDLIMIT_SQUARE, WAVEFORM_BANDLIMIT_PULSE
};

enum LfoWave : uint8_t { LFO_SINE, LFO_TRIANGLE, LFO_SAW, LFO_SQUARE, LFO_RANDOM, NUM_LFO_WAVES };
const char* const LFO_WAVE_NAMES[NUM_LFO_WAVES] = { "SINE", "TRIANGLE", "SAW", "SQUARE", "RANDOM" };

// 3 filters for now, low pass, band pass, and high pass
enum FilterMode : uint8_t { FILTER_LOWPASS, FILTER_BANDPASS, FILTER_HIGHPASS, NUM_FILTER_MODES };
const char* const FILTER_MODE_NAMES[NUM_FILTER_MODES] = { "LOWPASS", "BANDPASS", "HIGHPASS" };

//  The sound boxes. They're listed in the order the sound flows through
//  them because the library processes boxes in the order they're
//  created, so each box gets input from the box before it
AudioSynthWaveformDc        oneDc;        // always outputs 1.0; the filters shapes this
AudioSynthWaveformDc        pwDc;      // pulse width (+ LFO) for both tone makers
AudioSynthWaveformDc        lfoFilterDc;  // LFO -> brightness
AudioSynthWaveformDc        tremoloDc;   // LFO -> volume (tremolo is basically volume wobble)
AudioSynthNoiseWhite        noise;    // shared by all voices

AudioSynthWaveformModulated osc2[NUM_VOICES];     // oscillator 2
AudioAmplifier              fmAmount[NUM_VOICES];  // how much OSC2 wobbles OSC1 (on the FM engine)
AudioSynthWaveformModulated osc1[NUM_VOICES];    // oscillator 1
AudioEffectMultiply         ringMod[NUM_VOICES];   // OSC1 x OSC2 (on thhe RING engine)
AudioSynthKarplusStrong     pluck[NUM_VOICES];      // plucked string (on the PLUCK engine)
AudioMixer4                 extraMix[NUM_VOICES];  // input 0 = ring, input 1 = pluck
AudioMixer4                 sourceMix[NUM_VOICES];   // 0 = osc1, 1 = osc2, 2 = noise, 3 = extra
AudioEffectEnvelope         filterEnv[NUM_VOICES];  // moves the brightness over time
AudioMixer4                 filterMod[NUM_VOICES]; // 0 = filter envelope, 1 = LFO
AudioFilterStateVariable    filter[NUM_VOICES];      // the filter control. outputs: 0 = low, 1 = band, 2 = high
AudioMixer4                 filterOut[NUM_VOICES];    // picks one filter output + sets velocity volume
AudioEffectEnvelope         ampEnv[NUM_VOICES];   // the volume fade in/out of each note

AudioMixer4                 voiceMixA;    // voices 1-4
AudioMixer4                 voiceMixB;    // voices 5-8
AudioMixer4                 voiceSum;    // both of the above together
AudioEffectMultiply         tremolo;    // volume wobble
AudioMixer4                 delayIn;      // 0 = new sound, 1 = echoes fed back in
AudioEffectDelay            delayFx;       // the echo
AudioMixer4                 reverbIn;      // 0 = dry sound, 1 = echoes
AudioEffectFreeverbStereo   reverb;     // reverb, in stereo
AudioMixer4                 outMixL;      // left:  0 = dry, 1 = echo, 2 = reverb
AudioMixer4                 outMixR;      // right: same
AudioAmplifier              masterL;      // the volume knob (left)
AudioAmplifier              masterR;     // the volume knob (right)
AudioOutputI2S              i2sOut;     // sends sound to the audio board (headphones + line out)
AudioAnalyzePeak            peakMeter;    // measures how loud it is, for the level meter
#ifdef AUDIO_INTERFACE

AudioOutputUSB              usbOut;
#endif
AudioControlSGTL5000        codec;   // settings for the chip on the audio board

//  The current settings for the sound

struct State {
  Engine engine = ENGINE_CLASSIC;
  float osc1Octave = 0, osc2Octave = 0;  // octave shift of each oscillator
  float osc2Semi = 0, osc2Fine = 0;   // Osc 2 shift in semitones and cents for fine tuning
  float oscMix = 0.5f;           // 0 = only OSC1, 1 = only OSC2 (used in other engines)
  float noiseLevel = 0;            // how much noise
  float pulseWidth = 0.5f;             // shape of the PULSE wave: 0.5 = square, up to 0.95 = thin
  float lfoRateHz = 2.0f;                // LFO speed (wobbles per second)
  LfoWave lfoWave = LFO_SINE;           // LFO shape
  float lfoToPitch = 0;                  // vibrato depth, in semitones
  float lfoToAmp = 0;                     // tremolo depth, 0-1
  float lfoToFilter = 0;                   // brightness wobble depth, 0-1
  float lfoToPwm = 0;                      // pulse-width wobble depth, 0-1
  float modWheel = 0;                   // keyboard mod wheel, 0-1 (adds vibrato)
  float bendSemis = 0;                  // keyboard pitch-bend wheel, in semitones
  float cutoffHz = 4000;                    // filter cutoff, in Hz
  float resonance = 1.0f;                 // the peak of the filter
  FilterMode filterMode = FILTER_LOWPASS;
  float envAmount = 0.3f;               // how much the filter envelope moves the brightness (-1 to +1)
  float keyTrack = 0.5f;                    // higher notes = brighter (0-1)
  float velToFilter = 0;                   // harder hits = brighter (0-1)
  float velToAmp = 0.5f;                  // harder hits = louder (0-1)
  float voiceGain = 0.28f;                 // volume of each voice in the mix

  float voicePitch[NUM_VOICES];           // each voice's note (decimals = in-between, for sliding)
  float voiceVel[NUM_VOICES];           // how hard each voice's note was hit, 0-1

  float lfoPhase = 0;                   // where the LFO is in its cycle (0 to 1)
  float lfoValue = 0;                    // the LFO's current output (-1 to +1)
  float randomValue = 0;                   // for the RANDOM LFO shape
};
State st;

// Converts the note # to frequency
// Every 12 notes up it doubles the frequency (1 octave)
inline float noteToHz(float note) {
  if (note < 0) note = 0;
  if (note > 135) note = 135;
  return 440.0f * powf(2.0f, (note - 69.0f) / 12.0f);
}

// Connects the boxes with patch "cables"
void patch(AudioStream &from, uint8_t fromOut, AudioStream &to, uint8_t toIn) {
  new AudioConnection(from, fromOut, to, toIn);
}


//  Functions that update one voice

// Set the pitch of both oscillators for voice v
void applyVoicePitch(uint8_t v, float vibrato) {
  float p = st.voicePitch[v] + st.bendSemis + vibrato;
  osc1[v].frequency(noteToHz(p + 12.0f * st.osc1Octave));
  osc2[v].frequency(noteToHz(p + 12.0f * st.osc2Octave + st.osc2Semi + st.osc2Fine / 100.0f));
}

// Set the filter for voice v
void applyVoiceFilter(uint8_t v) {
  // Key tracking: higher notes get brighter (at 100% the filter follows the keyboard exactly)
  float f = st.cutoffHz * powf(2.0f, st.keyTrack * (st.voicePitch[v] - 60.0f) / 12.0f);
  // Softly played notes get darker (by up to 3 octaves)
  f *= powf(2.0f, st.velToFilter * (st.voiceVel[v] - 1.0f) * 3.0f);
  if (f < 20.0f) f = 20.0f;     // keeps it within an audible range 
  if (f > 18000.0f) f = 18000.0f;
  filter[v].frequency(f);
}

// Set the volume for voice v based on how hard the note was hit,
// and let through only the chosen filter type
void applyVoiceLevel(uint8_t v) {
  float g = 1.0f - st.velToAmp + st.velToAmp * st.voiceVel[v];
  for (uint8_t i = 0; i < 3; i++) filterOut[v].gain(i, (i == st.filterMode) ? g : 0.0f);
}

//Set the mixer levels for whichever engine is chosen
void updateSourceMix() {
  float g1 = 0, g2 = 0, gExtra = 0, fm = 0, ring = 0, pl = 0;
  float m = st.oscMix;
  switch (st.engine) {
    case ENGINE_CLASSIC:    // fade between OSC1 and OSC2 (both full in the middle)
      g1 = min(1.0f, 2.0f * (1.0f - m)) * 0.45f;
      g2 = min(1.0f, 2.0f * m) * 0.45f;
      break;
    case ENGINE_FM:       // you only hear OSC1 because OSC2 silently wobbles it
      g1 = 0.7f;
      fm = m * m;          // squared so theres finer control at small amounts
      break;
    case ENGINE_RING:          // fade between plain OSC1 and the ring sound
      g1 = (1.0f - m) * 0.6f;
      gExtra = m * 0.8f;
      ring = 1.0f;
      break;
    case ENGINE_PLUCK:              // plucked string, with a bit of OSC1 added for "body"
      gExtra = 0.9f;
      g1 = m * 0.35f;
      pl = 1.0f;
      break;
    default: break;
  }
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    sourceMix[v].gain(0, g1);
    sourceMix[v].gain(1, g2);
    sourceMix[v].gain(2, st.noiseLevel * 0.4f);
    sourceMix[v].gain(3, gExtra);
    extraMix[v].gain(0, ring);
    extraMix[v].gain(1, pl);
    fmAmount[v].gain(fm);
  }
}

//  Setup - sets up starting values and connects the "cables"
void begin() {
  // Set aside memory for sound
  AudioMemory(AUDIO_MEMORY_BLOCKS);

  // Turn on the audio board chip
  codec.enable();
  codec.volume(HEADPHONE_VOLUME);
  codec.lineOutLevel(LINE_OUT_LEVEL);

  // patch cables for each voice
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    patch(osc2[v], 0, fmAmount[v], 0);        // OSC2 -> FM amount
    patch(fmAmount[v], 0, osc1[v], 0);      // OSC1's wobble input
    patch(pwDc, 0, osc1[v], 1);             // pulse width -> both oscillators
    patch(pwDc, 0, osc2[v], 1);
    patch(osc1[v], 0, ringMod[v], 0);       // ring = OSC1 x OSC2
    patch(osc2[v], 0, ringMod[v], 1);
    patch(ringMod[v], 0, extraMix[v], 0);
    patch(pluck[v], 0, extraMix[v], 1);
    patch(osc1[v], 0, sourceMix[v], 0);
    patch(osc2[v], 0, sourceMix[v], 1);
    patch(noise, 0, sourceMix[v], 2);
    patch(extraMix[v], 0, sourceMix[v], 3);
    patch(oneDc, 0, filterEnv[v], 0);     // the filter envelope shapes a steady 1.0
    patch(filterEnv[v], 0, filterMod[v], 0);
    patch(lfoFilterDc, 0, filterMod[v], 1);
    patch(sourceMix[v], 0, filter[v], 0);  // the sound goes into the filter
    patch(filterMod[v], 0, filter[v], 1);    // the brightness control goes in too
    patch(filter[v], 0, filterOut[v], 0);    // lowpass out
    patch(filter[v], 1, filterOut[v], 1);   // bandpass out
    patch(filter[v], 2, filterOut[v], 2);  // highpass out
    patch(filterOut[v], 0, ampEnv[v], 0);
    if (v < 4) patch(ampEnv[v], 0, voiceMixA, v);   // voices 1-4 into mixer A
    else       patch(ampEnv[v], 0, voiceMixB, v - 4);   // voices 5-6 into mixer B
  }
  // mixing everything together + effects
  patch(voiceMixA, 0, voiceSum, 0);
  patch(voiceMixB, 0, voiceSum, 1);
  patch(voiceSum, 0, tremolo, 0);
  patch(tremoloDc, 0, tremolo, 1);
  patch(tremolo, 0, delayIn, 0);
  patch(delayFx, 0, delayIn, 1);         // echoes fed back in = more echoes
  patch(delayIn, 0, delayFx, 0);
  patch(tremolo, 0, reverbIn, 0);
  patch(delayFx, 0, reverbIn, 1);
  patch(reverbIn, 0, reverb, 0);
  patch(tremolo, 0, outMixL, 0);
  patch(tremolo, 0, outMixR, 0);
  patch(delayFx, 0, outMixL, 1);
  patch(delayFx, 0, outMixR, 1);
  patch(reverb, 0, outMixL, 2);
  patch(reverb, 1, outMixR, 2);
  patch(outMixL, 0, masterL, 0);
  patch(outMixR, 0, masterR, 0);
  patch(masterL, 0, i2sOut, 0);
  patch(masterR, 0, i2sOut, 1);
  patch(masterL, 0, peakMeter, 0);
#ifdef AUDIO_INTERFACE
  patch(masterL, 0, usbOut, 0);
  patch(masterR, 0, usbOut, 1);
#endif

  //  starting values
  AudioNoInterrupts();    // hold the sound engine for a moment so everything changes at once
  oneDc.amplitude(1.0f);
  pwDc.amplitude(0.0f);
  lfoFilterDc.amplitude(0.0f);
  tremoloDc.amplitude(1.0f);
  noise.amplitude(1.0f);
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    osc1[v].begin(1.0f, 220.0f, WAVE_TYPES[WAVE_SAW]);   // full volume, 220 Hz, saw wave
    osc2[v].begin(1.0f, 220.0f, WAVE_TYPES[WAVE_SAW]);
    osc1[v].phaseModulation(720.0f);     // how much OSC2 can wobble OSC1 in the FM engine
    filter[v].octaveControl(7.0f);       // the brightness control can move up to 7 octaves
    filter[v].resonance(st.resonance);
    filterMod[v].gain(0, st.envAmount);
    filterMod[v].gain(1, 1.0f);
    filterMod[v].gain(2, 0);     // unused mixer inputs turned off
    filterMod[v].gain(3, 0);
    filterOut[v].gain(3, 0);
    extraMix[v].gain(2, 0);
    extraMix[v].gain(3, 0);
    filterEnv[v].delay(0);  filterEnv[v].hold(0);   // no extra wait at the start of a note
    ampEnv[v].delay(0);     ampEnv[v].hold(0);
    // starting profile for the envelopes: envelope times (ms) and sustain levels (0-1)
    filterEnv[v].attack(2);  filterEnv[v].decay(300);  filterEnv[v].sustain(0.3f); filterEnv[v].release(300);
    ampEnv[v].attack(2);     ampEnv[v].decay(200);     ampEnv[v].sustain(0.8f);    ampEnv[v].release(250);
    st.voicePitch[v] = 60;
    st.voiceVel[v] = 1.0f;
    applyVoiceLevel(v);
    applyVoiceFilter(v);
  }
  for (uint8_t i = 0; i < 4; i++) {
    voiceMixA.gain(i, st.voiceGain);
    voiceMixB.gain(i, (i < NUM_VOICES - 4) ? st.voiceGain : 0.0f);
  }
  voiceSum.gain(0, 1.0f); voiceSum.gain(1, 1.0f); voiceSum.gain(2, 0); voiceSum.gain(3, 0);

  delayFx.delay(0, 300);  // echo time 300 ms
  delayIn.gain(0, 1.0f);  delayIn.gain(1, 0.35f);  delayIn.gain(2, 0); delayIn.gain(3, 0);
  reverb.roomsize(0.6f);
  reverb.damping(0.4f);
  reverbIn.gain(0, 1.0f); reverbIn.gain(1, 0.0f);  reverbIn.gain(2, 0); reverbIn.gain(3, 0);
  for (uint8_t i = 0; i < 4; i++) { outMixL.gain(i, 0); outMixR.gain(i, 0); }
  outMixL.gain(0, 0.8f);  outMixR.gain(0, 0.8f);   // the plain sound
  outMixL.gain(2, 0.15f); outMixR.gain(2, 0.15f);  // a little reverb
  masterL.gain(0.5f);
  masterR.gain(0.5f);
  updateSourceMix();
  AudioInterrupts();   // let the sound engine carry on
}

//  Playing notes 

// Start voice v, with pitch = note number, velocity 0.0-1.0
void voiceOn(uint8_t v, float pitch, float velocity) {
  if (v >= NUM_VOICES) return;
  st.voicePitch[v] = pitch;
  st.voiceVel[v] = velocity;
  AudioNoInterrupts();
  applyVoicePitch(v, st.lfoValue * (st.lfoToPitch + st.modWheel * 0.5f));
  applyVoiceFilter(v);
  applyVoiceLevel(v);
  if (st.engine == ENGINE_PLUCK) {
    // "pluck" the string. 
    pluck[v].noteOn(noteToHz(pitch + 12.0f * st.osc1Octave), 0.3f + 0.7f * velocity);
  }
  filterEnv[v].noteOn(); // start both envelopes
  ampEnv[v].noteOn();
  AudioInterrupts();
}

// Let go of voice v 
void voiceOff(uint8_t v) {
  if (v >= NUM_VOICES) return;
  AudioNoInterrupts();
  filterEnv[v].noteOff();
  ampEnv[v].noteOff();
  AudioInterrupts();
}

// Change the pitch of a note that's already playing (for slide notes)
void voiceSetPitch(uint8_t v, float pitch) {
  if (v < NUM_VOICES) st.voicePitch[v] = pitch;
}

// checks if voice V is making any sound still
bool voiceActive(uint8_t v) { return v < NUM_VOICES && ampEnv[v].isActive(); }


//  Moves the LFO along and updates every voice's pitch and brightness
void update(float dtMs) {
  // moves the LFO forward in its cycle
  st.lfoPhase += st.lfoRateHz * dtMs / 1000.0f;
  if (st.lfoPhase >= 1.0f) {
    st.lfoPhase -= floorf(st.lfoPhase);   // start the next cycle
    st.randomValue = random(-1000, 1001) / 1000.0f;   // a new random level each cycle
  } 
  // turns the current point in the cycle into a value from -1 to 1 
  float ph = st.lfoPhase, lfo = 0;
  switch (st.lfoWave) { // different waves below: 
    case LFO_SINE:     lfo = sinf(ph * 6.2831853f); break; 
    case LFO_TRIANGLE: lfo = (ph < 0.5f) ? (4.0f * ph - 1.0f) : (3.0f - 4.0f * ph); break;
    case LFO_SAW:      lfo = 1.0f - 2.0f * ph; break;
    case LFO_SQUARE:   lfo = (ph < 0.5f) ? 1.0f : -1.0f; break;
    case LFO_RANDOM:   lfo = st.randomValue; break;                                   // jumps to random levels
    default: break;
  }
  st.lfoValue = lfo;

  // sends the LFO into the sound. The "dtMs" makes it a smooth change
  float pw = (st.pulseWidth * 2.0f - 1.0f) + lfo * st.lfoToPwm * 0.45f;
  if (pw > 0.95f) pw = 0.95f;
  if (pw < -0.95f) pw = -0.95f;
  pwDc.amplitude(pw, dtMs);
  lfoFilterDc.amplitude(lfo * st.lfoToFilter * 0.5f, dtMs);  // up to +/- 3.5 octaves of brightness
  tremoloDc.amplitude(1.0f - st.lfoToAmp * (0.5f + 0.5f * lfo), dtMs);

  // update pitch and brightness for every voice
  float vibrato = lfo * (st.lfoToPitch + st.modWheel * 0.5f);
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    applyVoicePitch(v, vibrato);
    applyVoiceFilter(v);
  }
}

//  Sound settings, take real units (hz, ms, 0-1, etc.)
void setEngine(uint8_t e)        { if (e < NUM_ENGINES) { st.engine = (Engine)e; updateSourceMix(); } }
// Choose the wave shape of osc 1 or 2
void setOscWave(uint8_t osc, uint8_t w) {
  if (w >= NUM_WAVES) return;
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    if (osc == 1) osc1[v].begin(WAVE_TYPES[w]);
    else          osc2[v].begin(WAVE_TYPES[w]);
  }
}
void setOsc1Octave(float oct)    { st.osc1Octave = oct; }
void setOsc2Octave(float oct)    { st.osc2Octave = oct; }
void setOsc2Semi(float semis)    { st.osc2Semi = semis; }
void setOsc2Fine(float cents)    { st.osc2Fine = cents; }
void setOscMix(float m)          { st.oscMix = constrain(m, 0.0f, 1.0f); updateSourceMix(); }
void setNoise(float level)       { st.noiseLevel = constrain(level, 0.0f, 1.0f); updateSourceMix(); }
void setPulseWidth(float duty)   { st.pulseWidth = constrain(duty, 0.5f, 0.95f); }

void setLfoRate(float hz)        { st.lfoRateHz = hz; }
void setLfoWave(uint8_t w)       { if (w < NUM_LFO_WAVES) st.lfoWave = (LfoWave)w; }
void setLfoToPitch(float semis)  { st.lfoToPitch = semis; }
void setLfoToAmp(float amount)   { st.lfoToAmp = constrain(amount, 0.0f, 1.0f); }
void setLfoToFilter(float amount){ st.lfoToFilter = constrain(amount, 0.0f, 1.0f); }
void setLfoToPwm(float amount)   { st.lfoToPwm = constrain(amount, 0.0f, 1.0f); }
void setModWheel(float amount)   { st.modWheel = constrain(amount, 0.0f, 1.0f); }
void setPitchBend(float semis)   { st.bendSemis = semis; }

void setCutoff(float hz)         { st.cutoffHz = hz; }
void setResonance(float q) {
  st.resonance = constrain(q, 0.7f, 5.0f);
  for (uint8_t v = 0; v < NUM_VOICES; v++) filter[v].resonance(st.resonance);
}
void setFilterMode(uint8_t m) {
  if (m >= NUM_FILTER_MODES) return;
  st.filterMode = (FilterMode)m;
  for (uint8_t v = 0; v < NUM_VOICES; v++) applyVoiceLevel(v);
}
void setEnvAmount(float amount) {
  st.envAmount = constrain(amount, -1.0f, 1.0f);
  for (uint8_t v = 0; v < NUM_VOICES; v++) filterMod[v].gain(0, st.envAmount);
}
void setKeyTrack(float amount)   { st.keyTrack = constrain(amount, 0.0f, 1.0f); }
void setVelToFilter(float amount){ st.velToFilter = constrain(amount, 0.0f, 1.0f); }
void setVelToAmp(float amount)   { st.velToAmp = constrain(amount, 0.0f, 1.0f); }


void setFilterEnv(float a, float d, float s, float r) {
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    filterEnv[v].attack(a); filterEnv[v].decay(d); filterEnv[v].sustain(s); filterEnv[v].release(r);
  }
}
void setAmpEnv(float a, float d, float s, float r) {
  for (uint8_t v = 0; v < NUM_VOICES; v++) {
    ampEnv[v].attack(a); ampEnv[v].decay(d); ampEnv[v].sustain(s); ampEnv[v].release(r);
  }
}

// Delay: time between echoes, feedback and mix
void setDelay(float timeMs, float feedback, float mix) {
  delayFx.delay(0, constrain(timeMs, 1.0f, 1000.0f));
  delayIn.gain(1, constrain(feedback, 0.0f, 0.9f));
  outMixL.gain(1, mix);
  outMixR.gain(1, mix);
  reverbIn.gain(1, mix * 0.5f); // send half into the reverb
}

// Reverb: room size, damping, and mix
void setReverb(float size, float damping, float mix) {
  reverb.roomsize(constrain(size, 0.0f, 1.0f));
  reverb.damping(constrain(damping, 0.0f, 1.0f));
  outMixL.gain(2, mix);
  outMixR.gain(2, mix);
}

// Volume of each voice in the mix
void setVoiceGain(float g) {
  st.voiceGain = g;
  for (uint8_t i = 0; i < 4; i++) {
    voiceMixA.gain(i, g);
    voiceMixB.gain(i, (i < NUM_VOICES - 4) ? g : 0.0f);
  }
}

// Volume knob, 0-1
void setMasterVolume(float knob) {
  float g = knob * knob;
  masterL.gain(g);
  masterR.gain(g);
}

// Info for the screens:

// How loud the output is
float peakLevel() {
  static float last = 0;
  if (peakMeter.available()) last = peakMeter.read();
  return last;
}
float cpuUsage()       { return AudioProcessorUsage(); }    // % of CPU being used
float cpuUsageMax()    { return AudioProcessorUsageMax(); }   // the max
int   memoryUsageMax() { return AudioMemoryUsageMax(); }   // most memory blocks used at once
Engine engine()        { return st.engine; }

} // namespace Synth
