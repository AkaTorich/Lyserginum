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


def write_bank(path, presets):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '<LyserginumBank name="Factory">']
    for name, category, p in presets:
        lines.append("  <Preset name=%s category=%s>" % (quoteattr(name), quoteattr(category)))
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
    presets = make_presets()
    write_bank(os.path.join(here, "data", "banks", "01_Factory.lyserginumbank"), presets)
    write_patterns(os.path.join(here, "data", "patterns"))
    print(len(presets), "presets,", len(PATTERNS), "patterns")
