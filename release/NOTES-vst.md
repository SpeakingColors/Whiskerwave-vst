## WhiskerWave VST3 test build

Free and open source wavetable synth by Studio 87. This is a **test build**: the sound engine is complete and matches the web mockup in automated comparisons, but nothing has been judged by ear yet, and it has not been tried in a real DAW or on a real Mac or Windows PC by a person. It passes the automatic plugin checks (pluginval) on Linux.

**Download the one zip below.** Inside: installers for Windows (.exe), macOS (.pkg) and Linux (Flatpak extensions and a plain .vst3), the PDF manual with a numbered tour of every page, INSTALL.txt and SHA-256 sums. Everything works offline. It collects nothing.

### In this build (v0.3.0)
- The whole window is ported: Sound, Filter, Matrix, FX rack, Mixer, Arp, Wave Lab, Presets, plus undo and history, favourites, themes, Guide and Settings, mixer mute and solo, demo player.
- Matrix page: every route edited in its row. Direction (both ways, up only, down only), curve (linear, exponential, logarithmic, S-curve), smoothing in ms, and the source's own settings (type, loop or once, rate, ADSR) right under the route with More. Grid view with an editor under it.
- FX rack: every effect is a rack unit with its own display and grouped controls, drag and drop (also between chains), module presets and chain presets (Mix ready, Band Split, Mid / Side, Robot alien monster, Creative).
- New effects: Purrrverb (Plate, Hall, Shimmer, Lexicat and more), Step Delay (8 steps per slot), Widener (6 modes), Multiband Widener, Thickener (opto leveller with weight, density, body and silk), Mid/Side mode in Band Split.
- Up to 256 voices (default 32), a Voice stack (octaves and fifths), click the voice counter for polyphony.
- Wave Lab: more tools (invert, mirror, fold, octave up, remove DC, random, basic waves, spectral fill, normalize all, blur frames, bake warps).
- Displays: oscilloscope with a steady trigger, left and right channels and peak in dB; hover any frequency display to read the Hz and the note.
- Fat Cat: new Smooth knob against harshness, wider Stereo Turbo.
- Demos: octaves set by the frequency map (leads from about 147 Hz, basses 41 to 123 Hz).

Windows and macOS installers are not code signed or notarized, so the system shows a notice on first run. See INSTALL.txt.

Studio 87. AGPL-3.0-or-later.
