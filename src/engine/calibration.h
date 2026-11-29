// Acidum: every number that is not a part value or a device figure (those are in parts.h). Three kinds, kept apart:
//   fit::   what the schematic does not settle and a circuit simulation of this board did: the trimmers' settings,
//           the operating point of the cutoff's converter, tapers. They come from the open (CC0) x0xb0x VCF Bench
//           model (docs/sources/open_projects/x0xb0x-vcf-bench-main), whose analog section is the same circuit.
//           The oscillator, the square, the gate, the strike and the volume envelope are no longer here: they are
//           computed from their parts (oscillator.h, control_path.cpp).
//   line::  the plugin's output level, which no schematic gives.
//   mod::   the additions in the spirit of the Devil Fish modification. Its schematic is not public: the ranges are
//           the ones its manual states (docs/sources/devilfish/Devil-Fish-Manual.pdf), the rest is chosen here.
#pragma once

namespace acidum::fit
{
    constexpr double kQ20Vbe = 0.62;              // Q20's base-emitter drop at half a milliamp (Q21's tail current)
    constexpr double kVeb10 = 0.5246;             // Q10's Veb at kVeb10RefI: R73's current against CUT OFF
    constexpr double kVeb10RefI = 8.79e-6;        // R73's current with CUT OFF at half
    constexpr double kExpGain = 1.0118;           // Q11 / Q10 current ratio
    constexpr double kV561 = 3.26;                // Q9's emitter at rest
    constexpr double kTM3Set = 500e3 * 0.318084716796875;   // the FREQ trimmer as set for 500 Hz at CUT OFF half
    constexpr double kTM5Set = 5e3 * 0.05665595364634864;   // the WIDTH trimmer as set for 1 octave per volt
    constexpr double kCutoffTaper = 0.2;          // CUT OFF as fitted in the kits: 20 % of the track at half
    constexpr double kTaperA = 0.2;               // a taper A pot: 20 % of the track at half rotation

    // The MEG's output follower (Q41, Q40 against Q39)
    constexpr double kMegDrop = 1.200;            // its drop below C62
    constexpr double kMegSoft = 0.060;
    constexpr double kMegMin = 0.017;             // its output at rest
    constexpr double kC62Rest = 0.178;            // C62 before any note
    constexpr double kD26Drop = 0.512;            // D26 under R117's bias

    constexpr double kV69 = 0.598;                // IC15's control input, which Q31 and D27 feed: one junction above ground
    constexpr double kMixGain = 1.557;            // the mixer's gain to the line output
    constexpr double kMixerCeiling = 6.0;         // volts at which the mixer runs out of swing
    constexpr double kLowC = 65.41;               // the pitch at 2.000 V

    // Sequencer timing (R. Whittle's measurements, docs/sources/devilfish/303-slide.html): a step is six clock pulses,
    // the gate is high for three and a half of them
    constexpr double kGateFraction = 3.5 / 6.0;
}

namespace acidum::line
{
    // The instrument keeps a plain note far under its mixer's ceiling, so that an accent has room: a plain note
    // comes out near -18 dB of the ceiling and an accented one three and a half times louder. A plugin is expected
    // hotter, so the output is raised after the mixer by as much as leaves an accent whole at VOLUME 7.5; what an
    // accent sends past full scale at a higher VOLUME is rounded off.
    constexpr double kTrim = 2.5;
}

namespace acidum::mod
{
    // OVERDRIVE: the oscillator's level into the filter. Below kOverdriveStock the level falls to nothing; above it
    // rises to 66.6 times the stock level (the manual's figure)
    constexpr double kOverdriveStock = 0.25;
    constexpr double kOverdriveMax = 66.6;

    // ACCENT DECAY: a resistance added to the MEG's discharge on accented notes (stock: none, about 200 ms)
    constexpr double kAccentDecayPot = 1e6;

    // SOFT ATTACK: at 0 the stock start (the gate's delay, then at once). Above 0 the delay is gone and a plain
    // note's loudness rises in 0.3 ... 30 ms (the manual's range)
    constexpr double kSoftAttackMin = 0.3e-3;
    constexpr double kSoftAttackMax = 30e-3;

    // AMP DECAY: the lower half makes R123 smaller, from 16 ms to the stock time to silence (R123 and C42: about
    // 3.4 s); the upper half keeps C42 from filling, up to a note that never dies
    constexpr double kAmpDecayMin = 16e-3;
    constexpr double kAmpDecayStock = 3.42;

    // SLIDE TIME: a pot in series with the slide circuit's 100 k
    constexpr double kSlidePot = 500e3;

    // FILTER TRACKING: linear, volts to hertz; at full about 2.7 kHz per volt, no change at 2 V (low C)
    constexpr double kTrackHertzPerVolt = 2700.0;
    constexpr double kTrackZeroVolts = 2.0;
    constexpr double kHertzPerAmp = 68.0e6;       // the filter's peak against the ladder current (measured on the model)

    // FILTER FM: the VCA's output into the cutoff's summing node; octaves of cutoff per volt at full
    constexpr double kFmOctavesPerVolt = 1.5;

    // SWEEP SPEED: the accent capacitor C13. Normal is the stock 1 uF
    constexpr double kSweepFastC13 = 0.1e-6;
    constexpr double kSweepSlowC13 = 4.7e-6;

    // HI RESONANCE: twice the feedback
    constexpr double kHiResonance = 2.0;

    // MUFFLER: the VCA's output above kMufflerSplitHz is clipped softly at these levels, the bass passes
    constexpr double kMufflerSplitHz = 160.0;
    constexpr double kMufflerSoftVolts = 0.9;
    constexpr double kMufflerHardVolts = 0.35;

    // RANGE WIDE: CUT OFF reaches an octave higher and lower, ENV MOD is three times as deep and starts at none
    constexpr double kWideCutoffOctaves = 1.0;
    constexpr double kWideEnvMod = 3.0;

    // The ladder current is held under this (about 20 kHz), as the modification holds the filter
    constexpr double kMaxLadderCurrent = 320e-6;
}
