# Lyserginum

Lyserginum is a monophonic bass line synthesizer after the classic silver bass line box of 1982: a VST3 plugin, an
Audio Unit (macOS) and a standalone app, free for everyone. It has what the instrument had and nothing more: the
sawtooth and the square, the filter with CUT OFF, RESONANCE, ENV MOD and DECAY, the accent, the slide, the step
sequencer. The oscillator and the circuits that drive the filter and the VCA (the gate, the two envelope generators,
the accent circuit with the capacitor that keeps charge between accents, the cutoff control, the slide) are modelled
from the instrument's schematic, with the part values under the numbers the schematic gives them. The filter is
Vital's diode ladder filter (`src/vital/diode_filter.h`, by Matt Tytel, GPL v3), taken for one voice and nothing else
of Vital. The name, the mark and the front panel are Lyserginum's own.

Written on JUCE 8. The ARP tab (its sequencer, piano roll and the Melody Atoms generators) comes from Wanderer and
Corpuscular, and the filter from Vital; all are GPL v3, so Lyserginum is free software under the GNU GPL v3 as well
(see `LICENSE`): whoever is given the plugin may ask for its source.

Version 0.1.0. Author: AkaTorich, 2026.

## The panel

The panel is laid out as the instrument's own: WAVEFORM and the six knobs TUNING, CUT OFF FREQ, RESONANCE, ENV MOD,
DECAY, ACCENT along the top; TEMPO at the left and VOLUME at the right of the middle; the keys with their lamps on
the dark plate at the bottom. The built-in look is a brushed silver plate with black lettering, silver knobs and red
lamps. The instrument's controls do what the circuit does, with its quirks:

- ENV MOD never goes to nothing, and turning it up lowers the cutoff the envelope starts from.
- DECAY sets the filter envelope of plain notes (about 0.2 to 2.5 s); an accented note always has the short one.
- ACCENT makes accented notes louder and opens the filter on them. With RESONANCE turned up the accent's push is
  rounded by a capacitor that does not empty between notes, so accents in a row climb higher and higher.
- The square is made out of the sawtooth, so its pulse is not symmetrical and its width drifts with the pitch.

TEMPO, RUN/STOP, the HOST / INT switch beside TEMPO, the TRACK / PATT. GROUP and MODE selectors and every switch of
the lower plate belong to the sequencer (below), which works as the instrument's own.

There is nothing else on the panel: no added controls of any modification. The filter squeals at full RESONANCE but
does not sing by itself, as on the instrument.

**The display** (top right; the instrument has none) shows the preset and, under it, where the sequencer stands
(mode, group, section and pattern, the step number, or the track and its measure), and a control's value while
it is moved. A click on it opens the memory's menu: presets (1024 in sixteen banks of 64, and your
own; all of them are files in `Documents\Lyserginum\Banks`, the plugin carries none), Save Preset As, patterns, Save Pattern As, the skin, Export Skin, the accent velocity, and Precision: how
finely the model is stepped. Normal steps its fast part (oscillator, filter, VCA) at about 96 kHz, High at about
192 kHz: the same circuit either way, High costs twice the work and is kept with the project. The arrows beside the
display step through presets (upper pair) and patterns (lower pair). A knob: drag up and down (Shift for fine), wheel, double click for its rest position.

## Playing it

- **Keys** (RUN off): notes from the host or a keyboard. A note pressed while another is held does not strike again:
  it slides. A note struck at or above the accent velocity (100 unless changed in the menu) is accented. The A of
  110 Hz is MIDI note 45.
- **The sequencer** (RUN/STOP lit) is the instrument's own, switch for switch, after its owner's manual of 1982
  (`docs/sequencer_303.md` says what every switch does in every mode). Its memory is the instrument's: 64 patterns
  (4 groups x sections A, B x 8) and 7 tracks of 64 measures, kept with the project.
  - **PATTERN WRITE**: a key 1 ... 8 and A or B choose the pattern; its key held with PATTERN CLEAR empties it.
    PITCH MODE: the pitches, key after key (DOWN or UP held with the key: an octave down or up; BACK: one back).
    TIME MODE: the time, step after step: DOWN a note begins, UP it goes on, ACCENT a rest. Accent and slide: PITCH
    MODE, TAP for every pitch, and with TAP held ACCENT or SLIDE. FUNCTION ends a mode; FUNCTION held with STEP,
    once for every step, sets the step number, with TRIPLET three steps to a beat. Running, CLEAR starts a
    metronome and TAP writes the time in real time (a pattern's key held: sustain).
  - **PATTERN PLAY**: the chosen pattern over and over; another begins with the next measure. Two keys of one block
    (1 ... 4 or 5 ... 8) together: a chain. PITCH MODE held and a key: the pattern in that key.
  - **TRACK WRITE**: BAR RESET, RUN, then for every measure choose a pattern (and a key with PITCH MODE held) and
    press WRITE/NEXT; D.C. before the last one. SEGNO marks a measure. BAR (FUNCTION) held and a number names a
    measure; FUNCTION held with DEL or INS takes one out or puts one in.
  - **TRACK PLAY**: from the first measure to the D.C. one and round again; D.S. goes on from the segno measure.
  - Two switches are held together on the instrument: here **a right click holds a switch down** until it is clicked
    again. The sixteen numbered windows at the bottom (the instrument has none) show the step that sounds.
  The lines move as the instrument's own sequencer moves them: a step's gate is high for three and a half of its six clock pulses, a slid
  step keeps it high into the next, where the pitch glides. With HOST the pattern follows the host's tempo and bar
  grid and runs while the host plays; with INT (and always in the standalone app) it runs from TEMPO. A key pressed
  while it runs moves the pattern (middle C: as written).
- **The ARP tab**: the arpeggiator of Wanderer and Corpuscular in front of the synth, with the Melody Atoms melody
  generators and a piano roll. With ON lit a held key is the tonic and the pattern plays from it. Added for this
  instrument: a note's strength decides its accent (the line in the strength lane is the accent velocity; accented
  notes are drawn in orange), a note can slide into the next one (its tail is drawn), **ACCENT** and **SLIDE** in
  the second row say how many notes of a generated melody get them (the strongest notes are accented, the smallest
  steps slide), and in the roll **A** and **S** switch accent and slide on the selected notes (Alt + click on a note
  switches its slide).

- **The PRESETS tab**: the memory. Down the left the banks (Factory 1 ... 16, then your own), the shown bank's
  presets in four columns; a click loads one, the wheel turns the pages. SAVE AS stores the panel's sound and the
  ARP tab's pattern under a name in the User bank, INIT puts the plain sound on the panel.

A preset holds the sound and the ARP tab's pattern that goes with it (every factory preset has one of its own, a
PSY ARP in C minor made by the tab's own generator); whether the arp is on stays as you have it. The sequencer's
patterns and tracks are kept with the project, so changing the sound leaves the line playing.

## A look made of pictures (skins)

The way is Wanderer's, made modular. The window is a list of parts (`src/ui/layout.*`): every knob, lever, button,
key, lamp, step, the LENGTH window and the display is a part with a name. A skin is a folder in
`Documents\Lyserginum\Skins` with a `skin.xml` and PNG files; it gives one still picture of the whole instrument and,
for any part by its name, a place, a size, pictures of its own, or hides it. So a skin can only redraw the built-in
arrangement or lay the instrument out entirely anew: the picture decides, and `skin.xml` puts the parts where the
picture has them.

1. **Export Skin** (the display's menu) writes the built-in look to `Skins\Template` (`Template 2`, ... when it
   exists): `panel.png` (the panel without its moving parts), `knob.png`, `knob_big.png`,
   `lever2.png` (a strip of two frames, the lower position first), `button_up/down.png`,
   `key_white_up/down.png`, `key_black_up/down.png`, `lamp_off/on.png`, `step_off/on/run.png`, a `skin.xml` with a
   line for every part, `guide.png` (the panel with every part's place and name marked) and `README.txt` (what to
   draw, written for whoever draws it: a person or a picture-making program).
2. Draw the pictures (a photograph-like view of the instrument straight from above in a darkened room, say) and put
   them in the folder under the same names. Any pixel size will do: places are in the panel's own units and a
   picture is stretched onto its place. A knob is drawn **pointing straight up**; the program turns it. Where the
   light on a knob must not turn with it, a strip of frames works instead (`frames="64"`).
3. To move, resize or hide a part, change its `<part>` line in `skin.xml`: `x`, `y` (the centre), `w`, `h`,
   `hidden="1"`; `image`, `up` / `down`, `off` / `on` / `run` give it pictures of its own.
4. **Skin** in the menu chooses the skin. While one is on, the window reads its folder again whenever a file in it
   changes: save a picture and see it.

`skin.xml` is described in full at the top of `src/ui/skin.h`.

## The circuit and its sources

Everything collected about the circuit is kept in `docs/sources`:

| Folder | What is there |
|---|---|
| `service_notes/` | the instrument's service notes of 1982 with the schematic (the 8-sheet scan and a 3-sheet one), board photos |
| `stinchcombe/` | Tim Stinchcombe's analysis of the filter: two pages with the circuit and its transfer function, his paper on ladder filters |
| `devilfish/` | Robin Whittle on the accent circuit and on slide and gate timing; the manual of his modification, for what it says of the stock instrument (none of the modification is in Lyserginum) |
| `ladyada_wiki/` | the x0xb0x wiki (from the web archive): oscillator, filter, envelopes, VCA, modifications |
| `open_projects/x0xb0x-master`, `x0xb0x.github.io-master` | x0xb0x, the open clone: board schematics, firmware, build notes, recordings of the instrument and of clones |
| `open_projects/x0xb0x-vcf-bench-main` | an open (CC0) model of the same board fitted to a circuit simulation: the source of the fitted constants here |
| `open_projects/303-master`, `jc303-main` | measurements of a real unit's filter; another open emulation, for comparison only |
| `anwander/`, `papers/` | the filter in F. Anwander's collection; a 2020 thesis on modelling the instrument, a dissertation and a paper on nonlinear ladder models |

How the model follows the circuit:

- **`src/engine/parts.h`** holds every part value under its schematic number (R62, C18, VR4 ...). Read from the
  service notes and checked against the open model and Stinchcombe's drawing. R110 / R111 are 22 k: the original
  print reads "2.2K" and the cleaned copy of the sheet "22K", and only 22 k fits the sheet's own figures (the
  5.2 ... 5.8 V at Q19's emitter, and a loop that rings at all). CUT OFF FREQ carries no value on the sheet: it is
  the parts list that gives it (50 k, taper A, the same part as ENV MOD).
- **`src/engine/calibration.h`** holds every number that is neither a part value nor a device figure, in two
  groups: `fit::` (what the schematic does not settle: the trimmers' settings, the operating point of the cutoff's
  converter, the pots' law, the loop amplifier's current; mostly from the CC0 model, each with its reason) and
  `line::` (the plugin's output level, how finely the model is stepped).
- The oscillator (`oscillator.h`): C33 discharged by the converter's current down to the 5.333 V reference and
  snapped back by the latch Q25 / Q27 to where that path can take it, the rail less one junction and a saturated
  transistor (11.25 V; the sheet prints the wave as 12 V down to 5.5 V); the buffer Q28 (a JFET on R105) bends it a
  little. The square is Q8's work, computed from its parts (C11 in its emitter, R35 with R34 + C10 at its base, R36
  in its collector): its top droops and its width drifts with the pitch, 54 % at the lowest C, 51 % at the next
  (the sheet draws about half at the A key), 37 % three octaves up, with no table behind it.
- The gate, the strike and the volume envelope (`control_path.cpp`), from their parts: C72 across Q36's base makes
  the gate rise about 5 ms late and fall over about 8 ms; Q38's one-shot (C54, R148; its emitter on the reservoir
  C55 behind R150) strikes C62 and, through D36 and R134, Q32, which empties C42; R123 fills it again and Q31
  passes into the VCA a current that falls as it fills. So the note starts 5 to 6 ms after its gate, holds level
  for about 0.1 s and dies in about 3.6 s.
- The filter is Vital's diode ladder filter (`src/vital/diode_filter.h`): four coupled one-pole stages, the first
  and the last saturating, the resonance's feedback through a tanh, a low cut that follows the cutoff and a 20 Hz
  high-pass in the loop. Its arithmetic is Vital's own, taken for one voice in double precision; it runs with the
  oscillator at about 96 kHz (192 kHz with Precision set to High). The instrument's control circuits give it its
  cutoff: the ladder current they compute, so many hertz to an ampere (`vitalfit::kHertzPerAmp`, set so that it
  rings at 500 Hz with CUT OFF at half and RESONANCE full, as the service notes trim the instrument). RESONANCE is a
  straight track from Vital's least feedback to `vitalfit::kResonanceTop`, under the point where the filter would
  sing by itself: it squeals, as the instrument does, but does not sing.
- The slow part (`control_path.*`): C62 struck through D37 and discharged through R138 and DECAY; the accent through
  ACCENT, D24, R46 and RESONANCE's second section with C13; CUT OFF, ENV MOD and the accent summed at Q10 / Q11, which
  turn them into the ladder's current (the filter's cutoff); the volume envelope as the VCA's control current; the
  slide's 100 k and 0.22 uF.
- CUT OFF is a taper A pot (Roland's parts list; the schematic prints nothing beside it), and the FREQ trimmer is
  found as the service notes set it (CUT OFF at half, RESONANCE full, ENV MOD least: the filter rings at 500 Hz),
  with the pot's law taken as 10 % of the track at half rotation. So the knob alone moves the filter from about
  280 Hz through 500 Hz at half to about 2.5 kHz at the top: an octave under the top of the Devil Fish, as its
  manual puts the instrument's typical maximum. The envelope takes it from there up to forty times higher. The knob
  sets a current (through R73 and the trimmer into Q10), so its law is the pot's; the envelope and the accent
  act on the voltage across R71, so theirs is exponential.
- The mixer (`voice.cpp`): VOLUME's wiper feeds it through R155, its gain is R153 over that path, and its output
  rests at about 4 V, so it can fall 4 V and rise nearly 8: an accented note at a high VOLUME is cut on one side
  first, as on the instrument.
- Not computed from parts: the exponential converter (the pitch is exact, 1 V per octave, no drift); the reset
  switch's own timing (only how long it holds the top, a device figure in `parts.h`, as are the JFET's and the
  transistors' figures); IC15, taken as an ideal transconductance amplifier (its input pair's tanh and its
  control current); the cutoff converter's operating point and the MEG's output follower (`fit::`).

## What is where

| Path | What is there |
|---|---|
| `src/engine/parts.h`, `calibration.h` | the part values; the fitted and the chosen numbers (`vitalfit::`: how the circuits meet Vital's filter) |
| `src/engine/circuit_math.h` | a diode behind a resistor, pots and tapers, fast exponentials and logarithms |
| `src/vital/diode_filter.h` | Vital's diode ladder filter (Matt Tytel, GPL v3), for one voice |
| `src/engine/control_path.*` | the gate, the envelopes, the accent, the cutoff control, the slide |
| `src/engine/oscillator.h` | sawtooth and the square made from it |
| `src/engine/voice.*` | the voice: oversampling, the VCA, the mixer and the output, and when nothing is computed |
| `src/engine/engine.*`, `settings.h` | the engine the plugin talks to: knob positions (glided), the four lines as events |
| `docs/sequencer_303.md` | what every switch of the instrument's sequencer does in every mode, from its owner's manual |
| `src/seq/memory303.*` | the instrument's memory: 64 patterns (pitches apart from time), 7 tracks, D.C. and segno |
| `src/seq/console303.*` | the switches: what each does in each mode, which lamps are lit, the display's line |
| `src/seq/link303.h` | what the panel asks of the sequencer and what the sequencer tells the lamps |
| `src/seq/pattern.h`, `player.*` | a pattern file's steps; keys or the sequencer's measures turned into gate, accent, slide and pitch |
| `src/arp/arp_generate.*` | GENERATE of the ARP tab without the window: used by the tab and by `LyserginumTest --arps` |
| `.github/workflows/release.yml`, `docs/INSTALL.txt`, `docs/RELEASE_NOTES.md` | the builds for Windows, macOS and Linux and the release made of them for a tag `v*` |
| `data/skins/` | skins that go into a release |
| `src/arp/`, `src/melody_atoms/`, `data/scales.json` | the ARP tab's sequencer, the strength of its notes, its accents and slides; the melody generators and their scales |
| `src/plugin/param_list.h` | **every parameter, once** |
| `src/plugin/parameters.*`, `plugin_processor.*` | the host's parameters; the processor |
| `src/plugin/presets.*` | the memory: banks and patterns, all read from `Documents\Lyserginum` (`Banks`, `Patterns`); the plugin carries none, without files it has only its Init sound (`param_list.h`). A preset also holds the ARP tab's pattern |
| `data/banks/NN_Factory.lyserginumbank`, `data/patterns/` | the sixteen factory banks (64 presets each, 1024) and 16 patterns; not built into the plugin: copy them to `Documents\Lyserginum\Banks` and `Patterns` |
| `tools/make_factory.py`, `tools/factory_more.txt` | writes the factory banks and patterns. The settings were chosen by measuring: `LyserginumTest --spread` plays every candidate setting with one line and takes, one after another, the one whose spectrum is farthest from all taken before. After it: `LyserginumTest --levels <bank>` (equal loudness) and `--arps <bank>` (an arpeggio for every preset) on each bank, by a path relative to the project. The sixteen patterns are written out step by step in the same file |
| `tools/crop_page.py` | cuts a region of a PDF page into close-up pictures: how the service notes' schematic was read part by part |
| `src/ui/layout.*` | **the list of parts**: every part's name, kind, place and what it does; the built-in arrangement |
| `src/ui/art.*` | the built-in look |
| `src/ui/skin.*` | the look made of pictures: reading a skin folder, writing the template with its guide |
| `src/ui/controls.*` | the parts as components: knobs, levers, buttons and keys, lamps, steps, the LENGTH window, the display |
| `src/ui/plugin_editor.*` | the window: tabs, the still picture, the timer, what the buttons do, the memory's menu |
| `src/ui/arp_page.*`, `arp_piano_roll.*`, `tab_look.h` | the ARP tab |
| `src/ui/preset_page.*` | the PRESETS tab |
| `fonts/LyserginumPanel.ttf`, `tools/FontMaker/` | the window's own lettering, a squared technical sans, and the program that draws it: the letters' axes (`Glyphs.cs`), the pen that turns an axis into an outline (`Pen.cs`), the TrueType writer. Build with `csc`, run `FontMaker.exe fonts`; `fonts/preview.png` is its specimen |
| `fonts/Afterglow.ttf` | the display's segment letters, a copy of `Code\Libraries\PluginDesign\Afterglow` |
| `tests/lyserginum_test.cpp`, `compare.cpp`, `held_note.cpp`, `window_load.cpp` | the test program `LyserginumTest`; the comparison with a recording of the real instrument's line, in figures and as pictures; the filter's resonant peak read from recordings of one held note; the load in real time with the window open |

## Data

`Documents\Lyserginum`: `Banks\*.lyserginumbank` (your presets; Save Preset As writes to `User.lyserginumbank`),
`Patterns\*.lyserginumpattern`, `Arps\*.lyserginumarp` and `Arps\MIDI`, `Skins\`, `settings.xml` (the chosen skin).

## Memory and processor

The window keeps the panel as one still picture and repaints only the control that changed, fifteen times a second
at most. The sound: while a note plays, the fast part (oscillator, filter, VCA) is stepped at about 96 kHz (192 kHz
with Precision set to High) and the slow part (envelopes, accent, cutoff control) at about 24 kHz, its outputs drawn
as straight lines between its steps; when the VCA has shut, the oscillator and filter are no longer computed (only
the oscillator's phase moves) and they wake as soon as a gate comes, before the VCA opens; once the envelopes have
run out nothing is computed at all.

`LyserginumTest --profile` measures it as a host would load it: a line of sixteenths at 140 with accents and slides, in
blocks of 128, in four settings (plain; full resonance and sweep; the same with the square; everything at the top),
then the whole plugin with every preset of the memory switched in turn while it plays. It prints the
average, the worst single block and how many passes the filter's solver took. As measured on the author's machine:
1.4 % of one core at plain settings, 1.5 to 3.9 % in the hard ones, 1.7 % over all 256 presets (the heaviest 3.1 %,
the worst single block 6.3 %), 0.7 % after a note while the envelope runs out, nothing in silence. With Precision
set to High the figures double.

`LyserginumTest --window` measures the same in real time with the window open (below). There the figures depend on the
machine's power plan: under Windows' Balanced plan the processor slows down between blocks, and the same work reads
5.6 to 9.2 % of a core with single blocks at 11 to 18 %; with the sound's thread kept awake (`--window 15 awake`)
it is 1.4 to 2.0 % with single blocks at 2 to 5 %. The window itself takes 0.5 to 1.9 % in the first case and under
0.3 % in the second, with a skin of pictures twice the window's size. A host's meter shows the first kind of figure
unless the host or the power plan keeps the processor at speed (in Cubase: Studio Setup, Audio System, Activate
Steinberg Audio Power Scheme).

What keeps it there without touching the model:
the exponentials and logarithms of the junctions come from tables with a short series (right to parts in 1e11), the
six tanh of a solver pass are computed two at a time, the solver starts from where the rungs were heading and stops
when its correction falls under two microvolts, and parts of the control path that are at rest are not recomputed.

## Building

`powershell -File build.ps1` (Windows, Visual Studio 2026) builds the VST3, the standalone app and `LyserginumTest` into
`build\`. JUCE 8 is taken from `Code\Libraries\JUCE` (two folders up), mapped to the drive V:; the project is mapped
to W: while it builds. `build.ps1 LyserginumTest` builds the test program only.

`LyserginumTest [folder]` runs the checks (tuning, the filter ringing at 500 Hz at CUT OFF half and not singing by
itself at full RESONANCE, the envelope's range, the climbing
accents, every note of a line striking both envelopes at any step rate, the slide's time, silence, the sequencer's
lines, the plugin, the window at three sizes, a skin written and read back); with a folder the window's snapshots
are written there. `--profile`: what a block costs. `--levels <bank>`: evens out the loudness of a bank file's
presets. `--describe <bank>`: for every preset, where its filter rests, how far a plain and an accented note carry
it, how loud it is. `--render <folder>`: the factory patterns as WAV files.

Against the real instrument: `--compare <wav> [png]` reads the line out of a recording (the three in
`docs/sources/open_projects/x0xb0x.github.io-master/assets/media/x0xb0x/303*.wav` are a real unit), plays the same
line on the model, looks for the knob positions that bring the two closest and, with a png named, draws both as
pictures, the recording above (time to the right, pitch upward, the resonance as a bright line); with the knobs
named after it (`square 10 10 5.5 9 5`) it plays at those, and `from=0 length=0.8` draws that stretch alone, finer.
`--picture <wav> <png>` draws one recording. `--held <wav> ...` reads the filter's response out of recordings of one
long note (the level of each harmonic against the oscillator's own): where the resonant peak stands and how far it
rises, beside what the model reaches with its peak at the same place.
`--skin-template <folder>`: the built-in look as a skin folder, as Export Skin writes it (with `guide.png`,
`README.txt` and `PROMPT.txt`, the requests for a picture-making assistant).

`--window [seconds]` is the load as a host has it: the plugin's window on the screen with the chosen skin, a thread
playing a line in real time, ten presets each played for that long (15 s), then the step sequencer; for each it
prints what the sound and what the window took of one core, and what the window drew. With `awake` after it the
sound's thread spins between blocks instead of sleeping, so that the processor is not let to slow down: the
difference between the two runs is the machine's, not the plugin's. `--quality` plays one line
with the fast part of the model stepped 8, 4, 2 times and once a sample and prints how far each is from the finest.
`--probe` prints raw measurements of the model: along CUT OFF the cutoff the filter is given and how it rings, the
envelope's sweep, the oscillator's levels and the square's width at five pitches, the volume envelope in time.

`--compare <recording.wav>` sets the model beside a recording of the real instrument: it reads the recording's line
(step length, pitches, rests, slides, accents), plays the same line, turns the knobs until the spectra are closest
and prints what is left, band by band. With `303acid.wav` (the real unit, 22 kHz, eight bits, in
`docs/sources/open_projects/x0xb0x.github.io-master/assets/media/x0xb0x`) the closest setting leaves 3.9 dB (root
mean square over third-octave bands and all notes). This is a count, not a listening test: the recording's knob
settings are not known, and no real unit has been measured for this model.
