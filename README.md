# Lyserginum

Lyserginum is a monophonic bass line synthesizer after the classic silver bass line box of 1982: a VST3 plugin, an
Audio Unit (macOS) and a standalone app, free for everyone. It has what the instrument had and nothing more: the
sawtooth and the square, the filter with CUT OFF, RESONANCE, ENV MOD and DECAY, the accent, the slide, the step
sequencer. The oscillator and the circuits that drive the filter and the VCA (the gate, the two envelope generators,
the accent circuit with the capacitor that keeps charge between accents, the cutoff control, the slide) are modelled
from the instrument's schematic, with the part values under the numbers the schematic gives them. The filter is
Vital's diode ladder filter (by Matt Tytel), taken for one voice and nothing else of Vital. The name, the mark and the
front panel are Lyserginum's own.

Written on JUCE 8. The ARP tab (its sequencer, piano roll and the Melody Atoms generators) comes from Wanderer and
Corpuscular, and the filter from Vital; all are GPL v3, so Lyserginum is free software under the GNU GPL v3 as well:
whoever is given the plugin may ask for its source. The ARP tab, the memory of presets with its PRESETS tab and the
look made of pictures are shared by the synths of the line (Lyserginum, Wanderer, Expanse, Polaris).

Version 0.1.2. Author: AkaTorich, 2026.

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
(mode, group, section and pattern, the step number, or the track and its measure), and a control's value while it is
moved. A click on it opens the memory's menu: the presets (1024 in sixteen banks of 64, and your own), Save Preset As,
the patterns, Save Pattern As, the skin, Export Skin, the accent velocity, and Precision: how finely the model is
stepped (Normal about 96 kHz for the fast part, High about 192 kHz: the same circuit either way, High costs twice the
work and is kept with the project). The arrows beside the display step through presets (upper pair) and patterns
(lower pair). A knob: drag up and down (Shift for fine), wheel, double click for its rest position.

## Playing it

- **Keys** (RUN off): notes from the host or a keyboard. A note pressed while another is held does not strike again:
  it slides. A note struck at or above the accent velocity (100 unless changed in the menu) is accented. The A of
  110 Hz is MIDI note 45.
- **The sequencer** (RUN/STOP lit) is the instrument's own, switch for switch, after its owner's manual of 1982. Its
  memory is the instrument's: 64 patterns (4 groups x sections A, B x 8) and 7 tracks of 64 measures, kept with the
  project.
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

  The lines move as the instrument's own sequencer moves them: a step's gate is high for three and a half of its six
  clock pulses, a slid step keeps it high into the next, where the pitch glides. With HOST the pattern follows the
  host's tempo and bar grid and runs while the host plays; with INT (and always in the standalone app) it runs from
  TEMPO. A key pressed while it runs moves the pattern (middle C: as written).
- **The ARP tab:** an arpeggiator in front of the synth, with the Melody Atoms melody generators and a piano roll.
  With ON lit a held key is the tonic and the pattern plays from it. For this instrument it has accents and slides: a
  note's strength decides its accent (the line in the strength lane is the accent velocity; accented notes are drawn
  in orange), a note can slide into the next one (its tail is drawn), **ACCENT** and **SLIDE** in the second row say
  how many notes of a generated melody get them (the strongest notes are accented, the smallest steps slide), and in
  the roll **A** and **S** switch accent and slide on the selected notes (Alt + click on a note switches its slide).
  Patterns are saved and loaded as files; a pattern can be dragged out to the DAW as a MIDI clip or dropped in from it.
- **The PRESETS tab:** the memory. Down the left the banks (Factory 1 ... 16, then your own); a click loads a place,
  a right click stores the panel's sound there or takes the place out. Under them: a new bank, banks and single
  presets as files, the panel stored as a new place, the plain sound, the factory sounds back. Its messages show at
  the right end of the tab strip.

A preset holds what makes the sound and what is played, so a bank or a preset file handed to someone plays the same:
the sound, the step sequencer's settings (tempo, sync, accent velocity, mode, track - not RUN, which you press), the
ARP tab whole with its ON and LATCH, and the step sequencer's whole memory, its patterns and tracks. Every factory
preset has an ARP pattern of its own (a PSY ARP in C minor made by the tab's own generator) and no sequencer memory,
so trying the factory sounds leaves the line you wrote playing.

## A look made of pictures (skins)

The window is a list of parts: every knob, lever, button, key, lamp, step, the LENGTH window and the display is a part
with a name. A skin is a folder of pictures with a description of the parts: one still picture of the whole
instrument and, for any part by its name, a place, a size, pictures of its own, or none at all. So a skin can only
redraw the built-in arrangement or lay the instrument out entirely anew. **Export Skin** in the display's menu writes
the built-in look as such a folder to start from (every picture, a guide picture with every part's place and name, a
note on what to draw and the requests for a picture-making assistant). Draw the pictures in any program, choose the
skin in the menu's **Skin**; while it is on, the window reads its folder again whenever a picture in it changes.

## How it is modelled

- The oscillator: the capacitor discharged by the converter's current down to the reference and snapped back by the
  latch to where that path can take it; the buffer bends it a little. The square is the transistor stage's work,
  computed from its parts: its top droops and its width drifts with the pitch, with no table behind it.
- The gate, the strike and the volume envelope, from their parts: the gate rises about 5 ms late and falls over about
  8 ms; the one-shot strikes the envelope capacitors; the note starts 5 to 6 ms after its gate, holds level for about
  0.1 s and dies in about 3.6 s.
- The filter is Vital's diode ladder filter: four coupled one-pole stages, the first and the last saturating, the
  resonance's feedback through a tanh. The instrument's control circuits give it its cutoff, set so that it rings at
  500 Hz with CUT OFF at half and RESONANCE full, as the service notes trim the instrument. RESONANCE stops under the
  point where the filter would sing by itself: it squeals, as the instrument does, but does not sing.
- The slow part: the filter envelope struck and discharged through DECAY; the accent through ACCENT, its diode and
  RESONANCE's second section with its capacitor; CUT OFF, ENV MOD and the accent summed at the transistor pair that
  turns them into the ladder's current; the slide's 100 k and 0.22 uF.
- The mixer: VOLUME feeds it, and its output rests at about 4 V, so it can fall 4 V and rise nearly 8: an accented
  note at a high VOLUME is cut on one side first, as on the instrument.

While a note plays, the fast part (oscillator, filter, VCA) is stepped at about 96 kHz and the slow part at about
24 kHz; when the VCA has shut, the oscillator and the filter are no longer computed, and once the envelopes have run
out nothing is computed at all. The window repaints only the control that changed.

## Installation

The release holds the plugin for Windows, macOS and Linux, the standalone app, the sixteen factory patterns and two
skins (LyserginumClear, LyserginumClearV2).

1. Put the VST3 plugin into the system's VST3 folder; on macOS also the Audio Unit into the Audio Unit folder (the build
   is not signed: open it the first time with a right click and Open, or allow it in the system's security settings).
   The standalone app runs from anywhere.
2. Rescan the plugins in the DAW and load Lyserginum as an instrument.
3. The factory banks are built into the plugin: at its first start Lyserginum writes them, as bank files, into a
   Lyserginum folder in your Documents. Copy the release's Lyserginum folder there as well, for the factory patterns
   and the skins. Your banks, patterns, saved arps and skins are kept in that folder; Save Preset As stores into the
   User bank.
