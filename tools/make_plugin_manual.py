# Builds docs/WhiskerWave-manual.pdf: install, quick start, a numbered tour of every page of the real window, the FX reference and the technical notes.
# Pictures come from the compiled plugin (docs/tour/*.png, taken by CI). Control names, ranges and tips come from the engine data (data/params.json, data/fx.json).
# Usage: python3 tools/make_plugin_manual.py <version>
import json, sys, os
from PIL import Image, ImageDraw, ImageFont
from reportlab.lib.pagesizes import A4, landscape
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Image as RLImage, Table, TableStyle, PageBreak, KeepTogether
ver = sys.argv[1] if len(sys.argv) > 1 else 'dev'
L = json.load(open('data/layout_raw.json')); PR = {p['key']: p for p in json.load(open('data/params.json'))}; FX = json.load(open('data/fx.json'))
INK = colors.HexColor('#1b1c22'); DIM = colors.HexColor('#5b6070'); PINK = colors.HexColor('#FF1383'); TEAL = colors.HexColor('#009572')
H1 = ParagraphStyle('h1', fontName='Helvetica-Bold', fontSize=20, leading=24, textColor=INK, spaceAfter=8)
H2 = ParagraphStyle('h2', fontName='Helvetica-Bold', fontSize=14, leading=18, textColor=INK, spaceBefore=8, spaceAfter=5)
H3 = ParagraphStyle('h3', fontName='Helvetica-Bold', fontSize=11, leading=14, textColor=TEAL, spaceBefore=6, spaceAfter=3)
P = ParagraphStyle('p', fontName='Helvetica', fontSize=9.5, leading=13, textColor=INK, spaceAfter=4)
S = ParagraphStyle('s', fontName='Helvetica', fontSize=7.6, leading=9.6, textColor=INK)
SB = ParagraphStyle('sb', parent=S, fontName='Helvetica-Bold')
def esc(s): return str(s).replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')
def rng(p):
    if p.get('list'): return ', '.join(map(str, p['list'][:9])) + (' ...' if len(p['list']) > 9 else '')
    f = lambda v: ('%g' % v)
    return '%s to %s%s' % (f(p['min']), f(p['max']), p.get('u', ''))
def dflt(p):
    if p.get('list'): i = int(round(p['d'])); return str(p['list'][i]) if 0 <= i < len(p['list']) else str(p['d'])
    return ('%g' % p['d']) + p.get('u', '')
def table(rows, widths):
    t = Table(rows, colWidths=widths, repeatRows=1)
    t.setStyle(TableStyle([('BACKGROUND', (0, 0), (-1, 0), colors.HexColor('#e9e4f3')), ('VALIGN', (0, 0), (-1, -1), 'TOP'), ('GRID', (0, 0), (-1, -1), .3, colors.HexColor('#c9c9d2')), ('LEFTPADDING', (0, 0), (-1, -1), 3), ('RIGHTPADDING', (0, 0), (-1, -1), 3), ('TOPPADDING', (0, 0), (-1, -1), 2), ('BOTTOMPADDING', (0, 0), (-1, -1), 2)]))
    return t
story = []
W = landscape(A4)[0] - 24 * mm
story += [Paragraph('WhiskerWave', H1), Paragraph('Wavetable synth by Studio 87. Manual for version %s (test build).' % esc(ver), P), Spacer(1, 4)]
if os.path.exists('docs/tour/sound.png'): story.append(RLImage('docs/tour/sound.png', width=W * .78, height=W * .78 * 950 / 1351))
story += [Paragraph('What this build is', H2),
  Paragraph('WhiskerWave is free and open source (AGPL-3.0-or-later). It collects nothing: no telemetry, no accounts, no network use. Everything is inside the installer and works offline.', P),
  Paragraph('<b>Honest status.</b> The sound engine of the plugin is complete and matches the web mockup in automated comparisons: 6 wavetable oscillators with unison, warp, FM and ring modulation, sub and noise, 47 filter types, 16 modulators, 4 LFOs, 64 modulation routes, 8 macros, arpeggiator with step sequencer, 49 effects in a rack of freely built chains with band and Mid/Side splitting, mixer with two effect buses, lookahead limiter and 72 factory presets. It has <b>not been judged by ear and not been tested in a real DAW or on a real Mac or Windows PC by a person yet</b>. It passes the automatic plugin checks (pluginval) on Linux. Treat it as a test build.', P),
  Paragraph('<b>Whole window.</b> Every page of the web mockup is in the plugin window: Sound, Matrix, FX rack, Mixer, Arp (with its piano roll) and Wave Lab, plus the preset browser, undo and history, favourites, themes, Guide and Settings.', P),
  PageBreak(), Paragraph('Install', H1),
  Paragraph('<b>Windows:</b> run the .exe installer. The VST3 goes to C:\\Program Files\\Common Files\\VST3, the standalone app and the uninstaller to Program Files\\Studio 87\\WhiskerWave. Windows may show a SmartScreen notice because the installer is not code signed: choose More info, then Run anyway.', P),
  Paragraph('<b>macOS:</b> open the .pkg. It installs the VST3 for all users, the standalone app and an Uninstall WhiskerWave app. The package is not notarized: right click it and choose Open the first time.', P),
  Paragraph('<b>Linux:</b> for a Flatpak DAW, install the Flatpak extension that matches your DAW runtime. For a normal DAW, copy the WhiskerWave.vst3 folder from the tarball to ~/.vst3. To remove it, delete that folder or uninstall the Flatpak extension.', P),
  Paragraph('<b>Your presets</b> are saved as .wwpreset files in the Studio 87/WhiskerWave/presets folder of your user data folder (Windows: %APPDATA%, macOS: ~/Library/Application Support, Linux: ~/.config or the XDG data folder). The uninstallers keep them unless you choose to delete them. Presets use the same format as the web mockup.', P),
  Paragraph('Quick start', H1),
  Paragraph('1. Load WhiskerWave on an instrument track. 2. Click the preset name at the top, or the arrows beside it, to pick a preset. Click the preset name to open the browser: search, filter by type, genre, tags, rating and favourites, sort, edit details, Generate and Random. 3. Play. The keyboard at the bottom also plays with the mouse. 4. Sound page: pick a wavetable per oscillator and move Wave Pos. 5. Drag the round handle of an envelope, LFO or macro onto any knob to modulate it (or right click the knob and choose Modulate with). All routes are on the Mod + Matrix page, as a grid or as a list. 6. FX page: pick a track at the top, then + Add effect. Every effect can be added as often as you like, in any order. 7. Save keeps your sound as your own preset.', P),
  Paragraph('Drag a knob up or down to turn it. Hold Shift for fine steps. Double click resets it. The mouse wheel also works. Hover over any control for its info bubble.', P), PageBreak(),
  Paragraph('Seed codes and Randomize', H1),
  Paragraph('Open the preset browser and click <b>Generate</b>. Type any number from 1 to 999999999 in the seed box and click <b>Make</b>: the same number always gives the same sound, in the plugin and in the web mockup. <b>Copy</b> puts the code of the last made sound on the clipboard, so you can share a sound as a short number. A seed code rebuilds a generated sound; a sound you have edited is saved as a preset file (Save, Export, Import) instead.', P),
  Paragraph('<b>Randomize</b> changes only the sections you light up: Osc, Warp, Unison, Sub+Noise, Filter, Amp env, Mod env, LFO, Matrix, FX, Arp and Pitch, in any mix (All / none toggles them). <b>Amount</b> sets how far it moves from the current sound; at 100% with every section lit it makes a fresh seed sound. <b>Mutate</b> is a small nudge, <b>Undo</b> takes the last change back.', P),
  Paragraph('<b>Built-in sample presets:</b> 90s House Piano, Modern House Piano, Rave Piano, Happy Hardcore Piano, Sampled Piano Stab, Soft Liquid Piano, Trance Pizz, Eurodance Pizz, Wide Pizz Echo, Rave Choir Stab, Choir Grain Pad and Hardcore Aah Hit use the built-in instruments with mix-ready chains (low cut, tamed 2 to 5 kHz, width only above the lows, sends with low cut). Every bass preset keeps the lows below 150 Hz mono. Levels and stereo were measured, not judged by ear.', P),
  Paragraph('Speech: a quick vocal on the keys', H1),
  Paragraph('Open the wavetable browser of an oscillator and pick <b>Algorithms: Speech</b>. Click the <b>Say</b> button and type the words. Every key now says them at its own pitch. Plain English works; the sounds it found are shown under the box. For an exact sound type ARPAbet in square brackets, for example [HH AX L OW]. Commas and full stops make short pauses.', P),
  Paragraph('<b>Plays:</b> Whole text says everything on every key. Word per key says the next word on each new key. Syllable per key sings the next syllable on each new key, so you can play a lyric one note at a time (Mono mode works best). While a key is held the vowel is held, so long notes sing; the end of the word comes when you let go, so give the amp envelope some release. <b>Restart</b> After a pause starts the words again when no key was held for 2 seconds.', P),
  Paragraph('<b>Shape</b> is the speed (half to double), <b>Mod</b> the size of the voice (big and low to small and high). Everything else works on it as on any oscillator: filters, envelopes, Talk Box, Autotune, Vocoder, effects.', P),
  Paragraph('How it works: our own formant synthesiser (a cascade of five resonators for the voice and a noise branch for s, sh, f and t sounds) driven by our own English letter to sound rules and a small word list. It is robot-like by design and spells some words wrong; use the brackets for those. Nothing of it has been checked by ear yet.', P)]
if os.path.exists('docs/tour/sound_speech.png'): story.append(RLImage('docs/tour/sound_speech.png', width=W * .6, height=W * .6 * 1013 / 1520))
story += [PageBreak()]
PAGES = [('sound', 'Sound'), ('mod', 'Matrix'), ('fx', 'FX'), ('mixer', 'Mixer'), ('arp', 'Arp'), ('wave', 'Wave Lab'), ('presets', 'Preset browser')]
NOTE = {'sound': 'Three oscillator panels. Each holds two oscillators (A and D, B and E, C and F): the small switch beside OSC chooses which one you see. Sub, Noise, the two filters and the modulators are below. The display shows every frame of the wavetable, with the playing frame in front. Sample engine: the display shows the sound with its Start (S), End (E) and loop (L) markers; drag them. The menu under it loads a built-in instrument (Dance Piano, Synth Pizz, Aah Stab), your own file (WAV, AIFF, FLAC, OGG, MP3), a SoundFont (.sf2, .sf3: pick the instrument from its list) or an SFZ, or several files as a key map (a note in the file name, C4 = MIDI 60, sets the root key; without one the pitch is detected; files on the same note become velocity layers in name order). You can also drop files or an SFZ folder on an oscillator: a menu asks whether a sound becomes a sample, granular, or a wavetable (Auto, Whole file = 1 frame, One cycle = 1 frame, 32 cycles found by pitch, or cut every 2048 samples). Loop: Off plays once, Loop or Ping-pong repeat the loop part while the key is held, X-fade smooths the loop point; Key off plays every key at the pitch of the sample. Turn into a wavetable makes 32 frames from the sample.',
        'filter': 'Both filters with all their controls. The curves are measured from the real filter code and show level in dB against frequency in Hz; drag in a curve to move the cutoff. The middle shows both filters together, and a pad that sets cutoff and resonance in one move.', 'mod': 'The four global LFOs at the top. Sources on the left: drag any of them onto a knob on any page. The matrix shows every source against every group of controls: click a cell to add or remove a route, scroll to change its amount. List shows the same routes one per row with amount, one way or two way, bypass and remove.',
        'fx': 'Pick the track at the top (Main is the master, FX 1 and FX 2 are the send buses). The list on the left is the chain, top to bottom. The Band Split effect holds its own chains per band: click a band to go inside.',
        'mixer': 'One strip per track with sends to FX 1 and FX 2, pan, fader and meter. The meters show dB on the same scale as the faders: blue is low, purple is hot, pink from -1 dB up is close to clipping.',
        'arp': 'Arpeggiator (12 orders: Up, Down, Up/Down, Random, As Played, Chord, Up/Down with repeated ends, Converge, Diverge, Velocity, Thumb, Pinky; 24 rhythms including Euclid) and its step sequencer: 4 to 64 steps on 4 pages, on or off, velocity, transpose and ratchet per step, plus 4 lanes you draw that work as modulators (Seq lane 1 to 4 in the matrix). Below it a piano roll of up to 8 bars that edits like a DAW piano roll. Pattern slots A to H hold 8 patterns; a click switches at the next bar, Chain plays the filled slots in turn. Lanes under the notes draw velocity, mod wheel, pitch bend, aftertouch and two roll lanes (Roll lane A and B in the matrix). MIDI out sends the roll and the arp notes to the DAW; Drag MIDI drags the pattern into the DAW as a .mid file. Draw tool: click to add a note (its length is the last one you set); Select tool (or Shift drag): drag a box to select. Drag notes to move them (Alt: off the grid; Alt at the start: copy), drag either edge to change start or length, right click or right drag to delete, drag in the velocity lane (moves all selected notes together). Keys: Ctrl+Z and Ctrl+Shift+Z undo and redo, Ctrl+C, X, V, D copy, cut, paste and duplicate (paste goes to the gold mark in the ruler; click the ruler to move it), Ctrl+A, Delete, arrows transpose (Shift: an octave; Ctrl: velocity), Left and Right move by the grid (Shift: length), Q quantize, L legato, H humanize, B switches the tool, Space plays. The Edit menu has all of these plus Reverse, Stretch, Fit to scale and Add chord. Zoom with Ctrl + wheel or the - + Fit buttons, scroll with Shift + wheel or by dragging the ruler, Alt + wheel changes the row height. BPM is the roll tempo; Sync uses the DAW tempo, and while the DAW plays the roll plays with it, locked to its bars (it starts and stops with the DAW). Key and scale like a DAW: Scale lights the rows of the key, marks the root, and new or moved notes land on scale notes; Fold shows only the scale rows; 18 scales. Import MIDI and Export MIDI read and write standard .mid files (drum channel skipped). Pattern library and Generate fill the roll with ready patterns and with melodies from the JPurrr-8000 generator in the key and scale you picked.', 'presets': 'The preset browser (click the preset name at the top). Left: the list. Middle: search, sort, type, genre, tags, minimum rating, favourites, Factory or My presets, and history. Right: details (name, type, genre, stars, tags, notes, save, duplicate, delete, export, import) and Generate (amount, groups, randomize, mutate, undo, text prompt). Footer: Random preset, Import, Export, Save current.'}
NOTE['mod'] = 'Every modulation route is one row: on or off, source, target, amount (drag, scroll, double click for 0), direction (both ways, up only, down only), More and remove. More opens the curve (linear, exponential, logarithmic, S-curve), the smoothing in ms and the settings of the source itself (type, ADSR, loop or once, shape, sync, rate) right under the route. Grid shows sources by target groups; click a cell to edit its routes below the grid.'
NOTE['wave'] = 'Make your own wavetable for the oscillator picked on top. 1 Start from: a factory table, an imported WAV or image, text, a morph of two tables, or a formula (x is the place in the cycle, w the frame; 11 examples). 2 Edit the frames: click a frame in the strip, then draw on the white wave: Free, Line, or Steps 8 to 64 (chiptune steps); Copy frame, Paste frame and Flat. 3 Tools shape one frame (normalize, reverse, smooth, invert, mirror, fold, octave up, remove DC, random, basic waves, variations) or the whole table (fill between keys, spectral fill, normalize all, blur frames, bake warps, copy to all, export WAV). 4 Harmonics: drag a bar; odd only, even only, darker, brighter, formant down and up (the spectrum moves, the pitch stays), phase scatter. Import also has Audio to wavetable (a recording of one note: its pitch is found and 32 single cycles from the attack to the end become the frames) and Sample to wavetable (the same from the sample loaded in the oscillator). 5 Table map: every frame by its harmonics (brighter is louder), click to pick a frame; the filter sweep runs a low pass, high pass, band pass or comb over the table with the cutoff moving from the first to the last frame.'
os.makedirs('/tmp/wwtour', exist_ok=True)
try: fnt = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 11)
except Exception: fnt = ImageFont.load_default()
for pg, title in PAGES:
    alt = {'mod': 'mod_more', 'fx': 'fx_preset', 'mixer': 'mixer2', 'wave': 'wave_user'}.get(pg)  # pictures with content in them
    src = 'docs/tour/%s.png' % (alt if alt and os.path.exists('docs/tour/%s.png' % alt) else pg)
    if not os.path.exists(src): continue
    im = Image.open(src).convert('RGB'); dr = ImageDraw.Draw(im); rows = [[Paragraph('#', SB), Paragraph('Control', SB), Paragraph('Range', SB), Paragraph('Default', SB), Paragraph('What it does', SB)]]
    items = []
    if pg in L and pg != 'fx':
        for it in L[pg]['items']:
            if it['t'] not in ('knob', 'sel', 'seg', 'btn') or not it.get('k') or it['k'] not in PR: continue
            if pg == 'mod' and it.get('pg') and 265 <= it['r'][1] < 745: continue
            if pg != 'sound' and not it.get('pg'): continue
            if pg == 'sound' and it['k'][:2] in ('b.', 'c.'): continue
            items.append(it)
    items.sort(key=lambda it: (round(it['r'][1] / 46), it['r'][0])); seen = set(); n = 0
    for it in items:
        if it['k'] in seen: continue
        seen.add(it['k']); n += 1; x = it['r'][0] + 36; y = it['r'][1]; dr.ellipse([x - 7, y - 7, x + 9, y + 9], fill=(255, 19, 131)); tx = str(n); tw = dr.textlength(tx, font=fnt); dr.text((x + 1 - tw / 2, y - 6), tx, fill=(255, 255, 255), font=fnt)
        p = PR[it['k']]; rows.append([Paragraph(str(n), S), Paragraph(esc(p['l']) + ' <font color="#5b6070">(' + esc(it['k']) + ')</font>', S), Paragraph(esc(rng(p)), S), Paragraph(esc(dflt(p)), S), Paragraph(esc(p['tip']), S)])
    out = '/tmp/wwtour/%s.jpg' % pg; im.save(out, quality=88)
    story += [Paragraph(title + ' page', H1), Paragraph(NOTE[pg], P), RLImage(out, width=W * (.74 if len(NOTE[pg]) < 1200 else .56), height=W * (.74 if len(NOTE[pg]) < 1200 else .56) * im.height / im.width), PageBreak()]  # a long note gets a smaller picture so both fit on one page
    if len(rows) > 1: story += [Paragraph(title + ': controls', H2), table(rows, [8 * mm, 46 * mm, 44 * mm, 22 * mm, W - 120 * mm]), PageBreak()]
story += [Paragraph('Effects', H1), Paragraph('49 effects. Each can be used on any track, on the send buses, on the master or inside a band of a Band Split, as many times as you like. Every effect knob can be a modulation destination. Vocoder, Talk Box and Autotune need no microphone: they work on the sound of the synth itself.', P)]
cats = []
for f in FX:
    if f['cat'] not in cats: cats.append(f['cat'])
for c in cats:
    story.append(Paragraph(esc(c), H2))
    for f in [x for x in FX if x['cat'] == c]:
        rows = [[Paragraph('Control', SB), Paragraph('Range', SB), Paragraph('Default', SB), Paragraph('What it does', SB)]]
        for p in f['ps']: rows.append([Paragraph(esc(p['l']), S), Paragraph(esc(rng(p)), S), Paragraph(esc(dflt(p)), S), Paragraph(esc(p['tip']), S)])
        story.append(KeepTogether([Paragraph(esc(f['name']), H3), Paragraph(esc(f['tip']), P), table(rows, [38 * mm, 52 * mm, 24 * mm, W - 114 * mm]), Spacer(1, 4)]))
story += [PageBreak(), Paragraph('Under the hood', H1)]
for t in ['Engine: up to 256 voices (32 ready at start, more are made when you raise Polyphony), each with 6 wavetable oscillators (41 factory tables, 32 frames, 11 band limited levels), a sub oscillator, noise, 2 filters with 47 types and 16 modulators. Control values are computed every 32 samples and ramped in between.',
          'Smoothing: knob moves glide over about 15 ms. Wheel, pitch bend and aftertouch are smoothed over 8 ms. A stolen voice fades out over 6 ms.',
          'Oversampling: warp, FM and feedback run at 4 times the sample rate. Distortion, Fat Drive, Ring Mod, Vowel, Talk Box, Exciter, Maximizer, Tape run their curve at 4 times the sample rate with steep filters. The curves with hard corners (Hard clip and Fold in Distortion, the Wavefolder, Fat Cat) run at 16 times. The delay saturation and the Bass Weight run at 2 times.',
          'Sustain pedal (CC 64), mod wheel (CC 1), pitch bend and channel aftertouch are supported.', 'Latency: the master limiter looks 5 ms ahead. The plugin reports this delay to the host, so tracks stay lined up. With the limiter off the plugin reports 0. Effects with their own look-ahead or delay inside a chain (Maximizer 5 ms, Tape 8 ms, the pitch based effects) delay only their own path and line their dry signal up for the Mix knob.',
          'Autotune and Vocoder read the pitch of the newest note from the synth itself, including glide and pitch bend. There is no pitch detection and no added delay. On chords they follow the newest note.',
          'Testing: the C++ engine is compared against the engine of the web mockup with the same notes and settings: about 75 synth scenarios, about 150 effect scenarios and all 72 factory presets through the whole signal path must give the same result (to five decimals where nothing random is involved). Aliasing of the drive effects is measured with a 2.8 kHz sine at full drive, and every preset is rendered at 44.1, 48 and 96 kHz to check that it keeps its level. Every effect is also run three times in a row, inside nested band splits and while chains are swapped, with memory and undefined behaviour checkers on. These are measurements. Nothing has been judged by ear yet.']:
    story.append(Paragraph(esc(t), P))
doc = SimpleDocTemplate('docs/WhiskerWave-manual.pdf', pagesize=landscape(A4), leftMargin=12 * mm, rightMargin=12 * mm, topMargin=11 * mm, bottomMargin=11 * mm, title='WhiskerWave manual', author='Studio 87')
doc.build(story); print('ok', os.path.getsize('docs/WhiskerWave-manual.pdf'))
