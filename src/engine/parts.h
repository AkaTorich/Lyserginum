// Lyserginum: the parts of the circuit, under the numbers they carry on the schematic
// (docs/sources/service_notes, main board, Feb. 19 1982). Nothing here is tuned by ear: a value is a part value read
// from the schematic, or a device number of the transistor or diode named beside it. What was fitted lives in
// calibration.h.
#pragma once

namespace lyserginum::part
{
    // ---- supply ----
    constexpr double kVcc = 12.0;                 // the 12 V rail
    constexpr double kVref = 5.333;               // the 5.333 V reference (IC16)

    // ---- VCF: the ladder Q12 ... Q17, Q23, Q22 ----
    constexpr double kC19 = 33e-9;                // C19, C24, C26: the three upper rungs
    constexpr double kC18 = 18e-9;                // C18: the bottom rung, about half of the others
    constexpr double kR62 = 220e3;                // the oscillator into Q12's base
    constexpr double kC17 = 1e-6;
    constexpr double kR70 = 2.2e3;
    constexpr double kR68 = 2.2e3;
    constexpr double kC16 = 10e-6;
    constexpr double kR98 = 2.2e3;
    constexpr double kR97 = 10e3;                 // the feedback into Q12's other base
    constexpr double kC23 = 1e-6;
    constexpr double kR94 = 10e3;                 // Q18's emitter resistor

    // ---- VCF: the differential amplifier Q21 and the followers Q19, Q18 ----
    constexpr double kC25 = 0.1e-6;               // C25, C27: the ladder's top into Q21's bases
    constexpr double kR114 = 100e3;               // R113, R114
    constexpr double kR110 = 22e3;                // R110, R111: Q21's collector loads
    constexpr double kR108 = 2.2e3;               // Q20's emitter resistor: Q21's tail current
    constexpr double kR109 = 10e3;                // Q20's base divider: R116 from the 5.333 V reference, R112, R109
    constexpr double kR112 = 10e3;
    constexpr double kR116 = 10e3;
    constexpr double kR96 = 10e3;                 // Q19's emitter resistor
    constexpr double kC14 = 1e-6;
    constexpr double kC15 = 1e-6;
    constexpr double kVR4 = 50e3;                 // RESONANCE, section a (section b is in the accent circuit)
    constexpr double kR67 = 2.2e3;
    constexpr double kR99 = 100e3;
    constexpr double kR66 = 100e3;
    constexpr double kC22 = 1e-6;

    // ---- VCF output taps into the VCA ----
    constexpr double kC20 = 0.01e-6;              // C20 with R122, from the RESONANCE wiper
    constexpr double kC21 = 0.01e-6;              // C21 with R121, from Q19's emitter
    constexpr double kR121 = 220e3;
    constexpr double kR122 = 100e3;
    constexpr double kR124 = 2.2e3;

    // ---- cutoff control: Q9, Q10, Q11 ----
    constexpr double kR64 = 10e3;                 // Q9's base divider from the 5.333 V reference
    constexpr double kR65 = 10e3;
    constexpr double kR69 = 2.2e3;                // from Q12's emitters to Q11's collector: the ladder's current
    constexpr double kR71 = 2.2e3;                // the summing node's resistor
    constexpr double kR63 = 220e3;                // ENV MOD wiper into the summing node
    constexpr double kR61 = 10e3;
    constexpr double kVR5 = 50e3;                 // ENV MOD, taper A
    constexpr double kR72 = 100e3;                // the accent sweep into the summing node
    constexpr double kVR3 = 50e3;                 // CUT OFF FREQ, taper A (the parts list: K161B0-50kA)
    constexpr double kR47 = 10e3;
    constexpr double kTM3 = 470e3;                // the FREQ trimmer (its setting is in calibration.h)
    constexpr double kR73 = 100e3;

    // ---- accent ----
    constexpr double kVR7 = 50e3;                 // ACCENT, taper B
    constexpr double kR46 = 47e3;                 // with D24 into RESONANCE section b
    constexpr double kVR4b = 50e3;                // RESONANCE, section b
    constexpr double kC13 = 1e-6;                 // the capacitor that keeps charge between accents
    constexpr double kR119 = 47e3;                // the accent into the VCA: R119, C36, R120, D27
    constexpr double kC36 = 0.033e-6;
    constexpr double kR120 = 22e3;
    constexpr double kRon4066 = 250.0;            // an analog switch of IC12 when closed

    // ---- main envelope generator (MEG): C62 ----
    constexpr double kC62 = 1e-6;
    constexpr double kR138 = 68e3;
    constexpr double kVR6 = 1e6;                  // DECAY, taper A
    constexpr double kR150 = 22.0;                // from +12 V to Q38's emitter, which stands on the reservoir C55
    constexpr double kC55 = 47e-6;
    constexpr double kR152 = 100.0;               // the strike path: Q38's collector, D37, R152 into C62
    constexpr double kR117 = 22e3;                // the bias of the discharge path's diodes

    // ---- the gate (Q36), the one-shot that strikes the envelopes (Q38) ----
    constexpr double kR142 = 10e3;                // across Q36's base and emitter, with C72
    constexpr double kC72 = 10e-6;                // it delays the gate by about 5 ms and lets it fall over about 8 ms
    constexpr double kR143 = 10e3;                // from the CPU's gate line (pulled low by Q37) to Q36's base
    constexpr double kR145 = 10e3;                // Q36's collector load: the gate line
    constexpr double kR148 = 10e3;                // the one-shot: the gate line through C54 and R148 into Q38's base
    constexpr double kR149 = 10e3;
    constexpr double kC54 = 0.047e-6;
    constexpr double kR151 = 22e3;                // Q38's collector load

    // ---- volume envelope generator (VEG): Q32 empties C42 at the strike, R123 fills it, Q31 turns it into current ----
    constexpr double kR134 = 22e3;                // the strike through D36 into Q32's base
    constexpr double kC41 = 0.1e-6;
    constexpr double kR130 = 100.0;               // Q32's emitter
    constexpr double kR132 = 100.0;               // Q32's collector, from C42
    constexpr double kR123 = 1.5e6;               // fills C42 from +12 V
    constexpr double kC42 = 1e-6;
    constexpr double kR131 = 220e3;               // Q31's emitter, from the gate through D35 and R133
    constexpr double kR133 = 2.2e3;

    // ---- VCA: IC15 (BA662A) ----
    constexpr double kR127 = 47e3;                // the load of the amplifier's output: (R127 + R129) || R128
    constexpr double kR129 = 22e3;
    constexpr double kR128 = 220e3;
    constexpr double kC38 = 1e-6;
    constexpr double kVR8 = 50e3;                 // VOLUME, taper A

    // ---- the mixer: Q34 with its base on the 5.333 V reference takes the inputs at its emitter, Q33 gives the
    // output across R160 and feeds it back through R153 ----
    constexpr double kR153 = 100e3;               // the feedback
    constexpr double kR154 = 100e3;               // Q34's collector load, across Q33's base and emitter
    constexpr double kR155 = 47e3;                // from VOLUME's wiper
    constexpr double kR160 = 10e3;                // the output's load to ground

    // ---- VCO: the timing capacitor, its buffer, and Q8 that makes the square out of the sawtooth ----
    constexpr double kC33 = 0.01e-6;              // discharged by the exponential converter, snapped back by Q25 / Q27
    constexpr double kR105 = 10e3;                // the source resistor of the buffer Q28 (2SK30)
    constexpr double kR35 = 100e3;                // the sawtooth into Q8's base ...
    constexpr double kR34 = 10e3;                 // ... with R34 and C10 across it, hurrying the edges
    constexpr double kC10 = 0.01e-6;
    constexpr double kR45 = 22e3;                 // Q8's emitter from +12 V
    constexpr double kC11 = 1e-6;                 // and its capacitor: the emitter finds its own level
    constexpr double kR36 = 10e3;                 // Q8's collector to the 5.333 V reference: the square

    // ---- VCO: pitch ----
    constexpr double kC35 = 0.22e-6;              // the slide capacitor
    constexpr double kRslide = 100e3;             // what the DAC's network shows the capacitor (the 200 k ladder)
    constexpr double kR118 = 100e3;               // TUNING into the exponential converter
    constexpr double kR106 = 27e3;
    constexpr double kTM5 = 4.7e3;                // WIDTH trimmer

    // ---- devices ----
    constexpr double kVt = 0.025693;              // kT/q at 25 C
    constexpr double kDiodeIs = 2.52e-9;          // 1S2473 class signal diode: saturation current
    constexpr double kDiodeN = 1.752;             // and its emission coefficient
    // 2SC1583, Mitsubishi's low-noise matched pair (ZIP5): hFE at least 500, the maker's figure. Q21's bases load
    // the ladder's top through C25 / C27 (its input resistance falls with hFE), and the more they load it the weaker
    // the resonance at a low CUT OFF. 1000 is taken; the schematic gives none (the CC0 model's 400 lies under the
    // maker's minimum).
    constexpr double kHfeQ21 = 1000.0;
    constexpr double kBetaNpn = 240.0;            // 2SC945(P): Q18, Q19, Q11
    constexpr double kBetaQ9 = 300.0;             // 2SA733(P)
    constexpr double kIsQ9 = 1.2e-14;
    constexpr double kVafQ9 = 60.0;
    constexpr double kIsSmall = 1e-14;            // a small-signal transistor's saturation current (2SC945, 2SA733)
    constexpr double kBetaPnp = 250.0;            // 2SA733(P): Q8, Q31, Q36, Q38
    constexpr double kVceSat = 0.1;
    constexpr double kDiodeDrop = 0.55;           // a signal diode carrying a fraction of a milliamp
    // Figures of the devices themselves, typical of the type; the schematic does not give them
    constexpr double kJfetIdss = 1.0e-3;          // 2SK30(O): 0.6 ... 1.4 mA
    constexpr double kJfetPinch = 1.3;            // its pinch-off voltage, volts below the source
    constexpr double kResetHold = 25e-6;          // how long Q25 / Q27, saturated, hold C33 at the top after a reset
    // where the switch leaves C33: +12 V less Q27's emitter-base junction under the snap's current (0.7 V) and Q25
    // saturated (0.05 V)
    constexpr double kSawTop = kVcc - 0.7 - 0.05;
}
