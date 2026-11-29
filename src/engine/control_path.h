// Acidum: everything in the circuit that is slow, stepped once per output sample, in absolute volts, part by part:
//   the gate: the CPU's line (pulled low by Q37) turns Q36 on through R143, but C72 across its base must fill
//     first, so the gate rises about 5 ms late (sooner when a note has just ended) and falls over about 8 ms;
//   the one-shot Q38: the same line, through C54 and R148, makes a pulse that strikes both envelopes;
//   the main envelope generator (MEG): the pulse fills C62 through D37, R138 and DECAY empty it;
//   the volume envelope generator (VEG): the pulse, through D36 and R134, turns Q32 on, which empties C42; R123
//     fills it again, and Q31 passes into the VCA a current that falls as C42 fills, only while the gate is high;
//   the accent circuit (ACCENT, D24, R46, RESONANCE section b with C13; R119, C36, D27 into the VCA);
//   the cutoff control (CUT OFF, ENV MOD, the summing node, Q9 ... Q11 that turn it into the ladder's current);
//   the slide of the pitch voltage (100 k and C35).
#pragma once

#include "settings.h"

namespace acidum
{
    class ControlPath
    {
    public:
        void prepare (double sampleRate);
        void reset();
        void setSettings (const Settings& settings);

        // the sequencer's lines
        void setGate (bool high)        { gate_ = high; }
        void setAccent (bool high)      { accent_ = high; }
        void setSlide (bool high)       { slide_ = high; }
        void setPitchVolts (double volts);

        void step();

        double ladderCurrent() const    { return ladderCurrent_; }      // amperes through the ladder: the cutoff
        double vcaCurrent() const       { return vcaCurrent_; }         // IC15's control current: the loudness
        double pitchVolts() const       { return cv_; }                 // after the slide
        double envelopeVolts() const    { return v53_; }                // the MEG's output
        double c13Volts() const         { return v161_ - c13Rest_; }    // the accent capacitor above its rest
        double gateVolts() const        { return gateVolts_; }          // Q36's collector: the gate as the VEG sees it
        double megCapVolts() const      { return v46_; }                // C62
        double oneShotVolts() const     { return c54_; }                // C54
        double strikeVolts() const      { return strike_; }             // Q38's collector: the pulse that strikes
        double vegCapVolts() const      { return c42_; }                // C42
        bool gate() const               { return gate_; }
        bool accent() const             { return accent_; }
        bool slide() const              { return slide_; }

        // True when the envelopes have run out and nothing will move until the next gate
        bool settled() const            { return ! gate_ && quietFor_ > 8.0; }

    private:
        double h_ = 1.0 / 48000.0;
        Settings settings_;

        // constants that follow the knobs
        double dischargeNormal_ = 0, dischargeAccent_ = 0;
        double rth7On_ = 0, k7On_ = 0, rth7Off_ = 0, rs1_ = 0, rbd_ = 0, r36_ = 0, c13_ = 1e-6;
        double r1_ = 0, rse5_ = 0, rp5_ = 0, rt5_ = 0, envDepth_ = 0;
        double r3_ = 0, rse3_ = 0, rp3_ = 0, rt3_ = 0;
        double wideExponent_ = 1.0;
        double slideStep_ = 0, softStep_ = 1.0, r123_ = 1.5e6, vegFloor_ = 0;

        // capacitors and nodes
        double c72_ = 0, c54_ = 0, c41_ = 0, c42_ = 12.0, c55_ = 12.0, gateVolts_ = 0, strike_ = 0;
        double v46_ = 0, iDischarge_ = 0, wDischarge_ = -1, wStrike_ = -1, w24_ = -1, w27_ = -1;
        double v161_ = 0, v34_ = 0, v35_ = 0, v152_ = 0, v561_ = 0, v134_ = 0, v53_ = 0, c13Rest_ = 0;
        double iR73_ = 8e-6, i27_ = 0, veg_ = 0;
        double ladderCurrent_ = 7e-6, vcaCurrent_ = 0;

        // lines and timers
        bool gate_ = false, accent_ = false, slide_ = false;
        double quietFor_ = 100.0;
        double cvDac_ = 2.0, cv_ = 2.0;
    };
}
