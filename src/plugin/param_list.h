// Lyserginum: every parameter, once. The host's parameters, the presets and the window's controls are made from this
// list; new ones go to the end of their group so saved projects keep reading.
//   LYSERGINUM_PARAM(Name, "id", minimum, maximum, default, kind, "Name shown", "choices|for|a|switch")
// kinds: kKnob (0 ... 1 of a rotation), kSwitch (positions), kNumber (a plain number).
// The parameters down to Waveform are the sound, the instrument's own panel; the rest are the step sequencer's. A preset
// keeps all of them but RUN (storedInPreset, parameters.h), so a preset handed on plays the same.
// The knobs start (the Init preset) where the instrument is known by its sound: the filter low, RESONANCE nearly
// full, the envelope deep and quick, ACCENT well up. tools/make_factory.py has the same figures in PLAIN.

LYSERGINUM_PARAM (Tune,           "tune",        0.0,   1.0,   0.5,   kKnob,   "Tuning",          "")
LYSERGINUM_PARAM (Cutoff,         "cutoff",      0.0,   1.0,   0.45,  kKnob,   "Cut Off Freq",    "")
LYSERGINUM_PARAM (Resonance,      "resonance",   0.0,   1.0,   0.9,   kKnob,   "Resonance",       "")
LYSERGINUM_PARAM (EnvMod,         "envmod",      0.0,   1.0,   0.7,   kKnob,   "Env Mod",         "")
LYSERGINUM_PARAM (Decay,          "decay",       0.0,   1.0,   0.25,  kKnob,   "Decay",           "")
LYSERGINUM_PARAM (Accent,         "accent",      0.0,   1.0,   0.8,   kKnob,   "Accent",          "")
LYSERGINUM_PARAM (Volume,         "volume",      0.0,   1.0,   0.75,  kKnob,   "Volume",          "")
LYSERGINUM_PARAM (Wave,           "wave",        0.0,   1.0,   0.0,   kSwitch, "Waveform",        "Saw|Square")

LYSERGINUM_PARAM (Tempo,          "tempo",       40.0,  300.0, 145.0, kNumber, "Tempo",           "")
LYSERGINUM_PARAM (Run,            "run",         0.0,   1.0,   0.0,   kSwitch, "Run",             "Stop|Run")
LYSERGINUM_PARAM (Sync,           "sync",        0.0,   1.0,   0.0,   kSwitch, "Sync",            "Host|Int")
LYSERGINUM_PARAM (AccentVelocity, "accvel",      1.0,   127.0, 100.0, kNumber, "Accent Velocity", "")
LYSERGINUM_PARAM (SeqMode,        "seqmode",     0.0,   3.0,   2.0,   kSwitch, "Mode",            "Track Write|Track Play|Pattern Play|Pattern Write")
LYSERGINUM_PARAM (Track,          "track",       0.0,   6.0,   0.0,   kSwitch, "Track",           "1|2|3|4|5|6|7")
