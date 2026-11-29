// Lyserginum: every parameter, once. The host's parameters, the presets and the window's controls are made from this
// list; new ones go to the end of their group so saved projects keep reading.
//   LYSERGINUM_PARAM(Name, "id", minimum, maximum, default, kind, "Name shown", "choices|for|a|switch")
// kinds: kKnob (0 ... 1 of a rotation), kSwitch (positions), kNumber (a plain number).
// The parameters down to Waveform are the sound, the instrument's own panel, and are kept in presets; the rest
// belong to the project.

LYSERGINUM_PARAM (Tune,           "tune",        0.0,   1.0,   0.5,   kKnob,   "Tuning",          "")
LYSERGINUM_PARAM (Cutoff,         "cutoff",      0.0,   1.0,   0.5,   kKnob,   "Cut Off Freq",    "")
LYSERGINUM_PARAM (Resonance,      "resonance",   0.0,   1.0,   0.5,   kKnob,   "Resonance",       "")
LYSERGINUM_PARAM (EnvMod,         "envmod",      0.0,   1.0,   0.5,   kKnob,   "Env Mod",         "")
LYSERGINUM_PARAM (Decay,          "decay",       0.0,   1.0,   0.5,   kKnob,   "Decay",           "")
LYSERGINUM_PARAM (Accent,         "accent",      0.0,   1.0,   0.5,   kKnob,   "Accent",          "")
LYSERGINUM_PARAM (Volume,         "volume",      0.0,   1.0,   0.75,  kKnob,   "Volume",          "")
LYSERGINUM_PARAM (Wave,           "wave",        0.0,   1.0,   0.0,   kSwitch, "Waveform",        "Saw|Square")

LYSERGINUM_PARAM (Tempo,          "tempo",       40.0,  300.0, 145.0, kNumber, "Tempo",           "")
LYSERGINUM_PARAM (Run,            "run",         0.0,   1.0,   0.0,   kSwitch, "Run",             "Stop|Run")
LYSERGINUM_PARAM (Sync,           "sync",        0.0,   1.0,   0.0,   kSwitch, "Sync",            "Host|Int")
LYSERGINUM_PARAM (AccentVelocity, "accvel",      1.0,   127.0, 100.0, kNumber, "Accent Velocity", "")
