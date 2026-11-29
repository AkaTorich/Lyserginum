// Acidum: every parameter, once. The host's parameters, the presets and the window's controls are made from this
// list; new ones go to the end of their group so saved projects keep reading.
//   ACIDUM_PARAM(Name, "id", minimum, maximum, default, kind, "Name shown", "choices|for|a|switch")
// kinds: kKnob (0 ... 1 of a rotation), kSwitch (positions), kNumber (a plain number).
// The parameters down to Range are the sound and are kept in presets; the rest belong to the project.

ACIDUM_PARAM (Tune,           "tune",        0.0,   1.0,   0.5,   kKnob,   "Tuning",          "")
ACIDUM_PARAM (Cutoff,         "cutoff",      0.0,   1.0,   0.5,   kKnob,   "Cut Off Freq",    "")
ACIDUM_PARAM (Resonance,      "resonance",   0.0,   1.0,   0.5,   kKnob,   "Resonance",       "")
ACIDUM_PARAM (EnvMod,         "envmod",      0.0,   1.0,   0.5,   kKnob,   "Env Mod",         "")
ACIDUM_PARAM (Decay,          "decay",       0.0,   1.0,   0.5,   kKnob,   "Decay",           "")
ACIDUM_PARAM (Accent,         "accent",      0.0,   1.0,   0.5,   kKnob,   "Accent",          "")
ACIDUM_PARAM (Volume,         "volume",      0.0,   1.0,   0.75,  kKnob,   "Volume",          "")
ACIDUM_PARAM (Wave,           "wave",        0.0,   1.0,   0.0,   kSwitch, "Waveform",        "Saw|Square")
ACIDUM_PARAM (Overdrive,      "overdrive",   0.0,   1.0,   0.25,  kKnob,   "Overdrive",       "")
ACIDUM_PARAM (AccentDecay,    "accdecay",    0.0,   1.0,   0.0,   kKnob,   "Accent Decay",    "")
ACIDUM_PARAM (SoftAttack,     "softattack",  0.0,   1.0,   0.0,   kKnob,   "Soft Attack",     "")
ACIDUM_PARAM (AmpDecay,       "ampdecay",    0.0,   1.0,   0.5,   kKnob,   "Amp Decay",       "")
ACIDUM_PARAM (SlideTime,      "slidetime",   0.0,   1.0,   0.0,   kKnob,   "Slide Time",      "")
ACIDUM_PARAM (Tracking,       "tracking",    0.0,   1.0,   0.0,   kKnob,   "Filter Tracking", "")
ACIDUM_PARAM (FilterFm,       "filterfm",    0.0,   1.0,   0.0,   kKnob,   "Filter FM",       "")
ACIDUM_PARAM (SweepSpeed,     "sweepspeed",  0.0,   2.0,   1.0,   kSwitch, "Sweep Speed",     "Fast|Normal|Slow")
ACIDUM_PARAM (AccentSweep,    "accsweep",    0.0,   1.0,   1.0,   kSwitch, "Accent Sweep",    "Off|On")
ACIDUM_PARAM (HiResonance,    "hires",       0.0,   1.0,   0.0,   kSwitch, "Hi Resonance",    "Off|On")
ACIDUM_PARAM (Muffler,        "muffler",     0.0,   2.0,   0.0,   kSwitch, "Muffler",         "Off|Soft|Hard")
ACIDUM_PARAM (Range,          "range",       0.0,   1.0,   0.0,   kSwitch, "Range",           "Stock|Wide")

ACIDUM_PARAM (Tempo,          "tempo",       40.0,  300.0, 145.0, kNumber, "Tempo",           "")
ACIDUM_PARAM (Run,            "run",         0.0,   1.0,   0.0,   kSwitch, "Run",             "Stop|Run")
ACIDUM_PARAM (Sync,           "sync",        0.0,   1.0,   0.0,   kSwitch, "Sync",            "Host|Int")
ACIDUM_PARAM (AccentVelocity, "accvel",      1.0,   127.0, 100.0, kNumber, "Accent Velocity", "")
