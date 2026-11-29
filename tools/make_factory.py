# Acidum: writes the factory bank (data/banks/01_Factory.acidumbank, 256 presets in eight categories of 32) and the
# factory patterns (data/patterns/*.acidumpattern). Run from the project folder:  python tools/make_factory.py
# The bank is Goa and the psychedelic trance of the 2000s: resonant acid lines, long slides, lines pushed through
# overdrive, screaming filters, low rolling lines for the morning, and the filter made to chatter.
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
    # the resonant sawtooth line the style stands on: the filter well up, the envelope deep, accents strong
    ("Goa Acid",
     ["Astral", "Lunar", "Solar", "Cosmic", "Shanti", "Sacred", "Mystic", "Orbital"], ["Acid", "Line", "Spiral", "Pulse"],
     {"cutoff": (0.3, 0.75), "resonance": (0.75, 1.0), "envmod": (0.55, 1.0), "decay": (0.15, 0.6), "accent": (0.65, 1.0)},
     {"wave": [0]}),
    # the square, hollow and nasal, with the resonance full and a short envelope: the squelch
    ("Twilight Squelch",
     ["Twilight", "Jungle", "Monsoon", "Bamboo", "Lotus", "Temple", "Mango", "Cobra"], ["Squelch", "Chirp", "Quack", "Zap"],
     {"cutoff": (0.2, 0.6), "resonance": (0.85, 1.0), "envmod": (0.65, 1.0), "decay": (0.0, 0.4), "accent": (0.6, 1.0),
      "accdecay": (0.0, 0.3)},
     {"wave": [1], "sweepspeed": [1, 1, 2]}),
    # played high as a lead: an octave up and more, a long envelope, the filter following the notes
    ("Spiral Leads",
     ["Dawn", "Sunrise", "Nebula", "Comet", "Aurora", "Zenith", "Mirage", "Prism"], ["Lead", "Whistle", "Cry", "Ray"],
     {"tune": (0.75, 1.0), "cutoff": (0.45, 0.9), "resonance": (0.7, 1.0), "envmod": (0.4, 0.9), "decay": (0.4, 1.0),
      "accent": (0.5, 1.0), "tracking": (0.1, 0.6), "accdecay": (0.2, 0.8)},
     {"wave": [0, 0, 1], "sweepspeed": [1, 2]}),
    # everything glides: long slides, a soft start, the notes running into one another
    ("Liquid Slides",
     ["Liquid", "Mercury", "Honey", "Velvet", "Serpent", "River", "Vapor", "Silk"], ["Slide", "Glide", "Drift", "Flow"],
     {"cutoff": (0.3, 0.7), "resonance": (0.6, 0.95), "envmod": (0.4, 0.9), "decay": (0.3, 0.8), "accent": (0.4, 0.9),
      "slidetime": (0.25, 1.0), "softattack": (0.0, 0.5), "accdecay": (0.1, 0.6)},
     {"wave": [0, 1], "sweepspeed": [1, 2]}),
    # the line as through a distortion box, as it was recorded then
    ("Overdriven Goa",
     ["Rusty", "Burnt", "Scorched", "Diesel", "Molten", "Feral", "Savage", "Thunder"], ["Grind", "Growl", "Bite", "Crunch"],
     {"cutoff": (0.3, 0.8), "resonance": (0.55, 1.0), "envmod": (0.45, 1.0), "decay": (0.1, 0.7), "accent": (0.5, 1.0),
      "overdrive": (0.5, 1.0), "accdecay": (0.0, 0.4)},
     {"wave": [0, 1], "muffler": [0, 1, 2]}),
    # twice the feedback: the filter sings and screams over the line
    ("Screaming Filters",
     ["Howling", "Shrill", "Piercing", "Wailing", "Laser", "Banshee", "Neon", "Razor"], ["Scream", "Siren", "Shriek", "Beam"],
     {"cutoff": (0.4, 0.95), "resonance": (0.75, 1.0), "envmod": (0.5, 1.0), "decay": (0.2, 0.9), "accent": (0.6, 1.0),
      "accdecay": (0.1, 0.7), "overdrive": (0.1, 0.5)},
     {"wave": [0, 1], "hires": [1], "range": [0, 1], "sweepspeed": [0, 1, 2]}),
    # low, short and dry under the kick: the rolling line of the morning tracks
    ("Morning Rollers",
     ["Forest", "Tunnel", "Granite", "Tribal", "Desert", "Monolith", "Cavern", "Engine"], ["Roller", "Gallop", "Thump", "Drive"],
     {"tune": (0.2, 0.5), "cutoff": (0.2, 0.55), "resonance": (0.35, 0.8), "envmod": (0.45, 0.9), "decay": (0.0, 0.3),
      "accent": (0.4, 0.9), "ampdecay": (0.16, 0.36), "overdrive": (0.25, 0.5)},
     {"wave": [0, 0, 1], "muffler": [0, 0, 1]}),
    # the output turned back onto the cutoff: the filter talks, croaks and chatters
    ("Alien Chatter",
     ["Alien", "Mutant", "Fractal", "Glitch", "Reptile", "Insect", "Plasma", "Quantum"], ["Talk", "Chatter", "Signal", "Swarm"],
     {"cutoff": (0.25, 0.85), "resonance": (0.5, 1.0), "envmod": (0.3, 0.95), "decay": (0.1, 0.9), "accent": (0.4, 1.0),
      "filterfm": (0.3, 1.0), "tracking": (0.0, 0.8), "overdrive": (0.2, 0.75)},
     {"wave": [0, 1], "range": [0, 1], "muffler": [0, 1, 2], "hires": [0, 0, 1]}),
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


# ---- patterns: sixteen lines in the manner of the style, written here, copied from no record ----
# The scales the style leans on, in semitones above the root (0 ... 12).
SCALES = {
    "phrygian": [0, 1, 3, 5, 7, 8, 10, 12],
    "phrygian dominant": [0, 1, 4, 5, 7, 8, 10, 12],
    "harmonic minor": [0, 2, 3, 5, 7, 8, 11, 12],
    "minor": [0, 2, 3, 5, 7, 8, 10, 12],
}
# name, scale, length, rests, accents, slides, octave jumps, shape
PATTERNS = [
    ("Root Gallop", "phrygian", 16, 0.0, 0.25, 0.1, 0.15, "root"),
    ("Octave Dance", "phrygian", 16, 0.0, 0.3, 0.2, 0.5, "root"),
    ("Snake Charmer", "phrygian dominant", 16, 0.05, 0.3, 0.45, 0.2, "wander"),
    ("Rising Spiral", "phrygian dominant", 16, 0.0, 0.35, 0.4, 0.3, "rise"),
    ("Falling Spiral", "harmonic minor", 16, 0.0, 0.35, 0.4, 0.3, "fall"),
    ("Offbeat Answer", "phrygian", 16, 0.4, 0.4, 0.15, 0.3, "root"),
    ("Slide Serpent", "harmonic minor", 16, 0.05, 0.25, 0.65, 0.2, "wander"),
    ("Accent Storm", "phrygian", 16, 0.0, 0.6, 0.2, 0.3, "wander"),
    ("Morning Roll", "minor", 16, 0.0, 0.2, 0.1, 0.0, "root"),
    ("Tied Mantra", "phrygian dominant", 16, 0.1, 0.3, 0.3, 0.2, "ties"),
    ("Triplet Dance 12", "phrygian", 12, 0.0, 0.3, 0.3, 0.3, "wander"),
    ("Seven Step Raga", "phrygian dominant", 14, 0.1, 0.3, 0.35, 0.3, "wander"),
    ("High Chirps", "harmonic minor", 16, 0.25, 0.45, 0.3, 0.7, "wander"),
    ("Low Thunder", "minor", 16, 0.15, 0.3, 0.2, 0.0, "root"),
    ("Question Answer", "phrygian dominant", 16, 0.1, 0.4, 0.4, 0.4, "rise"),
    ("Eight Step Hook", "phrygian", 8, 0.0, 0.4, 0.3, 0.3, "wander"),
]


def make_pattern(index, scale_name, rests, accents, slides, octaves, shape):
    scale = SCALES[scale_name]
    steps = []
    for i in range(16):
        r = [halton(index * 97 + i + 11, b) for b in (2, 3, 5, 7, 11)]
        rest = r[0] < rests and i % 4 != 0
        tie = (not rest) and shape == "ties" and i % 4 == 1
        if shape == "rise":
            note = scale[min(len(scale) - 1, (i * len(scale)) // 16)] if i % 2 else 0
        elif shape == "fall":
            note = scale[max(0, len(scale) - 1 - (i * len(scale)) // 16)] if i % 2 else 0
        elif shape == "root":
            # the root hammered, a neighbour now and then
            note = 0 if r[1] < 0.7 else scale[1 + int(r[2] * 3) % 3]
        else:
            # the line leans on the root on the strong steps and wanders between them
            note = 0 if (i % 4 == 0 and r[1] < 0.6) else scale[int(r[1] * len(scale)) % len(scale)]
        octave = 0
        if r[4] < octaves:
            octave = 1 if r[3] < 0.65 else -1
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
    for index, (name, scale, length, rests, accents, slides, octaves, shape) in enumerate(PATTERNS):
        lines = ['<?xml version="1.0" encoding="UTF-8"?>', "<Pattern name=%s length=\"%d\">" % (quoteattr(name), length)]
        for s in make_pattern(index, scale, rests, accents, slides, octaves, shape):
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
