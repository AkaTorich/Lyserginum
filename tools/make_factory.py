# Acidum: writes the factory bank (data/banks/01_Factory.acidumbank, 256 presets in eight categories of 32) and the
# factory patterns (data/patterns/*.acidumpattern). Run from the project folder:  python tools/make_factory.py
#
# Nothing here is scattered by a formula. Every category holds four sounds set by hand, as one sets them on the
# instrument, and seven deliberate turns of each: the name of a preset says what was turned (Dark and Bright are
# CUT OFF down and up, Short and Long are DECAY, Soft and Sharp are ENV MOD, Dry and Wet are RESONANCE, Mild and
# Hard are ACCENT). The first five categories use the instrument's own controls only: the additions stand where the
# stock circuit is. The last three are the same instrument with the additions in the manner of the Devil Fish.
# After a build, "AcidumTest --describe data/banks/01_Factory.acidumbank" prints where each preset's filter rests
# and how far its envelope carries it, and "AcidumTest --levels data/banks/01_Factory.acidumbank" evens out their
# loudness by rewriting the VOLUME values.
import os
from xml.sax.saxutils import quoteattr

KNOBS = ["tune", "cutoff", "resonance", "envmod", "decay", "accent", "volume", "overdrive", "accdecay", "softattack",
         "ampdecay", "slidetime", "tracking", "filterfm"]
SWITCHES = ["wave", "sweepspeed", "accsweep", "hires", "muffler", "range"]
PLAIN = {"tune": 0.5, "cutoff": 0.5, "resonance": 0.5, "envmod": 0.5, "decay": 0.5, "accent": 0.5, "volume": 0.75,
         "overdrive": 0.25, "accdecay": 0.0, "softattack": 0.0, "ampdecay": 0.5, "slidetime": 0.0, "tracking": 0.0,
         "filterfm": 0.0, "wave": 0, "sweepspeed": 1, "accsweep": 1, "hires": 0, "muffler": 0, "range": 0}
SAW, SQUARE = 0, 1

# What a word in a preset's name turns, and by how much (of the knob's whole rotation)
TURNS = {
    "Dark": {"cutoff": -0.12}, "Bright": {"cutoff": +0.15},
    "Short": {"decay": -0.2}, "Long": {"decay": +0.25},
    "Soft": {"envmod": -0.18}, "Sharp": {"envmod": +0.18},
    "Dry": {"resonance": -0.2}, "Wet": {"resonance": +0.12},
    "Mild": {"accent": -0.3}, "Hard": {"accent": +0.25},
    "Low": {"tune": -0.25}, "High": {"tune": +0.3},
    # the additions
    "Hot": {"overdrive": +0.15}, "Cool": {"overdrive": -0.1},
    "Smooth": {"slidetime": +0.25}, "Quick": {"slidetime": -0.2},
    "Slow": {"softattack": +0.25}, "Tight": {"ampdecay": -0.12}, "Held": {"ampdecay": +0.25},
    "Ring": {"accdecay": +0.3},
    "Deep": {"filterfm": +0.2}, "Shallow": {"filterfm": -0.15},
    "Close": {"tracking": +0.2}, "Loose": {"tracking": -0.2},
}


def sound(wave, cutoff, resonance, envmod, decay, accent, **more):
    s = {"wave": wave, "cutoff": cutoff, "resonance": resonance, "envmod": envmod, "decay": decay, "accent": accent}
    s.update(more)
    return s


# A category: its name, then four sounds, each with the seven turns that follow the plain one.
# A turn is one or two words of TURNS; "Square" or "Saw" as a turn changes the waveform.
CATEGORIES = [
    # the instrument as it was meant: bass lines, little resonance, a modest envelope
    ("Bass", [
        ("Round Bass", sound(SAW, 0.35, 0.25, 0.35, 0.35, 0.5),
         ["Dark", "Bright", "Short", "Long", "Soft", "Wet", "Square"]),
        ("Picked Bass", sound(SAW, 0.30, 0.35, 0.55, 0.10, 0.6),
         ["Dark", "Bright", "Long", "Sharp", "Dry", "Hard", "Square"]),
        ("Tube Bass", sound(SQUARE, 0.40, 0.20, 0.30, 0.40, 0.5),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Wet", "Low"]),
        ("Sub Bass", sound(SQUARE, 0.18, 0.10, 0.25, 0.50, 0.4),
         ["Bright", "Short", "Long", "Sharp", "Wet", "Hard", "Saw"]),
    ]),
    # the sawtooth line: RESONANCE well up, the envelope doing the talking
    ("Acid Saw", [
        ("Classic Acid", sound(SAW, 0.35, 0.80, 0.65, 0.35, 0.8),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Biting Acid", sound(SAW, 0.50, 0.90, 0.75, 0.20, 0.9),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
        ("Slow Acid", sound(SAW, 0.30, 0.85, 0.70, 0.70, 0.7),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Hard"]),
        ("Open Acid", sound(SAW, 0.70, 0.75, 0.45, 0.50, 0.7),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Wet"]),
    ]),
    # the square: hollow, rubbery, nasal
    ("Acid Square", [
        ("Rubber Acid", sound(SQUARE, 0.30, 0.80, 0.60, 0.30, 0.8),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Wet"]),
        ("Hollow Acid", sound(SQUARE, 0.45, 0.90, 0.50, 0.45, 0.7),
         ["Dark", "Bright", "Short", "Long", "Soft", "Sharp", "Dry"]),
        ("Nasal Acid", sound(SQUARE, 0.60, 0.95, 0.35, 0.60, 0.7),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Dry", "Hard"]),
        ("Barking Acid", sound(SQUARE, 0.25, 0.85, 0.85, 0.15, 0.9),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Mild"]),
    ]),
    # RESONANCE full, the filter low, the envelope quick: bubbles, chirps and the accent's own wow
    ("Squelch", [
        ("Bubble", sound(SQUARE, 0.15, 1.00, 0.70, 0.05, 0.8),
         ["Bright", "Long", "Soft", "Sharp", "Dry", "Hard", "Saw"]),
        ("Chirp", sound(SAW, 0.20, 1.00, 0.90, 0.00, 0.9),
         ["Dark", "Bright", "Long", "Soft", "Dry", "Mild", "Square"]),
        ("Wow", sound(SAW, 0.35, 1.00, 0.25, 0.30, 1.0),
         ["Dark", "Bright", "Short", "Long", "Sharp", "Mild", "Square"]),
        ("Drip", sound(SQUARE, 0.10, 1.00, 1.00, 0.15, 0.7),
         ["Bright", "Short", "Long", "Soft", "Dry", "Hard", "Saw"]),
    ]),
    # the filter high and RESONANCE full: the line that screams over a track
    ("Scream", [
        ("Scream", sound(SAW, 0.65, 1.00, 0.80, 0.60, 1.0),
         ["Dark", "Bright", "Short", "Long", "Soft", "Mild", "Square"]),
        ("Whistle", sound(SQUARE, 0.85, 1.00, 0.60, 0.80, 0.8),
         ["Dark", "Bright", "Short", "Soft", "Sharp", "Dry", "Saw"]),
        ("Lead", sound(SAW, 0.60, 0.90, 0.70, 0.50, 0.8, tune=0.85),
         ["Dark", "Bright", "Short", "Long", "Soft", "Wet", "Square"]),
        ("Siren", sound(SAW, 0.80, 1.00, 0.70, 1.00, 1.0),
         ["Dark", "Bright", "Short", "Soft", "Dry", "Mild", "Square"]),
    ]),
    # the additions: the oscillator pushed hard into the filter, the muffler after the amplifier
    ("Overdrive", [
        ("Crunch", sound(SAW, 0.40, 0.80, 0.65, 0.35, 0.8, overdrive=0.45),
         ["Dark", "Bright", "Short", "Long", "Hot", "Cool", "Square"]),
        ("Grind", sound(SQUARE, 0.35, 0.85, 0.70, 0.30, 0.9, overdrive=0.60),
         ["Dark", "Bright", "Short", "Long", "Hot", "Cool", "Saw"]),
        ("Fuzz", sound(SAW, 0.50, 0.90, 0.60, 0.45, 0.8, overdrive=0.55, muffler=1),
         ["Dark", "Bright", "Short", "Long", "Hot", "Dry", "Square"]),
        ("Burn", sound(SAW, 0.45, 1.00, 0.80, 0.50, 1.0, overdrive=0.80, muffler=2),
         ["Dark", "Bright", "Short", "Long", "Cool", "Dry", "Square"]),
    ]),
    # the additions: notes that glide, swell, stop short or hang on
    ("Glide and Hold", [
        ("Glide", sound(SAW, 0.40, 0.80, 0.60, 0.50, 0.7, slidetime=0.50),
         ["Dark", "Bright", "Long", "Smooth", "Quick", "Wet", "Square"]),
        ("Swell", sound(SAW, 0.35, 0.75, 0.55, 0.70, 0.6, softattack=0.50, ampdecay=0.80),
         ["Dark", "Bright", "Short", "Slow", "Held", "Wet", "Square"]),
        ("Stab", sound(SAW, 0.45, 0.85, 0.75, 0.15, 0.9, ampdecay=0.20),
         ["Dark", "Bright", "Long", "Tight", "Sharp", "Dry", "Square"]),
        ("Hold", sound(SQUARE, 0.40, 0.85, 0.55, 0.80, 0.8, accdecay=0.70, ampdecay=1.00),
         ["Dark", "Bright", "Short", "Ring", "Soft", "Dry", "Saw"]),
    ]),
    # the additions: twice the feedback (here the filter does sing), the output turned back onto the cutoff, the
    # filter following the notes, the wide range
    ("Wild", [
        ("Singing Filter", sound(SAW, 0.55, 0.85, 0.55, 0.60, 0.8, hires=1),
         ["Dark", "Bright", "Short", "Long", "Soft", "Dry", "Square"]),
        ("Talking Filter", sound(SAW, 0.45, 0.80, 0.60, 0.45, 0.8, filterfm=0.50),
         ["Dark", "Bright", "Short", "Long", "Deep", "Shallow", "Square"]),
        ("Tracking Filter", sound(SAW, 0.35, 0.90, 0.50, 0.40, 0.8, tracking=0.60),
         ["Dark", "Bright", "Short", "Long", "Close", "Loose", "Square"]),
        ("Wide Sweep", sound(SAW, 0.40, 0.85, 0.50, 0.45, 0.9, range=1, sweepspeed=2),
         ["Dark", "Bright", "Short", "Long", "Soft", "Wet", "Square"]),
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
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '<AcidumBank name="Factory">']
    for name, category, p in presets:
        lines.append("  <Preset name=%s category=%s>" % (quoteattr(name), quoteattr(category)))
        for key in KNOBS + SWITCHES:
            if abs(p[key] - PLAIN[key]) > 1e-6:
                lines.append('    <p id="%s" v="%s"/>' % (key, ("%.4f" % p[key]).rstrip("0").rstrip(".")))
        lines.append("  </Preset>")
    lines.append("</AcidumBank>")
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
        path = os.path.join(folder, "%02d_%s.acidumpattern" % (index + 1, name.replace(" ", "_")))
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    os.makedirs(os.path.join(here, "data", "banks"), exist_ok=True)
    presets = make_presets()
    write_bank(os.path.join(here, "data", "banks", "01_Factory.acidumbank"), presets)
    write_patterns(os.path.join(here, "data", "patterns"))
    print(len(presets), "presets,", len(PATTERNS), "patterns")
