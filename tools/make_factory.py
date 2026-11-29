# Acidum: writes the factory bank (data/banks/01_Factory.acidumbank, 256 presets in eight categories of 32) and the
# factory patterns (data/patterns/*.acidumpattern). Run from the project folder:  python tools/make_factory.py
# A category is a region of the panel: for every knob a range, for every switch the positions allowed. The presets
# of a category are spread through its region (a Halton sequence), and a preset too close to one already taken is
# thrown away, so no two sound alike. After a build, "AcidumTest --levels data/banks/01_Factory.acidumbank" evens out
# their loudness by rewriting the VOLUME values.
import math
import os
from xml.sax.saxutils import quoteattr

KNOBS = ["tune", "cutoff", "resonance", "envmod", "decay", "accent", "volume", "overdrive", "accdecay", "softattack",
         "ampdecay", "slidetime", "tracking", "filterfm"]
SWITCHES = ["wave", "sweepspeed", "accsweep", "hires", "muffler", "range"]
PLAIN = {"tune": 0.5, "cutoff": 0.5, "resonance": 0.5, "envmod": 0.5, "decay": 0.5, "accent": 0.5, "volume": 0.75,
         "overdrive": 0.25, "accdecay": 0.0, "softattack": 0.0, "ampdecay": 0.5, "slidetime": 0.0, "tracking": 0.0,
         "filterfm": 0.0, "wave": 0, "sweepspeed": 1, "accsweep": 1, "hires": 0, "muffler": 0, "range": 0}
PRIMES = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71]
MIN_DISTANCE = 0.22

# name, the words its presets are named from (8 x 4 = 32), knob ranges, switch choices
CATEGORIES = [
    ("Classic Acid",
     ["Silver", "Warehouse", "Basement", "Midnight", "Strobe", "Vinyl", "Smoke", "Concrete"], ["Line", "Bite", "Wire", "Pulse"],
     {"cutoff": (0.22, 0.72), "resonance": (0.45, 0.92), "envmod": (0.25, 0.9), "decay": (0.1, 0.8), "accent": (0.3, 0.95)},
     {"wave": [0, 0, 1]}),
    ("Squelch",
     ["Rubber", "Wet", "Elastic", "Sticky", "Liquid", "Gummy", "Slick", "Bubble"], ["Squelch", "Chirp", "Quack", "Zap"],
     {"cutoff": (0.12, 0.5), "resonance": (0.8, 1.0), "envmod": (0.6, 1.0), "decay": (0.0, 0.42), "accent": (0.55, 1.0),
      "accdecay": (0.0, 0.3)},
     {"wave": [0, 1], "sweepspeed": [1, 1, 2]}),
    ("Rolling Bass",
     ["Forest", "Night", "Tunnel", "Engine", "Granite", "Tribal", "Iron", "Desert"], ["Roller", "Gallop", "Thump", "Drive"],
     {"cutoff": (0.18, 0.5), "resonance": (0.05, 0.5), "envmod": (0.3, 0.8), "decay": (0.0, 0.3), "accent": (0.1, 0.6),
      "ampdecay": (0.16, 0.36), "overdrive": (0.25, 0.45), "tune": (0.2, 0.5)},
     {"wave": [0, 0, 1], "muffler": [0, 0, 1]}),
    ("Deep & Sub",
     ["Abyss", "Cellar", "Velvet", "Hollow", "Dark", "Low", "Heavy", "Buried"], ["Sub", "Drone", "Tube", "Floor"],
     {"cutoff": (0.05, 0.36), "resonance": (0.0, 0.55), "envmod": (0.05, 0.5), "decay": (0.3, 1.0), "accent": (0.1, 0.6),
      "tracking": (0.0, 0.5), "tune": (0.15, 0.45), "ampdecay": (0.3, 0.6)},
     {"wave": [1, 1, 0]}),
    ("Overdrive",
     ["Rusty", "Burnt", "Scorched", "Diesel", "Gravel", "Feral", "Molten", "Savage"], ["Grind", "Growl", "Saw", "Crunch"],
     {"cutoff": (0.2, 0.75), "resonance": (0.3, 0.9), "envmod": (0.3, 0.9), "decay": (0.1, 0.7), "accent": (0.3, 0.9),
      "overdrive": (0.5, 1.0), "accdecay": (0.0, 0.4)},
     {"wave": [0, 1], "muffler": [0, 1, 2]}),
    ("Screamers",
     ["Howling", "Shrill", "Piercing", "Wailing", "Laser", "Banshee", "Neon", "Razor"], ["Scream", "Whistle", "Siren", "Cry"],
     {"cutoff": (0.3, 0.9), "resonance": (0.7, 1.0), "envmod": (0.4, 1.0), "decay": (0.2, 0.9), "accent": (0.6, 1.0),
      "accdecay": (0.1, 0.7), "overdrive": (0.1, 0.5)},
     {"wave": [0, 1], "hires": [1], "range": [0, 1], "sweepspeed": [0, 1, 2]}),
    ("FM & Chaos",
     ["Glitch", "Broken", "Alien", "Static", "Mutant", "Fractal", "Toxic", "Scrambled"], ["Talk", "Noise", "Signal", "Swarm"],
     {"cutoff": (0.15, 0.8), "resonance": (0.3, 1.0), "envmod": (0.2, 0.9), "decay": (0.1, 0.9), "accent": (0.3, 1.0),
      "filterfm": (0.3, 1.0), "tracking": (0.0, 0.8), "overdrive": (0.2, 0.75)},
     {"wave": [0, 1], "range": [0, 1], "muffler": [0, 1, 2], "hires": [0, 0, 1]}),
    ("Soft & Long",
     ["Misty", "Drifting", "Glass", "Slow", "Pale", "Floating", "Silk", "Distant"], ["Glide", "Swell", "Voice", "Tide"],
     {"cutoff": (0.2, 0.7), "resonance": (0.2, 0.85), "envmod": (0.1, 0.7), "decay": (0.5, 1.0), "accent": (0.2, 0.8),
      "softattack": (0.3, 1.0), "ampdecay": (0.5, 1.0), "slidetime": (0.2, 1.0), "accdecay": (0.3, 1.0)},
     {"wave": [0, 1], "sweepspeed": [1, 2], "range": [0, 1]}),
]


def halton(index, base):
    f, r = 1.0, 0.0
    while index > 0:
        f /= base
        r += f * (index % base)
        index //= base
    return r


def distance(a, b):
    total = 0.0
    for k in KNOBS:
        if k != "volume":
            total += (a[k] - b[k]) ** 2
    for s in SWITCHES:
        total += 0.25 if a[s] != b[s] else 0.0
    return math.sqrt(total)


def loudness_guess(p):
    # a rough first setting of VOLUME; AcidumTest --levels sets it properly afterwards
    v = 0.75
    if p["overdrive"] > 0.5:
        v -= 0.12
    if p["hires"]:
        v -= 0.05
    if p["cutoff"] < 0.2:
        v += 0.1
    return min(max(v, 0.4), 0.95)


def make_presets():
    presets = []
    seed = 1
    for name, first, second, ranges, switches in CATEGORIES:
        taken = []
        names = [a + " " + b for b in second for a in first]
        while len(taken) < 32:
            seed += 1
            p = dict(PLAIN)
            for d, knob in enumerate(KNOBS):
                if knob in ranges:
                    lo, hi = ranges[knob]
                    p[knob] = round(lo + (hi - lo) * halton(seed, PRIMES[d]), 3)
            for d, switch in enumerate(SWITCHES):
                if switch in switches:
                    choices = switches[switch]
                    p[switch] = choices[int(halton(seed, PRIMES[len(KNOBS) + d]) * len(choices)) % len(choices)]
            p["volume"] = round(loudness_guess(p), 3)
            if all(distance(p, q) >= MIN_DISTANCE for q in taken):
                taken.append(p)
        for p, preset_name in zip(taken, names):
            presets.append((preset_name, name, p))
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


# ---- patterns: sixteen lines of the kind the instrument is played with, written here, copied from no record ----

# scale degrees in semitones above C (0 ... 12), the notes a line may use
SCALES = {
    "minor": [0, 2, 3, 5, 7, 8, 10, 12],
    "phrygian": [0, 1, 3, 5, 7, 8, 10, 12],
    "pentatonic": [0, 3, 5, 7, 10, 12],
    "harmonic": [0, 2, 3, 5, 7, 8, 11, 12],
}
PATTERNS = [
    ("Roller 16ths", "minor", 16, 0.0, 0.2, 0.15, 0.1),
    ("Offbeat Root", "minor", 16, 0.45, 0.25, 0.1, 0.0),
    ("Octave Jumper", "pentatonic", 16, 0.1, 0.3, 0.2, 0.5),
    ("Phrygian Crawl", "phrygian", 16, 0.15, 0.25, 0.4, 0.15),
    ("Squelch Talk", "minor", 16, 0.2, 0.45, 0.35, 0.25),
    ("Slide Snake", "harmonic", 16, 0.1, 0.2, 0.6, 0.2),
    ("Accent Ladder", "pentatonic", 16, 0.05, 0.6, 0.15, 0.3),
    ("Sparse Signal", "minor", 16, 0.5, 0.35, 0.25, 0.3),
    ("Triplet Feel 12", "minor", 12, 0.1, 0.3, 0.25, 0.2),
    ("Seven Step", "phrygian", 14, 0.15, 0.3, 0.3, 0.3),
    ("Low Gallop", "minor", 16, 0.25, 0.2, 0.1, 0.0),
    ("High Chirps", "pentatonic", 16, 0.3, 0.4, 0.3, 0.7),
    ("Tied Notes", "harmonic", 16, 0.2, 0.25, 0.2, 0.2),
    ("Rising Line", "minor", 16, 0.1, 0.35, 0.45, 0.35),
    ("Falling Line", "phrygian", 16, 0.1, 0.35, 0.45, 0.35),
    ("Eight Bar Hook", "pentatonic", 8, 0.0, 0.4, 0.3, 0.3),
]


def make_pattern(index, scale_name, length, rests, accents, slides, octaves):
    scale = SCALES[scale_name]
    steps = []
    for i in range(16):
        r = [halton(index * 97 + i + 11, b) for b in (2, 3, 5, 7, 11)]
        rest = r[0] < rests and i % 4 != 0
        tie = (not rest) and index == 12 and i % 4 == 1
        # the line leans on the root on the strong steps and wanders between them
        if i % 4 == 0 and r[1] < 0.6:
            note = 0
        elif index == 13:
            note = scale[min(len(scale) - 1, (i * len(scale)) // 16)]
        elif index == 14:
            note = scale[max(0, len(scale) - 1 - (i * len(scale)) // 16)]
        else:
            note = scale[int(r[1] * len(scale)) % len(scale)]
        octave = 0
        if r[4] < octaves:
            octave = 1 if r[3] < 0.6 else -1
        steps.append({
            "gate": "rest" if rest else ("tie" if tie else "note"),
            "note": note,
            "octave": octave,
            "accent": 0 if rest else int(r[2] < accents),
            "slide": 0 if rest else int(r[3] < slides),
        })
    return steps


def write_patterns(folder):
    os.makedirs(folder, exist_ok=True)
    for index, (name, scale, length, rests, accents, slides, octaves) in enumerate(PATTERNS):
        lines = ['<?xml version="1.0" encoding="UTF-8"?>', "<Pattern name=%s length=\"%d\">" % (quoteattr(name), length)]
        for s in make_pattern(index, scale, length, rests, accents, slides, octaves):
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
