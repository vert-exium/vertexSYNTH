# vertexSYNTH
A custom 6 voice polyphonic synth made out of aluminum, acrylic, and PETG.

Features:
- Custom firmware
- 2 OLED screens
- Custom PCB
- An arp, presets, and multiple engines

## How it works

vertexSYNTH can be played with a MIDI keyboard, either plugged into the synth, or through a computer plugged into the synth.

1. The Teensy 4.1 recieves a note and assigns it to one of 6 voices. There are 3 voice modes, POLY plays a different note on each voice, MONO plays one note at a time, and UNISON plays the same note on all 6, for a very wide sound.
2. The voice makes the sound using oscillators, a filter, and envelopes. There are 4 engines (CLASSIC, FM, RING, and PLUCK), and each one works better for making different sounds.
3. The voices are mixed together, and effects are added (tremolo, delay, and reverb).
4. The audio shield sends the sound out through headphones or speakers.

The knobs and buttons change various things about the sound, and all settings are on the two screens. If you hold SHIFT, some knobs also gain a second function! Most knobs are connected through MCP23017 chips, because the Teensy doesn't have enough pins for all of them.

Everything is connected by a custom PCB in a 3D printed housing, with aluminum side panels and a laser-cut acrylic top.

See the [journal](JOURNAL.md) for progress!

### Onshape Link:
The full assembly and project is public on [Onshape.](https://cad.onshape.com/documents/da2535a4fae4dfddedc0e961/w/521f9d1894f116c6c3ad83a3/e/59b646f6c60c51e1a88e7195?renderMode=0&uiState=6b15be5f096a1a75647dbb3d)


## AI Disclosure:
AI was used in the following ways during this project:

1. Formatting tables and other lines in firmware for readability:

![](./githubImages/table.png)

2. Debugging firmware and making sure it has a high percentage of working. Specifically, telling me if there are any major errors or if I structured anything very poorly to the point of loss of functionality.