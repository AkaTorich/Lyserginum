// Lyserginum: every number that is not a part value or a device figure (those are in parts.h). Three kinds, kept apart:
//   fit::      what the TB-303's schematic does not settle: the trimmers' settings, the operating point of the
//              cutoff's converter, the pots' law. Most come from the open (CC0) x0xb0x VCF Bench model
//              (docs/sources/open_projects/x0xb0x-vcf-bench-main), whose analog section is the same circuit; where
//              another source settles a figure better, it says so beside it. The oscillator, the square, the gate,
//              the strike and the volume envelope are not here: they are computed from their parts (oscillator.h,
//              control_path.cpp).
//   vitalfit:: how the TB-303's oscillator and control circuits meet Vital's diode filter (vital/diode_filter.h).
//   line::     the plugin's output level and how finely the model is stepped, which no schematic gives.
#pragma once

namespace lyserginum::vitalfit
{
    // The ladder current the control circuits give, turned into the cutoff of Vital's filter: so many hertz to an
    // ampere (the TB-303's filter goes with its ladder current in proportion). Set so that the filter's peak stands at
    // 500 Hz with CUT OFF at half and RESONANCE full, as the service notes trim the instrument (Vital's diode filter
    // peaks at about 0.6 of the cutoff it is given).
    constexpr double kHertzPerAmp = 114e6;
    // RESONANCE at full: Vital's feedback figure (its filter takes 0.7 ... 17). From 13 up it whistles by itself
    // (LyserginumTest --probe); the TB-303's filter never does, its peak only follows the envelope: 12 is the most
    // that dies away at every cutoff.
    constexpr double kResonanceTop = 12.0;
    constexpr double kFilterDrive = 1.0;          // Vital's DRIVE, as a gain: 0 dB
    constexpr double kFilterBlend = 0.0;          // Vital's BLEND for the diode filter: the low cut at its lowest
    // The oscillator's volts (C33's sawtooth through Q28, 5.3 ... 11.2 V; the square 5.3 ... 9 V) about their middle,
    // so that the sawtooth reaches Vital's filter at about +-0.2. At +-1 the filter's input stage (a tanh after a gain
    // that grows with the resonance) was held at its stops for most of every cycle and the resonance could not act:
    // the sound was a plain sawtooth with the bass on top, where a recording of the instrument has the filter's
    // peak on top and the bass under it (LyserginumTest --compare).
    constexpr double kOscillatorMiddle = 8.3;
    constexpr double kOscillatorHalfSwing = 14.75;
    // The filter's output into IC15, so that the VCA's output volts stand where the TB-303's do (a few tenths of a
    // volt for a plain note at VOLUME's middle)
    constexpr double kVcaInput = 1.0;
}

namespace lyserginum::fit
{
    constexpr double kVeb10 = 0.5246;            // Q10's Veb at kVeb10RefI: R73's current against CUT OFF
    constexpr double kVeb10RefI = 8.79e-6;        // R73's current with CUT OFF at half
    constexpr double kExpGain = 1.0118;           // Q11 / Q10 current ratio
    constexpr double kV561 = 3.26;                // Q9's emitter at rest
    constexpr double kTM5Set = 5e3 * 0.05665595364634864;   // the WIDTH trimmer as set for 1 octave per volt
    // A taper A pot: the share of the track at half rotation. CUT OFF FREQ and ENV MOD are one part, K161B0-50kA,
    // DECAY the same kind at 1 M (Roland's parts list; the schematic prints no taper beside VR3). With 10 % the
    // FREQ trimmer, set as the service notes set it (the filter ringing at 500 Hz with CUT OFF at half), gives the
    // knob its top at about 2.5 kHz: an octave under the 5 kHz of the Devil Fish, whose manual says its top is "an
    // octave above the typical maximum for the TB-303".
    constexpr double kTaperA = 0.1;
    constexpr double kCutoffTaper = kTaperA;

    // The MEG's output follower (Q41, Q40 against Q39)
    constexpr double kMegDrop = 1.200;            // its drop below C62
    constexpr double kMegSoft = 0.060;
    constexpr double kMegMin = 0.017;             // its output at rest
    constexpr double kC62Rest = 0.178;            // C62 before any note
    constexpr double kD26Drop = 0.512;            // D26 under R117's bias

    constexpr double kV69 = 0.598;                // IC15's control input, which Q31 and D27 feed: one junction above ground
    constexpr double kLowC = 65.41;               // the pitch at 2.000 V

    // Sequencer timing (R. Whittle's measurements, docs/sources/devilfish/303-slide.html): a step is six clock pulses,
    // the gate is high for three and a half of them
    constexpr double kGateFraction = 3.5 / 6.0;
}

namespace lyserginum::line
{
    // The mixer's output volts that make digital full scale. The mixer itself (voice.cpp) rests at about 4 V and
    // can fall those 4 V and rise nearly 8: an accented note at a high VOLUME is cut on one side first, as on the
    // instrument. Full scale is put at those 4 V, so that nothing is cut before the mixer itself cuts it; the
    // rise beyond is rounded off at full scale.
    constexpr double kFullScaleVolts = 4.0;

    // How finely the model is stepped. The fast part (oscillator, filter, VCA) at about kFastRate, the slow part
    // (envelopes, accent, cutoff control) at about kSlowRate; a whole number of steps to a sample either way.
    // PRECISION HIGH in the display's menu steps the fast part at kFineRate instead: the same circuit, twice the
    // work. Against a run eight times as fine as the sound's rate, a plain line is 33 dB down at kFastRate and
    // 47 dB down at kFineRate (LyserginumTest --quality).
    constexpr double kFastRate = 96000.0;
    constexpr double kFineRate = 192000.0;
    constexpr double kSlowRate = 24000.0;
}
