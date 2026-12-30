## WhiskerWave VST3 test build

**New: on Linux** there is now one file to double click, `linux/WhiskerWave-Setup`. It installs the plugin, the app and the manual, also for DAWs from Flathub, without a password.

Free and open source wavetable synth by Studio 87. This is a **test build**: the sound engine is complete and matches the web mockup in automated comparisons, but nothing has been judged by ear yet, and it has not been tried in a real DAW or on a real Mac or Windows PC by a person. It passes the automatic plugin checks (pluginval) on Linux.

**Download the one zip below.** Inside: installers for Windows (.exe), macOS (.pkg) and Linux (WhiskerWave-Setup, double click it), the PDF manual with a numbered tour of every page, INSTALL.txt and SHA-256 sums. Everything works offline. It collects nothing.

### In this build (v0.10.1): the Rave presets, closer
- **Coffin Cat Lead** rebuilt: a very fast pitch vibrato (46 times per second), more noise in the highs, and notes that stop short.
- **Gnash Lead**, **In My Nine Minds Lead** and **Take Me To The Vet Lead**: cleaner detune, better noise and note ends. Small corrections to most of the other Rave presets.
- Some of the new Rave wavetables were corrected a little too, so a sound you made with one of them in v0.10.0 can change slightly. Nothing else changes.

### Earlier (v0.10.0): Rave presets and Rave wavetables
- **15 new presets**, rebuilt by measuring recordings of classic rave, trance and house sounds: Nine Lives PM Lead, Coffin Cat Lead, On The Meow Lead, Meowtal Combat Stab, San Catcho Stab, Purrghain Stab, I Hate Vacuums Stab, No Litter Limit Lead, Gnash Lead, Drop The Mouse Lead, Illogical Song Lead, In My Nine Minds Lead, Out Of The Mew Keys, Take Me To The Vet Lead and Kimono Dragon Lead.
- **10 new wavetables** in a new Rave group: Midnight Guitar, Arcade Stab, Beach Major Stab, Bunker Major Stab, Warehouse Minor Stab, Euro Brass Saw, Rude Wobble, Mind Pulse, String Trance and Dragon Pluck. The three Major and Minor stab tables hold a whole chord, so one key plays the full stab. All are our own additive tables, there are no samples inside.
- Older projects and presets sound the same.

### Earlier (v0.9.8): fixes from user feedback
- **AM and Ring mod keep their volume**: turning Mod amt up no longer makes the oscillator up to 7 dB quieter. Sounds that already use them get a little louder.
- **HyperSaw engine: the unison Style menu works.** It was locked to one style before. Old projects keep their sound.
- **AM and Ring mod now work on the Algorithm and Granular engines**, FM and Lin FM on Grain Table and Formant Table.
- **Dead controls are dimmed**: a knob or menu that does nothing with the chosen engine, style or mod type is dimmed, and its info bubble says why.

### Earlier (v0.9.7): Retro Chip
- **New oscillator engine: Retro Chip.** 22 old console and home computer sound chips: NES (pulse, triangle, noise, sample channel, cartridge saw), Game Boy, Master System and Genesis (squares, noise, FM), PC Engine, C64, AdLib, SNES, Amiga and Atari ST. Two knobs, A and B, change job per chip and the display names both. Our own code, no ROM data, no sounds from any game.
- **Chip arp**: a whole chord as one very fast arpeggio from a single key, like old game music.
- **12 Chiptune presets plus a noise snare**: Pixel Hero Lead, Coin Chord Blip, Stair Step Bass, Pocket Handheld Bass, Cartridge Saw Lead, Breadbin Sweep Lead, Blast FM Bass, Sixteen Bit Brass, Blast FM Bell, Overworld Strings, Sound Card Organ, Buzz Envelope Bass, Static Snare.
- **Bass Hard Bounce** matched again, this time by measuring a recording of the original hardware patch. It no longer has the octave below.

### Earlier (v0.9.6): Neon Paw Pluck
- **New preset: Neon Paw Pluck** (Pluck, Trance). A snappy analog style pluck made to sit on top of a supersaw stack: two detuned saws and a thin pulse an octave up through a warm four pole filter that snaps shut. The lows are cut, so it leaves room for the rest. Meowdulator has a matching one under the same name.

### Earlier (v0.9.5): Bass Hard Bounce tuned
- **Bass Hard Bounce**: tuned by ear by its maker. The second oscillator is one octave lower for more weight, and the filter decay is a little longer. Sounds best around C3 (C4 = middle C).

### Earlier (v0.9.4): Bass Hard Bounce
- **New preset: Bass Hard Bounce** (Bass, Hardstyle). Studio 87's own hardware synth patch, rebuilt in WhiskerWave from its saved settings: Spread Square plus Ring Square, a driven 24 dB ladder with a deep, short filter envelope, two stacked voices, ping-pong delay and a short reverb. Envelope times and the exact cutoff are estimates, because the original synth does not publish them.

### Earlier (v0.9.3): Zoom
- **Zoom**: click the magnifier on a panel (or **Zoom** in the top bar) and that panel fills the window, so every name and value is easy to read. **<** and **>** go to the next panel, **Back** or **Esc** returns to the whole synth. On the Sound page it goes panel by panel; on the other pages it shows a quarter at a time.
- **VA Algo names**: some algorithms have our own names now: Feral (was Chaos), Nested Sync (Fractal), Tin Can (Metal), Backtrack (Reverse), PWM Saw Nibbler (Saw Eraser), PWM Tri Squeeze (Tri Pinch) and VA Crunch (VA Crushed). Only the names changed, saved sounds are the same.

### Earlier (v0.9.2): bigger text
- **Text is about 30% bigger** on every page: knob names, values, menus and display labels. The window is only a little larger (about 5%).
- **Text size** in Settings: Small (as before), Large (the new default) or Extra large. The choice is remembered.
- Wider controls so names and values no longer touch, taller mixer meters, and the step sequencer and piano roll use the whole page.

### Earlier (v0.9.1)
- **Preset browser**: the search box is ready as soon as the browser opens, and typing anywhere in the browser searches.
- **VA Algo, knob B**: on the three Chaos (now Feral) algorithms it now grows over the whole range (it used to jump to full noise early, then hardly change). It now always works on PWM Tri/Square and PWM Tri Pinch (it did nothing with A at 50%), and starts earlier on VA Crushed. Sounds made in v0.9.0 with these six algorithms can sound a little different.
- **Chaos Growl Bass** is cleaner: A 7%, B 0%.

### Earlier (v0.9.0): VA Algo oscillator
- **VA Algo**: a new oscillator engine with **40 virtual analog algorithms**, each with two knobs, **A** and **B**: detuned spreads and intervals, PWM types, hard sync with sub, ring mod, chaos (random ring mod), wavefolding, filtered noise, FM, noise AM, fractal sync, reversing waves, windowed sync and metallic tones. The display draws the wave and names what A and B do.
- A and B are made to be moved: put an envelope, LFO, macro or the mod wheel on them. Unison, FM, Lin FM, AM, ring mod, feedback and the audio input work on it like on the other oscillators.
- **8 new presets** that use it: Sync Scream Lead, Fractal Bite Lead, Chaos Growl Bass, Ring Glass Pluck, Spread Fifth Stab, PWM Dual Dream Pad, Reverse Creeper, Metal Fold Reese.
- Older saves and presets are unchanged.

### Earlier (v0.8.4): Virus TI extras and stereo samples
- **Stereo samples**: samples, SoundFonts (.sf2, .sf3) and SFZ now play in stereo. A new **Channels** menu on each sample oscillator picks Stereo or Mono (both modes work). Granular plays stereo too. Your older saves keep playing their samples in mono, as before.
- **Tested with real files**: a 136 preset SoundFont as .sf2 and as .sf3 (same zones, same loop points, so SF3 loops are now checked) and SFZ test maps with stereo and looped WAVs.
- **WT PWM oscillator** (Wavetable PWM): two copies of the wavetable pulled apart by Pulse width, like PWM on any wave.
- **HyperSaw oscillator**: band-limited saws spread like HyperSaw unison, each with its own **Sync** oscillator and a **Sub** saw an octave down.
- **Arp to matrix**: new modulation sources **Arp step** and **Arp accent**.
- **Audio input**: the plugin has an optional audio input (enable it in your DAW). New **Input follower** modulation source, and **Input** as a modulation source for ring mod, AM and FM on any oscillator. **In gain**, **In attack** and **In release** on the ARP page, plus a built-in **Test beat** to try it without routing audio.
- **Surround**: a new **Surround** knob moves the sound to an optional **Rear** output pair (for 4.0 or 5.1 mixes).
- Soft Knobs and Velocity Map from the Virus are already here as **Macros 1 to 8** and **Velocity** in the matrix.

### Earlier (v0.8.3)
- **Classic Shape**: the picked Wave now holds most of the left half (to about 35%) before it turns into a saw at 50%; 50% to 100% stays saw to pulse.
- **Switching an oscillator to Classic** starts Shape at 0% (when you had not moved it), so you hear the Wave you picked right away.
- Older saves keep their sound (Shape values are converted on load).

### Earlier (v0.8.2)
- **Switched-off oscillators still modulate**: if osc A uses osc B for FM, AM or ring mod, B works as the modulator even when its On button is off (it stays silent). Same for the sub's FM from osc A. Like the Virus.
- **Mod amt goes much deeper for FM and Lin FM**: still 0 to 100%, gentle at the bottom, about 3 times deeper at the top, so one knob is enough to get wild FM. Feedback stays a separate effect.
- Your older saves and the factory presets keep their sound (their FM amounts are converted on load).

### Earlier (v0.8.1)
- **Every filter route**: oscillators, sub and noise can now go to Dry, F1, F2, F1+F2, F3, F1+F3, F2+F3 or F1+F2+F3. Filter 3 always comes last.
- Filter 3 no longer joins F1 and F2 on its own: pick a route with F3 in it. Your older saves keep their sound (when filter 3 was on, F1 becomes F1+F3 and so on).
- Wider route menus on the sub and noise so the full name shows.

### Earlier (v0.8.0): Virus style and vaporwave pack
- **Three new oscillator types**: Classic (analog style shape from sine to saw to pulse, with Pulse width and 64 spectral waves), Grain Table and Formant Table (pitch-synced grains with Formant shift, Spread, Local detune, Interpolation, Simple or Complex).
- **31 new wavetables**: 24 Spectral tables and 7 Vapor tables (Tine Piano, Mellow Brass, Glass Marimba, Dreamy Pad, Chorus Organ, Warm Triangle, Soft Square). All our own, made from scratch.
- **Filter section R tab**: Analog 1, 2, 3 and 4 pole filters; Saturation after filter 1 (11 types); Balance between filters; quick setups Serial 4, Serial 6, Parallel 4 and Split.
- **Punch** knob in the voice bar: extra snap at the start of each note.
- **HyperSaw** unison style (with a quiet sub octave voice), **Lin FM**, and **Triangle / Pos Triangle** FM sources.
- **6 new noises** that move by themselves: Storm, Snowstorm, Stream, Ocean, Tape Hiss and VHS.
- **New effects** (Drive family): **Character** (Warm Boost, Vintage 1 to 3, Pad Opener, Lead Enhancer, Bass Enhancer, Stereo Widener, Speaker Cab) and **Retro Deck** (Cassette, VHS or Vinyl: age, drift, wow, flutter, dropouts, hiss, crackle), each with presets.
- **12 new presets**: Pitch Zap Super Lead, Classic PWM Lead, HyperSaw Anthem, Punchy Analog Bass, Formant Table Choir, Grain Table Bell, Vapor Tine Keys, Chillwave Dream Pad, Lo-Fi Vinyl Keys, Ocean Night, Storm Window, Forest Stream.
- **Right-click menus show modulation**: "Modulated by" lists every source on a control with its amount (type an amount, invert, bypass, remove), plus bypass all and remove all; FX knobs and mixer faders can be modulated from the menu too. On a modulator's own controls the menu also lists everything that modulator moves.
- **Fix: noise name** in the noise display now shows every type (it stopped at Wind).

### Earlier (v0.7.3)
- **Fix: oscillator stayed greyed out** after switching it on, until you clicked its letter.
- **Fix: modulator mode menu** now shows in every mode (Draw, LFO, Random, Komplex, Path), so you can always switch back to ADSR.
- **Fix: Stack and the sub / attack sounds**: with Stack, the sub and an oscillator's attack sound used to play in every stacked voice and add up far louder than the rest. They now play once per note, at the level of an unstacked note.
- **Fix: knob values** like 248.398Hz or 606.741ms now show as 248 Hz and 607 ms. **Double click a value** to type your own; double click the knob still resets it.
- **Fix: FX rack scrolls** with the mouse wheel in the plugin.
- **Fix: spectrum hover label** stays inside the display.
- **Tabs**: Mixer now sits between FX and Matrix.
- **MB Comp Limiter** (was Dance Master): new Threshold, Knee, Attack, Release, Ceiling and Output controls.
- **Sample edits**: right-click a sample display for Normalize, Reverse, Fade in, Fade out, Trim silence, Remove DC, Gain +3/-3 dB, Undo and Revert; **Edit sample...** (or double click the display) opens the sample editor. Edits are saved with the preset and never change the original file.
- **FM, AM and ring mod on sample oscillators**: a sample can now be modulated by another oscillator (it could already be the modulator).
- **Route to filter 3**: oscillators, sub and noise can go to filter 3 only (new F3 choice).
- **Filter HP and LP cut** switch on at 6 dB when you move them off their end, and off again back at the end.
- **Trance Gate decay** is gradual over the whole knob (it barely changed from 60 to 100 percent).
- **Envelope display** shows the attack as a straight vertical line when it is very short.
- **Right-click an effect** in the rack or its list: on or off, presets, reset, move, remove.
- **LapCat 2A Opto** (Dynamics): the Studio 87 LapCat2A leveller (LA-2A class, same maths as the LapCat2A plugin) with its presets, including Thicken Lead Gentle, Thicken Lead Heavy (the thick super lead), Thicken Pad Glue and Thicken Parallel Punch. 30 samples latency; Mix stays in time with the dry sound.
- **New logo**: the Studio 87 cat head in WhiskerWave colours.
- **Save preset dialog** now asks for type, genre, tags and notes. **Tags and genres ignore upper and lower case** (Hardstyle and hardstyle are one), the tag box suggests tags already used (click one, or press Enter), click a tag to remove it, and the filter column scrolls with the wheel instead of running off the window.
- **Right-click knobs and faders**: Reset, Type a value, Copy value and Paste value (plus Modulate with on synth controls), on the mixer faders and FX knobs too.
- **Famous Choir Lead and Famous Choir Lead 2**: a user-made sampled choir lead (Aah Stab plus pulse and vowel choir in a 16 voice stack); version 2 has a louder attack and sub.

### Earlier (v0.7.2)
- **Fix: wavetable picker missing in the plugin window.** The menu under each oscillator display (with its < and > buttons) was in the web mockup but not in the VST3; it now shows in the plugin too, and lists the algorithms in Algorithm mode. Thanks to skei on KVR for the report.
- **Gabber Choir**: the sampled "aah" choir of 90s hardcore, rebuilt from formant tables, a vowel choir layer, breath noise and EQ; fitted to a reference clip (about 5 dB mean difference). Plays chords, fast attack, no glide.
- **Ah Choir Lead, Music Box, Rave Clap**: a choir-like AH lead (no glide, plays chords too; soft attack, "ah" formant near 600 Hz, fitted to a second reference clip within 2.8 dB over 16 harmonics), a ringing music box (near-pure tones with a tine ping) and a hand clap from filtered noise with a short flutter delay and gated room.
- **Fixed: sample voices could read past the end of a sound** (found with AddressSanitizer). It happened now and then on long notes with the Aah Stab and gave a loud low rumble after the release. Sample reads are now always inside the sound.
- **Choir Lead**: the AH saw lead layered with the Hardcore Aah Hit choir sample (played once, with its own drive split).
- **Sleepless Pizz**: the classic mid-90s trance pizzicato riff sound, built from the pizz sample plus a detuned-saw pluck and a soft triangle layer in a big hall.
- **Two "AH" hardcore leads**: Stick Figure Ah Lead (four detuned saws at about ±4 and ±13 cents plus a centre square, 2 ms attack, 90 ms decay to -8 dB, filter closing from about 7 kHz to 1.8 kHz, 3/16 ping-pong delay, short reverb) and Stick Figure Ah Lead 2 (fitted to a reference clip: saws, an octave-up saw layer, a narrow pulse, a touch of "ah" vowel, formant lifts at 960 Hz and 1.6 kHz; its first 12 harmonics are within 2.5 dB of the clip on average).
- **Piano roll Keep playing** (on by default): loading new MIDI (a pattern, an import, Generate, Clear) swaps the notes while the roll keeps playing in time; turn it off to stop instead.
- **Arrow keys step lists**: in the mockup, Up and Down on a focused list (key, scale, any menu) keep stepping it; before, the focus jumped away after one step and the arrows moved the roll notes instead.
- **Matrix +**: a + button right under the last route (at the top while the list is empty) and in an empty grid cell, next to the existing Add route buttons.
- **Renaming**: Enter saves and Escape cancels in every mockup dialog; macro names can now be renamed in the plugin too (double click the name).
- **Aah Stab sample fixed**: the built-in Aah Stab has a messy stretch 0.12 to 0.20 s in (tone blips at about 620 Hz, 1 kHz and 280 Hz, 12 to 25 dB above the sound around them, part of the source sample), heard as a click in Rave Choir Stab. A spectral repair of only that stretch takes them out; the rest of the sample is unchanged.

### Earlier (v0.7.1)
- **Piano roll Follow and Find key**: change the key or scale and the notes move with it (by scale step, every slot), to browse keys and scales; Find key reads the notes and sets the key and scale (also on MIDI import and pattern load; right about 72 percent of the time on 167 known patterns, most misses are the relative major or minor). Same results in the plugin and the mockup (checked in CI).
- **Rave vault**: 100 original rave melodies in the pattern library (trance, hardcore and makina, eurodance and hardstyle, donk and house, phonk, synthwave, DnB and more).
- **10 more presets**: six donk basses (3:1, 4:1, 5:1 and 2:1 FM knocks with fast FM envelopes and pitch knocks), Commurrce Lead (2000s hands-up lead: hypersaw, pulse, square sub, saturation, 1.4 kHz edge, legato glide), JP Super Lead, JP Super Pluck and Dust Storm Pad (JP-8000 supersaw curves).
- **Seed codes**: Generate, type any number 1 to 999999999, Make: the same code always gives the same sound (plugin and mockup are checked to match). Copy shares the code.
- **Randomize by section**: 12 sections (Osc, Warp, Unison, Sub+Noise, Filter, Amp env, Mod env, LFO, Matrix, FX, Arp, Pitch) in any mix, an Amount slider, Mutate and Undo.
- **16 new factory presets**: 12 use the built-in samples (house, rave, happy hardcore and liquid pianos, trance and eurodance pizz, rave choir stab, grain choir pad), plus Mix Ready Supersaw, Split Reese, Strings Hall and Disperser Hard Bass. Chains follow genre mixing research: low cuts, tamed 2 to 5 kHz, mid/side and band split processing, sends with low cut. All bass presets now keep the lows below 150 Hz mono (measured side lows were up to -7 dB, now -30 dB or lower).
- **Cleaner FM and Fold**: FM is band-limited for its modulator and the modulator is smoothed in the 4x path (measured on high notes: about 70 dB less aliasing with a sine modulator, about 20 dB less with a saw modulator); Fold and Clip warps use anti-derivative anti-aliasing (22 to 26 dB less on Fold, tone unchanged).
- **Sound quality** in the gear menu: Normal (same as the mockup), High (the synth runs at twice the rate inside: measured 5 to 17 dB less aliasing on Fold, Clip, Bend, PWM, Sine Fold and Sync warps on high notes; plain wavetables, FM and the filter were already clean; about twice the CPU, 12 samples latency), or High only when the DAW renders.
- **SoundFont and SFZ**: the sampler loads .sf2 and .sf3 SoundFonts (pick the instrument; key and velocity zones, tuning, volume and loops come along; stereo pairs are mixed to mono) and .sfz maps with their samples. MP3 now opens in the plugin too (WAV, AIFF, FLAC, OGG, MP3).
- **Drop menu**: drop a sound on an oscillator and choose: sample, granular, or a wavetable (Auto, whole file = 1 frame, one cycle = 1 frame, 32 cycles found by pitch, cut every 2048 samples). Drop an SFZ folder or a SoundFont and it loads as an instrument.
- **Cleaner Sync warp**: the restart of each cycle is smoothed (polyBLEP) and the wave is band-limited for the sync speed: measured about 30 dB less aliasing on high notes, in Normal quality too.
- **Wave Lab import choice**: Auto, Whole file = 1 frame, One cycle = 1 frame, or samples per frame, for Load WAV, Audio to wavetable and Sample to wavetable. Single-cycle files stay one wave; the mockup reads WAV at its own sample rate.

### Earlier (v0.7.0)
- **Piano roll edits like a DAW**: select (click, Shift click, box), move and resize groups (both edges), Alt drag to copy, right drag to erase, cut, copy, paste, duplicate, undo and redo (200 steps), quantize, legato, reverse, stretch, humanize, transpose by scale step or octave, velocity of many notes at once, zoom and scroll, Draw and Select tools, an Edit menu with the shortcuts.
- **Roll tempo and Sync**: its own BPM, or Sync: the DAW tempo, and while the DAW plays the roll plays with it, locked to its bars (it starts, stops and jumps with the DAW). Checked offline in CI with a simulated DAW.
- **Key and scale** like Ableton Live: 18 scales, lit scale rows, root marks, Fold to the scale, new and moved notes snap to the scale, Fit to scale, Add chord; the generator writes in the key and scale you pick.
- The whole roll (notes, tempo, key, scale) is saved with your DAW project.
- **Sampler**: the Sample engine plays built-in instruments (Dance Piano, Synth Pizz, Aah Stab), your own file, or a key map of several files with velocity layers. Drop files on an oscillator, or use its menu. Root from the file name (C4 = MIDI 60) or found by pitch detection. Start, End, loop part, Loop, Ping-pong, X-fade and Key track; drag the markers on the display.
- **Audio to wavetable**: a recording of one note becomes 32 frames (its pitch is found, single cycles from the attack to the end). Also from a loaded sample: Turn into a wavetable.
- **Step sequencer**: 4 to 64 steps on 4 pages, plus 4 drawn lanes that are modulators (Seq lane 1 to 4). Arp: 12 orders and 24 rhythms (Euclid too).
- **Piano roll**: pattern slots A to H (switch at the next bar, Chain), automation lanes (velocity, mod wheel, pitch bend, aftertouch, Roll lane A and B as modulators), MIDI out to the DAW, Drag MIDI into the DAW.
- **Chord invert** next to NOTES: octave, even, odd and shuffle spreads of the notes you hold.
- **Vintage render modes**: PPG, 12-bit, Raw and Lo-fi 64 next to 8-bit, Stepped and Lo-fi.
- **Wave Lab**: Formula tab (x and w, 11 examples), draw modes Line and Steps 8 to 64, Copy frame, Paste frame, Flat, Even only, Formant down and up, and a new Table map panel with a filter sweep (low pass, high pass, band pass, comb) over the whole table. The page now uses its full height.

### Earlier (v0.6.0)
- **ARP piano roll** below the step grid: draw, move, resize and delete notes, velocity lane, 1 to 8 bars, snap down to 1/32 and triplets. Play, Stop and Loop run it sample-accurate at the Arp tempo into the synth. Import MIDI and Export MIDI (standard .mid). Pattern library (169 generic patterns) and Generate (key, mode, style, seed) from the JPurrr-8000 melody generator.
- **Preset browser** (click the preset name): search, type, genre, tags, rating, favourites, sort, history, details editing, Generate, Random, Import, Export. The old Presets page is gone.
- **FX displays** for 19 more effects that change with the mode: Envelope Filter, Freeze, Freq Shifter, Noise Gate, Granular, Wide, Pitch Shift, Purrr Voice Channel, Ring Mod, Rotary, Stutter, Bass Weight, Talk Box, Transient, Autotune, Unisoniser, Utility, Vocal FX, X-over Delay. Talk Box vowel menus fit.
- Wave Lab uses the full width in three columns. Knob rows in Sub, Noise and Modulators are centred. Overflow check on every page and every effect mode (tools/check_overflow.py): clean.

### Earlier (v0.5.0)
- **Speech oscillator** (text to speech): pick Algorithms: Speech in the wavetable browser, click Say and type words. Every key says them at its pitch. Plays Whole text, Word per key or Syllable per key (play lyrics one note at a time); the vowel holds while the key is held. Shape is speed, Mod the voice size. Our own formant synth and English rules; robot-like by design, brackets like [HH AX L OW] for exact sounds.
- Algorithms bank in the wavetable browser: FM 2-op, 4-op and 6-op, String (plucked), Modal (struck bells and bars), Vowel (a voice through three formants) and Additive (24 harmonics). Each has two knobs, Shape and Mod.
- Wave envelope per oscillator: Travel Env Once or Env Loop follows your own 6 point envelope (Env button).
- Formant warp: moves the formants of the wave while the pitch stays.
- Modulators: Komplex (two step curves with blend and entropy) and Path (a point on a circle, figure 8, Lissajous, square, triangle, star or spiral, or where you drag it); a Path has two outputs, X and Y.
- ARP page: Plays Arp, Sequencer or Both (Both is the old behaviour).
- Effects: one EQ module with modes Standard, Analog, Digital, Paragraphic and Dynamic; the Drive family adds Dual Band Drive and Colour EQ (dynamic) next to mono and multiband drive. Switching a mode keeps every knob with the same name.
- Wave Lab: Variations builds a whole table from one frame with any warp growing across the frames.
- FX rack fits three modules without a scrollbar.

### Earlier (v0.4.0)
- Bigger window (1440 x 960 design). The FILTER module sits on the Sound page: filters 1, 2 and 3, ALL with link modes (Together, Opposite, Half), Serial or Parallel, an extra high-pass and low-pass per filter (6 to 96 dB), Res comp.
- New filters: MG Ladder, MS-style, Jupiter-style, JP-style, SEM-style, Prophet-style, Digital 24, Morph (low to band to high on Shape) and Vocal (vowels).
- Oscillators: Wave travel (Loop, Once, Ping-pong), Vintage (8-bit, Stepped, Lo-fi), Phase Trig or Free, six new warps (Shape, Sine Fold, Rectify, Ring, Cubic, Phase Dist), attack sound Low cut and High cut, snappier Piano body.
- Envelopes, Serum style: drag the dots, values on top, time grid, ms or BPM, Digital, Analog or PPG character, Delay stage, AD and ADSR loops. Drawn envelopes start with 4 points.
- LFOs: Envelope (once) trigger, Delay, Rise, chaos shapes (Lorenz, Rossler, Logistic).
- Matrix: Audio Out source (the synth's own level) and a Via control per route.
- Noise: 18 types (new: Chaos, Geiger, Digital, 8-bit, Static, Rain, Fire, Hum). Sub and Noise get their own displays.
- Effects in families: Add effect shows 12 families, the Type menu inside a module switches the flavour.
- New and upgraded effects: Purrr Voice Channel (the real tube engine), Vocal FX (Chipmunk, Monster, Opera, Choir, Robot, Whisper), Unisoniser, Rotary, X-over Delay, chorus BBD / Juno I, II, I+II / Virus, delay Modulated / Reverse / Hold, Reverb with the Purrrverb rooms and Lexicat modes, negative flanger, trance gate level and decay per step, Imager live stereo field, OTT drag bands, Talk Box "Say a word".
- Taller keyboard and wheels.

Windows and macOS installers are not code signed or notarized, so the system shows a notice on first run. See INSTALL.txt.

Studio 87. AGPL-3.0-or-later.
