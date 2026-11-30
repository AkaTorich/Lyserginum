Lyserginum is a free bass line synthesizer: the control circuits of the 1982 silver box, modelled part by part
from its service notes, in front of Vital's diode ladder filter. VST3 and standalone for Windows, macOS (also AU)
and Linux. GPL v3.

## New in 0.1.2

- A preset now holds everything that makes the sound and what is played, so a bank or a preset file handed to someone
  plays the same: the sound, the step sequencer's settings (tempo, sync, accent velocity, mode, track), the ARP tab
  whole with its ON and LATCH, and the step sequencer's whole memory, its patterns and tracks. The factory presets
  carry no sequencer memory: trying them leaves the line you wrote playing.
- The ARP tab keeps its rows and lettering in proportion in windows of any shape.

## New in 0.1.1

- The PRESETS tab is the one the synths of the line share: the banks down the left, a click loads a place, a right
  click stores the panel's sound there or takes it out; new banks, banks and single presets as files, the panel
  stored as a new place, the plain sound, the factory sounds back.
- The sixteen factory banks are built into the plugin and written to the Documents folder by themselves.
- The ARP tab, the memory of presets and the reading of skins are now shared with Wanderer, Expanse and Polaris.
- A second skin, LyserginumClear, beside LyserginumClearV2.

## Downloads

One zip a system. Each holds the plugin, the factory banks, patterns and skins and `INSTALL.txt`:

- `Lyserginum-0.1.2-windows.zip`
- `Lyserginum-0.1.2-macos.zip` (universal: Intel and Apple silicon; not signed, see INSTALL.txt)
- `Lyserginum-0.1.2-linux.zip`

The factory banks are built into the plugin; copy the `Lyserginum` folder of the zip into your Documents folder for
the patterns and the skins.

## What is in it

**The sound**
- The oscillator (the sawtooth and the square made from it), the gate, the two envelopes, the accent with its
  capacitor that makes accents in a row climb, the slide, the cutoff's converter, the VCA and the output stage are
  computed from the schematic's part values.
- The filter is Vital's diode ladder (Matt Tytel, GPL v3), trimmed as the service notes trim the instrument: its
  peak at 500 Hz with CUT OFF at half. Full RESONANCE stays just under the point where the filter would sing by
  itself, so the peak follows the envelope and dies away.
- Only the instrument's own panel: WAVEFORM, TUNING, CUT OFF FREQ, RESONANCE, ENV MOD, DECAY, ACCENT, TEMPO, VOLUME.
  No controls of any modification.
- The fast part of the model runs at about 96 kHz (192 kHz with Precision High); nothing is computed in silence.

**The sequencer, switch for switch after the owner's manual of 1982**
- MODE (TRACK WRITE, TRACK PLAY, PATTERN PLAY, PATTERN WRITE) and TRACK / PATT. GROUP selectors.
- 64 patterns (4 groups x sections A, B x 8) and 7 tracks of 64 measures, kept with the project.
- PITCH MODE and TIME MODE entry, FUNCTION with STEP and the triplet sign, PATTERN CLEAR, accent and slide written
  with TAP held, the time tapped in real time against a metronome.
- Chains of patterns, the shift of a pattern into another key, D.C., the segno and D.S., BAR numbers, DEL and INS
  of a track's measures.
- A right click holds a switch down, for the switches the instrument wants held together.
- Follows the host's tempo and bar grid, or its own TEMPO.

**The ARP tab**
- The arpeggiator of Corpuscular in front of the synth, with the Melody Atoms generators (PSY ARP, ARP, ARP STYLED,
  BASS, PAD), a piano roll, accents and slides laid by the music, MIDI clip export by drag and drop.

**Presets**
- 1024 presets in sixteen banks of 64, each under its own name. They were not chosen by eye: a thousand settings of
  the panel were played with one line, their spectra compared, and the ones farthest from one another taken.
- Every preset holds the sound and an arpeggio of its own (PSY ARP, C minor, four bars).
- Presets are plain XML files in `Documents/Lyserginum/Banks`.

**The look**
- A built-in look after the instrument, its own lettering, three window sizes.
- Skins made of pictures: every part of the panel has a name and can be moved, resized, redrawn or hidden in
  `skin.xml`. Export Skin writes a template with a guide of every part's place.

## Known limits

- The macOS and Linux builds were compiled by the build server and have not been run by hand.
- No MIDI program change, no MPE; one voice, as the instrument.
