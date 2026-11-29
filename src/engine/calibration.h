// Acidum: every number that is not a part value or a device figure (those are in parts.h). Two kinds, kept apart:
//   fit::   what the schematic does not settle: the trimmers' settings, the operating point of the cutoff's
//           converter, the pots' law, the loop amplifier's working current. Most come from the open (CC0) x0xb0x
//           VCF Bench model (docs/sources/open_projects/x0xb0x-vcf-bench-main), whose analog section is the same
//           circuit; where another source settles a figure better, it says so beside it. The oscillator, the
//           square, the gate, the strike and the volume envelope are not here: they are computed from their parts
//           (oscillator.h, control_path.cpp).
//   line::  the plugin's output level and how finely the model is stepped, which no schematic gives.
#pragma once

namespace acidum::fit
{
    // Q21's tail current, as the resonance loop's gain needs it. The divider R116 / R112 / R109 with a junction over
    // R108 gives about 0.50 mA, the circuit simulation of the board 0.467 mA. But the loop's gain grows with the
    // ladder's current, and at the top of a strong sweep of the envelope (0.1 ... 0.6 mA) 0.50 mA puts it over 1
    // (1.01 ... 1.08): the filter would sing by itself at the top of every such note. The instrument does not: its
    // filter squeals, it does not sing (the clone's builders find it starts to sing at the very top only when R97 is
    // brought down to 7.5 k, a quarter more feedback). With 0.45 mA the loop's gain at full RESONANCE is 0.55 at
    // the bottom of CUT OFF, 0.70 at half, 0.91 at the top and at most 0.97 anywhere a sweep takes it, and the FREQ
    // adjustment's picture in the service notes comes out as drawn: ripples about 2 ms apart, each about 0.6 of the
    // one before (AcidumTest --probe, TP6).
    constexpr double kQ21Tail = 0.450e-3;
    constexpr double kVeb10 = 0.5246;             // Q10's Veb at kVeb10RefI: R73's current against CUT OFF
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

namespace acidum::line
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
    // 47 dB down at kFineRate (AcidumTest --quality).
    constexpr double kFastRate = 96000.0;
    constexpr double kFineRate = 192000.0;
    constexpr double kSlowRate = 24000.0;
}
