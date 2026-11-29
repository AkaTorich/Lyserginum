# Lyserginum: writes the factory bank (data/banks/01_Factory.lyserginumbank, 256 presets in two groups of 128, Saw and
# Square) and the factory patterns (data/patterns/*.lyserginumpattern). Run from the project folder:
# python tools/make_factory.py
#
# Nothing here is scattered by a formula. Each group holds sixteen sounds set by hand, as one sets them on the
# instrument, and seven deliberate turns of each: the name of a preset says what was turned (Dark and Bright are
# CUT OFF down and up, Short and Long are DECAY, Soft and Sharp are ENV MOD, Dry and Wet are RESONANCE, Mild and
# Hard are ACCENT, Low and High are TUNING). Only the instrument's own panel is used, and only where it gives the
# sound it is known by: RESONANCE high and the envelope at work.
# After a build, "LyserginumTest --describe data/banks/01_Factory.lyserginumbank" prints where each preset's filter rests
# and how far its envelope carries it, and "LyserginumTest --levels data/banks/01_Factory.lyserginumbank" evens out their
# loudness by rewriting the VOLUME values.
import os
import random
from xml.sax.saxutils import quoteattr

KNOBS = ["tune", "cutoff", "resonance", "envmod", "decay", "accent", "volume"]
SWITCHES = ["wave"]
# The plugin's own starting values (src/plugin/param_list.h, the Init preset): a value equal to these is not written
PLAIN = {"tune": 0.5, "cutoff": 0.45, "resonance": 0.9, "envmod": 0.7, "decay": 0.25, "accent": 0.8, "volume": 0.75,
         "wave": 0}
SAW, SQUARE = 0, 1

# What a word in a preset's name turns, and by how much (of the knob's whole rotation). CUT OFF and ENV MOD are
# taper A pots: under half of the rotation they move little, so their turns are wide.
TURNS = {
    "Dark": {"cutoff": -0.2}, "Bright": {"cutoff": +0.2},
    "Short": {"decay": -0.2}, "Long": {"decay": +0.25},
    "Soft": {"envmod": -0.15}, "Sharp": {"envmod": +0.12},
    "Dry": {"resonance": -0.25}, "Wet": {"resonance": +0.12},
    "Mild": {"accent": -0.3}, "Hard": {"accent": +0.25},
    "Low": {"tune": -0.25}, "High": {"tune": +0.3},
}


def sound(wave, cutoff, resonance, envmod, decay, accent, **more):
    s = {"wave": wave, "cutoff": cutoff, "resonance": resonance, "envmod": envmod, "decay": decay, "accent": accent}
    s.update(more)
    return s


# A category: its name, then four sounds, each with the seven turns that follow the plain one.
# A turn is one or two words of TURNS; "Square" or "Saw" as a turn changes the waveform.
CATEGORIES = [
    # Only the sound the instrument is known by: RESONANCE high, the envelope carrying the filter's peak down
    # through each note, ACCENT well up. The two groups are the instrument's own WAVEFORM switch.
    # sound(wave, CUT OFF, RESONANCE, ENV MOD, DECAY, ACCENT)
    ("Saw", [
        ("Acid", sound(SAW, 0.45, 0.90, 0.70, 0.25, 0.80),             # the Init preset
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Tight Acid", sound(SAW, 0.45, 0.90, 0.72, 0.05, 0.80),
         ["Dark", "Bright", "Long", "Soft", "Sharp", "Dry", "Wet"]),
        ("Deep Acid", sound(SAW, 0.40, 0.95, 0.82, 0.30, 0.85),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Under Acid", sound(SAW, 0.20, 0.90, 0.70, 0.25, 0.80),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Open Acid", sound(SAW, 0.60, 0.85, 0.60, 0.35, 0.70),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Slow Acid", sound(SAW, 0.35, 0.90, 0.70, 0.65, 0.70),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Hard"]),
        ("Biting Acid", sound(SAW, 0.55, 0.95, 0.75, 0.15, 0.90),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Murky Acid", sound(SAW, 0.10, 0.95, 0.65, 0.35, 0.80),
         ["Bright", "Short", "Long", "Soft", "Sharp", "Dry", "Hard"]),
        ("Full Sweep", sound(SAW, 0.50, 1.00, 1.00, 0.20, 0.90),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Bubble", sound(SAW, 0.15, 1.00, 0.75, 0.05, 0.80),
         ["Bright", "Long", "Soft", "Sharp", "Dry", "Mild", "Hard"]),
        ("Chirp", sound(SAW, 0.20, 1.00, 0.90, 0.00, 0.90),
         ["Dark", "Bright", "Long", "Soft", "Dry", "Mild", "Hard"]),
        ("Wow", sound(SAW, 0.40, 1.00, 0.50, 0.30, 1.00),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Dry", "Mild"]),
        ("Roller", sound(SAW, 0.30, 0.75, 0.62, 0.15, 0.70),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Wet", "Hard"]),
        ("Talker", sound(SAW, 0.35, 1.00, 0.78, 0.40, 0.90),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Glassy Acid", sound(SAW, 0.68, 0.90, 0.65, 0.25, 0.80),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Drawn Acid", sound(SAW, 0.50, 0.95, 0.70, 0.90, 0.80),
         ["Dark", "Bright", "Short", "Soft", "Sharp", "Dry", "Mild"]),
    ]),
    ("Square", [
        ("Rubber", sound(SQUARE, 0.40, 0.90, 0.68, 0.30, 0.80),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Hollow", sound(SQUARE, 0.52, 0.95, 0.62, 0.40, 0.70),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Dry"]),
        ("Nasal", sound(SQUARE, 0.62, 1.00, 0.55, 0.55, 0.70),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Dry", "Hard"]),
        ("Bark", sound(SQUARE, 0.30, 0.95, 0.85, 0.10, 0.90),
         ["Dark", "Bright", "Long", "Soft", "Dry", "Mild", "Hard"]),
        ("Quack", sound(SQUARE, 0.45, 0.95, 0.72, 0.20, 0.80),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Dry"]),
        ("Kwa", sound(SQUARE, 0.30, 1.00, 0.80, 0.15, 0.85),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Frog", sound(SQUARE, 0.20, 0.90, 0.70, 0.30, 0.70),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Wet", "Hard"]),
        ("Wah", sound(SQUARE, 0.45, 0.95, 0.72, 0.45, 0.80),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Dry"]),
        ("Growl", sound(SQUARE, 0.10, 0.90, 0.88, 0.30, 0.90),
         ["Bright", "Short", "Long", "Soft", "Dry", "Mild", "Hard"]),
        ("Drip", sound(SQUARE, 0.10, 1.00, 1.00, 0.10, 0.70),
         ["Bright", "Short", "Long", "Soft", "Dry", "Mild", "Hard"]),
        ("Pulse Roller", sound(SQUARE, 0.45, 0.70, 0.68, 0.10, 0.80),
         ["Dark", "Bright", "Long", "Soft", "Sharp", "Wet", "Mild"]),
        ("Deep Roller", sound(SQUARE, 0.20, 0.75, 0.62, 0.25, 0.60),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Wet", "Hard"]),
        ("Yoi", sound(SQUARE, 0.25, 1.00, 0.82, 0.25, 1.00),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Reed", sound(SQUARE, 0.58, 0.85, 0.60, 0.25, 0.70),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Square Sweep", sound(SQUARE, 0.50, 1.00, 1.00, 0.25, 0.90),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Drone Acid", sound(SQUARE, 0.50, 0.95, 0.65, 0.85, 0.80),
         ["Dark", "Bright", "Short", "Soft", "Sharp", "Dry", "Mild"]),
    ]),
]


# The bank as it is written now: one bank without groups, every preset under its own name and set by hand
# (name, CUT OFF, RESONANCE, ENV MOD, DECAY, ACCENT). It replaces the list above.
# The 64 were not chosen by eye. "LyserginumTest --spread <bank> 64" played about a thousand settings of the panel
# with one line, kept each one's sound as a picture (third-octave bands against time) and took, one after another,
# the setting farthest from all taken before: no two here are nearer than 4.9 dB, which is how far a sawtooth is
# from a square at the same knobs. They stand in the order they were taken: the most unlike first.
# (name, wave, CUT OFF, RESONANCE, ENV MOD, DECAY); ACCENT is 0.8 for all.
SETTINGS = [
    ("Acid Line", SAW, .50, .90, .60, .25), ("High Wire", SAW, .80, 1.0, .60, 1.0),
    ("Muted Bass", SQUARE, .00, .20, .20, .00), ("Hollow Pipe", SQUARE, .70, 1.0, .20, .30),
    ("Slow Burn", SAW, .25, 1.0, .90, 1.0), ("Laser", SAW, .55, 1.0, .90, .00),
    ("Cellar", SAW, .00, 1.0, .20, .60), ("Drip", SQUARE, .00, .85, .90, .00),
    ("Siren", SQUARE, .55, 1.0, .90, .60), ("Deep Dive", SQUARE, .00, .85, .80, 1.0),
    ("Tick", SQUARE, .55, 1.0, .70, .00), ("Glass", SAW, .80, 1.0, .60, .00),
    ("Nasal", SAW, .62, 1.0, .20, .30), ("Whistle", SQUARE, .80, 1.0, .50, .60),
    ("Rubber", SQUARE, .25, 1.0, .50, .60), ("Zap", SAW, .25, 1.0, .90, .00),
    ("Robot", SQUARE, .55, .85, .90, .30), ("Picked Bass", SAW, .00, .20, .90, .00),
    ("Warm Bass", SAW, .00, .20, .80, 1.0), ("Sunrise", SAW, .70, 1.0, .50, 1.0),
    ("Bubble", SAW, .00, 1.0, .70, .00), ("Long Wave", SAW, .55, 1.0, .90, 1.0),
    ("Organ Pipe", SQUARE, .55, 1.0, .70, 1.0), ("Liquid", SAW, .25, 1.0, .80, .60),
    ("Pulse Dive", SQUARE, .00, 1.0, .90, .30), ("Clarinet", SQUARE, .55, 1.0, .20, .60),
    ("Warehouse", SAW, .55, 1.0, .80, .30), ("Neon", SAW, .62, 1.0, .70, 1.0),
    ("Mercury", SAW, .25, 1.0, .90, .30), ("Basement", SQUARE, .00, 1.0, .20, .00),
    ("Tunnel", SQUARE, .25, 1.0, .80, 1.0), ("Open Saw", SAW, .70, .20, .60, 1.0),
    ("Sub Line", SAW, .00, .20, .20, .60), ("Square Pluck", SQUARE, .62, .20, .70, .00),
    ("Dark Drone", SAW, .25, .85, .20, 1.0), ("Round Square", SQUARE, .00, .20, .70, 1.0),
    ("Blip", SQUARE, .45, 1.0, .90, .00), ("Slow Acid", SAW, .00, 1.0, .70, 1.0),
    ("Machine", SQUARE, .00, 1.0, .70, .30), ("Long Square", SQUARE, .45, 1.0, .90, 1.0),
    ("Strobe", SQUARE, .62, 1.0, .70, .00), ("Soft Square", SQUARE, .55, .20, .90, 1.0),
    ("High Square", SQUARE, .80, 1.0, .60, 1.0), ("After Hours", SAW, .45, 1.0, .60, 1.0),
    ("Bright Tick", SQUARE, .80, .85, .60, .00), ("Full Sweep", SAW, .55, 1.0, .90, .60),
    ("Chicago", SAW, .62, 1.0, .50, 1.0), ("Square Sweep", SQUARE, .45, 1.0, .90, .30),
    ("Wood", SQUARE, .00, .60, .70, .00), ("Midnight", SQUARE, .55, 1.0, .90, 1.0),
    ("Spark", SAW, .00, 1.0, .90, .00), ("Vox", SQUARE, .25, 1.0, .60, .60),
    ("Night Drive", SAW, .00, .85, .80, .30), ("Saw Pluck", SAW, .55, .20, .90, .00),
    ("Reed", SQUARE, .55, 1.0, .60, .60), ("Needle", SAW, .70, 1.0, .60, .00),
    ("Plain Saw", SAW, .55, .20, .20, .00), ("Pressure", SAW, .55, 1.0, .80, .60),
    ("Pulse Drive", SQUARE, .45, 1.0, .70, .00), ("Tight Acid", SAW, .55, .85, .70, .00),
    ("Deep Acid", SAW, .25, 1.0, .90, .60), ("Square Laser", SQUARE, .55, 1.0, .90, .00),
    ("Dark Square", SQUARE, .25, .85, .20, .00), ("Wide Square", SQUARE, .45, 1.0, .90, .60),
]

# Three more banks of 64: the same choosing carried on to 256 (wave, CUT OFF, RESONANCE, ENV MOD, DECAY, one line a
# preset, in the order taken). The farther down, the nearer to one taken before: from 4.8 dB at the first of these
# to 2.9 dB at the last.
MORE = """
square 0.62 1.00 0.70 1.00
square 0.62 1.00 0.50 0.00
saw 0.55 1.00 0.90 0.30
saw 0.55 1.00 0.70 0.60
saw 0.70 0.20 0.20 0.00
saw 0.80 1.00 0.50 1.00
saw 0.00 0.60 0.90 0.60
square 0.70 1.00 0.50 1.00
saw 0.00 0.85 0.90 1.00
square 0.00 0.20 0.90 0.00
square 0.00 0.60 0.80 0.60
square 0.00 1.00 0.20 1.00
square 0.25 0.85 0.90 0.00
saw 0.62 1.00 0.60 0.00
saw 0.80 1.00 0.20 0.00
square 0.25 0.85 0.90 0.30
saw 0.55 1.00 0.50 0.30
square 0.62 1.00 0.70 0.30
saw 0.00 1.00 0.90 0.30
saw 0.70 1.00 0.20 0.00
saw 0.45 1.00 0.50 0.00
saw 0.00 1.00 0.80 1.00
saw 0.55 0.60 0.90 1.00
saw 0.45 1.00 0.50 1.00
square 0.45 1.00 0.70 0.30
square 0.00 1.00 0.90 0.60
saw 0.00 0.85 0.50 0.00
square 0.55 1.00 0.70 0.30
square 0.55 0.85 0.50 0.00
saw 0.45 1.00 0.90 1.00
saw 0.55 0.60 0.90 0.00
square 0.80 1.00 0.60 0.30
saw 0.00 1.00 0.60 0.30
square 0.70 0.20 0.20 1.00
square 0.25 1.00 0.90 0.60
square 0.55 0.60 0.90 1.00
square 0.25 1.00 0.90 1.00
square 0.80 0.60 0.60 1.00
saw 0.45 1.00 0.70 1.00
saw 0.55 1.00 0.80 0.00
saw 0.45 1.00 0.90 0.00
saw 0.25 1.00 0.80 0.00
saw 0.70 1.00 0.60 0.60
square 0.25 1.00 0.70 0.60
saw 0.80 0.60 0.60 1.00
square 0.00 0.60 0.90 0.30
square 0.55 0.60 0.90 0.00
saw 0.45 1.00 0.90 0.30
square 0.70 0.60 0.50 1.00
square 0.45 0.20 0.20 0.00
saw 0.55 1.00 0.60 0.30
saw 0.00 0.85 0.70 0.60
square 0.45 0.20 0.90 0.00
square 0.62 1.00 0.20 1.00
square 0.80 1.00 0.20 0.00
square 0.25 0.60 0.70 0.00
square 0.62 0.85 0.70 0.60
square 0.25 1.00 0.60 0.30
square 0.55 0.85 0.70 0.60
square 0.55 0.20 0.50 1.00
saw 0.55 0.60 0.90 0.30
saw 0.00 0.20 0.60 1.00
square 0.55 1.00 0.80 0.00
square 0.25 1.00 0.70 0.00
saw 0.00 1.00 0.80 0.60
saw 0.45 0.20 0.80 0.00
square 0.55 0.60 0.70 0.30
saw 0.45 0.20 0.90 1.00
saw 0.62 0.60 0.70 1.00
saw 0.00 1.00 0.80 0.00
saw 0.25 0.60 0.90 0.30
saw 0.55 0.60 0.20 1.00
saw 0.62 1.00 0.70 0.00
saw 0.80 1.00 0.60 0.30
saw 0.55 1.00 0.70 1.00
square 0.62 1.00 0.60 0.30
square 0.45 1.00 0.20 0.00
saw 0.45 1.00 0.70 0.30
saw 0.25 1.00 0.70 0.00
square 0.45 1.00 0.70 0.60
square 0.70 0.60 0.60 0.00
saw 0.55 0.60 0.80 0.60
square 0.00 1.00 0.70 1.00
square 0.00 0.20 0.90 1.00
saw 0.00 0.85 0.50 1.00
square 0.00 0.85 0.60 0.60
square 0.55 1.00 0.80 0.30
square 0.45 1.00 0.80 0.00
saw 0.25 0.20 0.60 0.00
square 0.00 1.00 0.80 0.30
saw 0.80 0.60 0.60 0.30
saw 0.25 1.00 0.20 0.30
saw 0.45 1.00 0.80 0.00
square 0.45 1.00 0.20 0.60
saw 0.62 0.60 0.70 0.00
saw 0.62 0.60 0.20 1.00
square 0.62 1.00 0.60 0.60
square 0.25 0.60 0.90 0.60
saw 0.55 1.00 0.60 0.60
square 0.00 0.60 0.20 0.60
saw 0.25 0.85 0.60 0.00
saw 0.45 0.60 0.70 1.00
saw 0.00 1.00 0.60 0.60
saw 0.70 1.00 0.60 0.30
saw 0.62 1.00 0.60 0.30
saw 0.70 1.00 0.20 0.60
saw 0.80 0.60 0.20 0.00
square 0.00 1.00 0.60 0.00
square 0.55 0.60 0.60 1.00
square 0.70 1.00 0.60 0.00
square 0.45 1.00 0.60 1.00
saw 0.62 1.00 0.70 0.30
saw 0.25 0.60 0.80 0.00
saw 0.45 1.00 0.90 0.60
saw 0.80 1.00 0.20 0.60
saw 0.45 1.00 0.60 0.00
saw 0.45 1.00 0.70 0.00
square 0.45 0.60 0.60 1.00
saw 0.25 0.60 0.90 1.00
square 0.25 1.00 0.70 0.30
square 0.55 1.00 0.50 1.00
saw 0.55 0.20 0.50 1.00
saw 0.45 1.00 0.20 0.60
saw 0.25 0.60 0.90 0.60
saw 0.55 1.00 0.70 0.30
square 0.55 1.00 0.60 0.00
square 0.45 1.00 0.80 0.30
square 0.00 0.85 0.90 1.00
square 0.00 1.00 0.60 1.00
saw 0.55 1.00 0.50 0.60
square 0.62 1.00 0.60 0.00
square 0.00 1.00 0.80 0.00
saw 0.80 1.00 0.60 0.60
saw 0.00 1.00 0.60 0.00
saw 0.55 0.60 0.90 0.60
saw 0.00 0.60 0.70 0.00
saw 0.62 0.60 0.70 0.30
saw 0.00 0.60 0.70 0.30
square 0.70 1.00 0.60 0.30
square 0.00 0.20 0.20 1.00
saw 0.55 1.00 0.20 0.00
saw 0.80 0.60 0.50 1.00
square 0.45 1.00 0.80 1.00
square 0.00 1.00 0.70 0.00
square 0.80 1.00 0.60 0.60
square 0.55 0.20 0.50 0.00
saw 0.70 0.60 0.50 0.00
square 0.25 1.00 0.60 0.00
saw 0.62 1.00 0.60 0.60
square 0.25 1.00 0.50 0.30
square 0.45 1.00 0.70 1.00
saw 0.45 1.00 0.80 1.00
square 0.25 0.60 0.70 0.30
saw 0.55 1.00 0.60 0.00
square 0.25 1.00 0.80 0.00
saw 0.70 0.60 0.50 1.00
saw 0.25 1.00 0.80 1.00
square 0.00 0.60 0.90 0.60
saw 0.55 0.60 0.60 0.30
saw 0.25 0.60 0.70 0.60
saw 0.25 0.60 0.20 0.00
square 0.62 0.60 0.20 0.30
saw 0.55 0.60 0.70 0.60
square 0.55 1.00 0.60 0.30
square 0.80 1.00 0.50 0.30
square 0.55 0.60 0.80 1.00
square 0.55 0.60 0.70 0.00
saw 0.00 0.60 0.60 1.00
square 0.00 1.00 0.50 0.30
saw 0.55 0.20 0.70 0.60
square 0.00 1.00 0.70 0.60
square 0.00 1.00 0.60 0.30
saw 0.45 1.00 0.80 0.60
saw 0.45 1.00 0.60 0.60
square 0.80 0.20 0.60 0.60
saw 0.45 1.00 0.80 0.30
saw 0.00 1.00 0.70 0.30
square 0.25 0.85 0.80 0.30
square 0.70 0.85 0.20 0.00
square 0.00 0.85 0.50 1.00
square 0.00 0.20 0.80 0.30
saw 0.55 0.20 0.90 0.30
square 0.00 1.00 0.80 0.60
square 0.00 0.60 0.60 0.30
saw 0.00 0.60 0.90 0.00
saw 0.25 0.85 0.80 0.30
saw 0.55 0.60 0.20 0.00
square 0.45 1.00 0.80 0.60
square 0.25 0.60 0.60 0.60
saw 0.25 0.85 0.60 0.30
square 0.55 1.00 0.60 1.00
square 0.45 1.00 0.50 1.00
"""
MORE_NAMES = """
Voltage, Copper, Night Shift, Afterglow, Static, Horizon, Undertow, Hologram, Riptide, Flint, Marble, Echo Park,
Driftwood, Chrome, Vapor, Ember, Cobalt, Signal, Monsoon, Quartz, Tremor, Lantern, Velvet, Asphalt, Circuit, Halo,
Moth, Granite, Prism, Dynamo, Furnace, Tidal, Mirage, Bronze, Cascade, Orbit, Fever, Icicle, Shadow, Turbine,
Carbon, Lagoon, Thunder, Feather, Magnet, Lowrider, Sandstorm, Hush, Citrus, Pylon, Dusk, Comet, Amber, Gravel,
Sonar, Tangle, Blacktop, Nightfall, Harbor, Fuse, Radium, Outpost, Meadow, Kiln,
Overpass, Lumen, Rust, Cyclone, Morning Fog, Detour, Phosphor, Bedrock, Glider, Tin Roof, Moonroof, Switchback,
Gasoline, Paper Moon, Ricochet, Sawdust, Low Tide, Brass, Antenna, Borealis, Limelight, Cinder, Pendulum,
Wavelength, Sidewalk, Foghorn, Ironwork, Skylight, Backroom, Coil, Runway, Sediment, Tracer, Dial Tone, Nocturne,
Pipeline, Flare, Spindle, Undercut, Shortwave, Ballast, Daybreak, Crosswind, Rotor, Sublevel, Flicker, Rivet,
Catacomb, Solstice, Hydrant, Varnish, Longshore, Pinwheel, Motor City, Graphite, Blowtorch, Seawall, Tripwire, Vent,
Lodestone, Uptown, Paraffin, Keel, Zenith,
Third Rail, Night Bus, Smokestack, Aqueduct, Filament, Roundhouse, Black Ice, Cable Car, Dry Dock, Substation,
Night Market, Tollgate, Wind Tunnel, Loading Bay, Back Alley, Rooftop, Stairwell, Crane, Depot, Viaduct, Turnstile,
Freight, Signal Box, Canal, Lighthouse, Gantry, Boiler Room, Quarry, Sluice, Underpass, Breakwater, Switchyard,
Flywheel, Pump House, Scaffold, Silo, Trestle, Causeway, Furrow, Embankment, Junction, Outflow, Reservoir, Workshop,
Foundry, Shipyard, Terminal, Platform, Mainline, Spillway, Culvert, Bulkhead, Dockside, Mill Race, Tailrace,
Headlamp, Steam Pipe, Drawbridge, Night Train, Last Stop, Powerline, Greenhouse, Tower Block, Cold Storage
"""
NAME_FIRST = ["Silver", "Night", "Neon", "Iron", "Velvet", "Electric", "Hollow", "Crimson", "Frozen", "Golden",
              "Midnight", "Solar", "Lunar", "Rusty", "Liquid", "Broken", "Hidden", "Burning", "Silent", "Wild",
              "Distant", "Heavy", "Lucid", "Violet", "Copper", "Acid", "Deep", "Lost", "Rapid", "Cosmic", "Blue",
              "Mellow"]
NAME_SECOND = ["Harbor", "Circuit", "Tunnel", "Engine", "Mirror", "Signal", "Garden", "Spiral", "Voltage", "Canyon",
               "Furnace", "Station", "Shadow", "Current", "Reactor", "Bridge", "Lantern", "Machine", "Desert",
               "Vortex", "Temple", "Runner", "Planet", "Cable", "Motor", "Wave", "Tower", "River", "Factory", "Pulse",
               "Echo", "Dream"]


def all_rows():
    rows = list(SETTINGS)
    names = [n.strip() for n in MORE_NAMES.replace("\n", " ").split(",") if n.strip()]
    lines = [line.split() for line in MORE.strip().splitlines()]
    if len(names) != len(lines):
        raise SystemExit("%d names for %d settings" % (len(names), len(lines)))
    for name, (wave, cutoff, resonance, envmod, decay) in zip(names, lines):
        rows.append((name, SQUARE if wave == "square" else SAW, float(cutoff), float(resonance), float(envmod), float(decay)))

    # Presets 257 ... 1024: chosen the same way from a finer grid of the panel, going on from the 256 above
    # ("LyserginumTest --spread <candidates> 768 <the four banks>"). Its lines are kept in tools/factory_more.txt:
    # wave, CUT OFF, RESONANCE, ENV MOD, DECAY, then how far the setting is from the nearest one taken before it (dB).
    # Their names are pairs of words drawn by lot (always the same lot), none repeating a name above.
    taken = set(r[0] for r in rows)
    pairs = ["%s %s" % (a, b) for a in NAME_FIRST for b in NAME_SECOND]
    random.Random(303).shuffle(pairs)
    pairs = [p for p in pairs if p not in taken]
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "factory_more.txt"), encoding="ascii") as f:
        more = [line.split() for line in f if line.strip()]
    if len(pairs) < len(more):
        raise SystemExit("%d names for %d more settings" % (len(pairs), len(more)))
    for name, line in zip(pairs, more):
        wave, cutoff, resonance, envmod, decay = line[:5]
        rows.append((name, SQUARE if wave == "square" else SAW, float(cutoff), float(resonance), float(envmod), float(decay)))

    if len(set(r[0] for r in rows)) != len(rows):
        raise SystemExit("two presets share a name")
    return rows


# The banks: 64 presets each, without groups (a bank's own name is its only group)
def banks():
    rows = all_rows()
    out = []
    for at in range(0, len(rows), 64):
        presets = []
        for row in rows[at:at + 64]:
            full = dict(PLAIN)
            full.update(sound(row[1], *row[2:], 0.8))
            presets.append((row[0], "", full))
        out.append(("Factory %d" % (at // 64 + 1), presets))
    return out


def turned(base, word):
    p = dict(base)
    if word == "Square":
        p["wave"] = SQUARE
    elif word == "Saw":
        p["wave"] = SAW
    else:
        for knob, by in TURNS[word].items():
            p[knob] = round(min(1.0, max(0.0, p.get(knob, PLAIN[knob]) + by)), 3)
    return p


def make_presets():
    presets = []
    for category, sounds in CATEGORIES:
        for name, base, turns in sounds:
            full = dict(PLAIN)
            full.update(base)
            presets.append((name, category, full))
            for word in turns:
                p = turned(full, word)
                if p == full:
                    raise SystemExit("%s %s turns nothing" % (name, word))
                presets.append(("%s %s" % (name, word), category, p))
    names = [n for n, _, _ in presets]
    if len(set(names)) != len(names):
        raise SystemExit("two presets share a name")
    return presets


def write_bank(path, bank, presets):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '<LyserginumBank name=%s>' % quoteattr(bank)]
    for name, category, p in presets:
        lines.append("  <Preset name=%s%s>" % (quoteattr(name), " category=%s" % quoteattr(category) if category else ""))
        for key in KNOBS + SWITCHES:
            if abs(p[key] - PLAIN[key]) > 1e-6:
                lines.append('    <p id="%s" v="%s"/>' % (key, ("%.4f" % p[key]).rstrip("0").rstrip(".")))
        lines.append("  </Preset>")
    lines.append("</LyserginumBank>")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


# ---- patterns: sixteen lines written here by hand, copied from no record ----
# A step is a number of semitones above the root (0 ... 12), then any of: ^ an octave up, v an octave down,
# ! accent, ~ slide into the next step. "-" is a rest, "_" holds the note before it.
PATTERNS = [
    ("Root Roller",     "0 0 0^ 0   0 0! 0^~ 0   0 0 0^ 0   3! 0 0^~ 0"),
    ("Octave Bounce",   "0 0^! 0 0^   0 - 0^!~ 0   0 0^ 0! 0^~   0 7 0^! 0"),
    ("Phrygian Crawl",  "0 1! 0 0   3 1 0! 0^~   0 1 3! 1   0 0^ 1!~ 0"),
    ("Snake",           "0~ 1~ 4!~ 5   4~ 1 0! 0   7~ 8!~ 7 5   4!~ 1~ 0 0^"),
    ("Off Beat",        "- 0! - 0   - 0^! - 0   - 0! - 3   - 0^!~ 0 -"),
    ("Call and Answer", "0 0 0! -   7 7! 5 -   0 0 0! -   10! 8 7~ 5"),
    ("Sliding Fifth",   "0~ 7! 0 0   0~ 7 0! 0^   0~ 7! 0 0   5~ 8! 7 0"),
    ("Accent Run",      "0! 0 0 0!   0 0 0! 0   0 0! 0 0   0! 0^~ 0! 0"),
    ("Minor Climb",     "0 2 3! 5   7 5! 3 2   0 2 3 5!   7~ 10! 12 7"),
    ("Leading Tone",    "0 0^! 11~ 0^   8 7! 0 0   3 2! 0 0^   11!~ 0^ 8 7"),
    ("Tied Mantra",     "0 _ 0! 0   0^ _ 0 0!   0 _ 0!~ 5   4 _ 1! 0"),
    ("Twelve Steps",    "0 0^ 0!   0 3 0^!   0 0 5!   3~ 0^! 0"),
    ("Fourteen Steps",  "0 0 1! 0 0^ 0 4!~   0 0 1 0! 0^~ 5 4"),
    ("High Chirps",     "0^ - 0^! 0   - 0^ 7^!~ 0^   0 - 0^! 3^   - 0^ 0^!~ 0"),
    ("Low Thunder",     "0v 0v 0! 0v   0 0v 0v! 0   0v 0v 3! 0v   0 0v~ 0! 0v"),
    ("Eight Step Hook", "0 0^! 0 3~   5! 0 0^ 7!"),
]


def read_pattern(text):
    steps = []
    for word in text.split():
        if word == "-":
            steps.append({"gate": "rest", "note": 0, "octave": 0, "accent": 0, "slide": 0})
            continue
        if word == "_":
            held = dict(steps[-1])
            held["gate"] = "tie"
            held["accent"] = 0
            held["slide"] = 0
            steps.append(held)
            continue
        digits = "".join(c for c in word if c.isdigit())
        steps.append({"gate": "note", "note": int(digits), "octave": 1 if "^" in word else -1 if "v" in word else 0,
                      "accent": int("!" in word), "slide": int("~" in word)})
    return steps


def write_patterns(folder):
    os.makedirs(folder, exist_ok=True)
    for index, (name, text) in enumerate(PATTERNS):
        steps = read_pattern(text)
        length = len(steps)
        while len(steps) < 16:
            steps.append({"gate": "rest", "note": 0, "octave": 0, "accent": 0, "slide": 0})
        lines = ['<?xml version="1.0" encoding="UTF-8"?>', "<Pattern name=%s length=\"%d\">" % (quoteattr(name), length)]
        for s in steps:
            lines.append('  <s gate="%s" note="%d" octave="%d" accent="%d" slide="%d"/>'
                         % (s["gate"], s["note"], s["octave"], s["accent"], s["slide"]))
        lines.append("</Pattern>")
        path = os.path.join(folder, "%02d_%s.lyserginumpattern" % (index + 1, name.replace(" ", "_")))
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    os.makedirs(os.path.join(here, "data", "banks"), exist_ok=True)
    count = 0
    for index, (bank, presets) in enumerate(banks()):
        write_bank(os.path.join(here, "data", "banks", "%02d_Factory.lyserginumbank" % (index + 1)), bank, presets)
        count += len(presets)
    write_patterns(os.path.join(here, "data", "patterns"))
    print(count, "presets in", index + 1, "banks,", len(PATTERNS), "patterns")
