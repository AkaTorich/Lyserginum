// Acidum: every number that is not a part value. Two kinds live here, kept apart:
//   fit::  constants fitted to a circuit simulation of this very board. They come from the open (CC0) x0xb0x VCF
//          Bench model (docs/sources/open_projects/x0xb0x-vcf-bench-main), whose analog section is the same circuit;
//          each line says what it was fitted to.
//   mod::  the additions in the spirit of the Devil Fish modification. Its schematic is not public: the ranges are
//          the ones its manual states (docs/sources/devilfish/Devil-Fish-Manual.pdf), the rest is chosen here.
// Tune the sound in this file, not in the code.
#pragma once

namespace acidum::fit
{
    constexpr double kQ21Tail = 0.4668e-3;        // Q21's tail current: loop margins at full RESONANCE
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
    constexpr double kStrikeVolts = 11.85;        // the source that strikes C62
    constexpr double kStrikeTime = 1.3e-3;        // and for how long (Q38's one-shot)
    constexpr double kC62Rest = 0.178;            // C62 before any note
    constexpr double kD26Drop = 0.512;            // D26 under R117's bias

    // The VEG as the VCA sees it: the control current of IC15
    constexpr double kVegCurrent = 62.65e-6;      // at the top of a note
    constexpr double kVegTau = 2.29;              // its decay while the gate is high, seconds
    constexpr double kVegDelay = 5.63e-3;         // gate to sound
    constexpr double kVegDelayRecover = 5.96e-3;  // a note soon after another starts sooner
    constexpr double kVegRecoverTau = 0.1;
    constexpr double kVegDelayMin = 0.3e-3;
    constexpr double kVegStep = 0.942;            // 94 % at once
    constexpr double kVegRiseTau = 3.1e-3;        // the rest with 3.1 ms
    constexpr double kVegRamp = 0.70e-3;
    constexpr double kVegRampTau = 0.19e-3;
    constexpr double kVegOffHalf = 7.75e-3;       // after the gate: half at 7.75 ms
    constexpr double kVegOffPower = 5.0;
    constexpr double kMirror = 1.221;             // Q1 ... Q4: the accent's current into IC15
    constexpr double kV69 = 0.598;                // the mirror's input, which D27 feeds
    constexpr double kMixGain = 1.557;            // the mixer's gain to the line output
    constexpr double kLineFullScale = 6.0;        // line volts that make digital full scale

    // The oscillator: a falling sawtooth, 5.5 V peak to peak on 8.5 V (service notes: 12 V ... 5.5 V, about 6 V)
    constexpr double kSawHigh = 11.25;
    constexpr double kSawLow = 5.75;
    constexpr double kLowC = 65.41;               // the pitch at 2.000 V
    // The square made from the sawtooth by Q8: low until the sawtooth falls past a level that moves with the pitch,
    // then a top that droops; so the pulse is not symmetrical and its width drifts with the note
    constexpr double kSquareLow = 5.375;
    constexpr double kSquareStart = 8.90;
    constexpr double kSquareInf = 7.07;
    constexpr double kSquareTau = 8.83e-3;
    constexpr double kSquareRisePhase = 0.014;
    constexpr int kSquareEdges = 4;
    constexpr double kSquareEdgeHz[kSquareEdges] = { 65.41, 130.81, 261.63, 523.25 };
    constexpr double kSquareEdgeVolts[kSquareEdges] = { 8.492, 8.251, 8.015, 7.712 };

    // Sequencer timing (R. Whittle's measurements, docs/sources/devilfish/303-slide.html): a step is six clock pulses,
    // the gate is high for three and a half of them
    constexpr double kGateFraction = 3.5 / 6.0;
}

namespace acidum::mod
{
    // OVERDRIVE: the oscillator's level into the filter. Below kOverdriveStock the level falls to nothing; above it
    // rises to 66.6 times the stock level (the manual's figure)
    constexpr double kOverdriveStock = 0.25;
    constexpr double kOverdriveMax = 66.6;

    // ACCENT DECAY: a resistance added to the MEG's discharge on accented notes (stock: none, about 200 ms)
    constexpr double kAccentDecayPot = 1e6;

    // SOFT ATTACK: at 0 the stock start (a delay, then 3 ms). Above 0 the note starts at once and rises in
    // 0.3 ... 30 ms (the manual's range)
    constexpr double kSoftAttackMin = 0.3e-3;
    constexpr double kSoftAttackMax = 30e-3;

    // AMP DECAY: the lower half goes from 16 ms to the stock decay, the upper half keeps the stock decay and raises
    // the level the note settles at, up to a note that never dies
    constexpr double kAmpDecayMin = 16e-3;

    // SLIDE TIME: a pot in series with the slide circuit's 100 k
    constexpr double kSlidePot = 500e3;

    // FILTER TRACKING: linear, volts to hertz; at full about 2.7 kHz per volt, no change at 2 V (low C)
    constexpr double kTrackHertzPerVolt = 2700.0;
    constexpr double kTrackZeroVolts = 2.0;
    constexpr double kHertzPerAmp = 62.5e6;       // the filter's peak against the ladder current (measured on the model)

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
