// Acidum: everything in the circuit that is slow, stepped once per output sample, in absolute volts:
//   the main envelope generator (C62, struck through D37, discharged through R138 and DECAY),
//   the accent circuit (ACCENT, D24, R46, RESONANCE section b with C13; R119, C36, D27 into the VCA),
//   the cutoff control (CUT OFF, ENV MOD, the summing node, Q9 ... Q11 that turn it into the ladder's current),
//   the volume envelope as the VCA's control current, and the slide of the pitch voltage.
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
        void setGate (bool high);
        void setAccent (bool high)      { accent_ = high; }
        void setSlide (bool high)       { slide_ = high; }
        void setPitchVolts (double volts);

        void step();

        double ladderCurrent() const    { return ladderCurrent_; }      // amperes through the ladder: the cutoff
        double vcaCurrent() const       { return vcaCurrent_; }         // IC15's control current: the loudness
        double pitchVolts() const       { return cv_; }                 // after the slide
        double envelopeVolts() const    { return v53_; }                // the MEG's output
        double c13Volts() const         { return v161_ - c13Rest_; }    // the accent capacitor above its rest
        bool gate() const               { return gate_; }
        bool accent() const             { return accent_; }
        bool slide() const              { return slide_; }

        // True when the envelopes have run out and nothing will move until the next gate
        bool settled() const            { return ! gate_ && time_ - lastOff_ > 8.0; }

    private:
        struct Note
        {
            double on = -1e9, off = 1e9, start = 1e9;
            bool soft = false;                    // started with SOFT ATTACK's curve
        };

        double vegLevel (const Note& note, double t) const;

        double h_ = 1.0 / 48000.0;
        Settings settings_;

        // constants that follow the knobs
        double dischargeNormal_ = 0, dischargeAccent_ = 0;
        double rth7On_ = 0, k7On_ = 0, rth7Off_ = 0, rs1_ = 0, rbd_ = 0, r36_ = 0, c13_ = 1e-6;
        double r1_ = 0, rse5_ = 0, rp5_ = 0, rt5_ = 0, envDepth_ = 0;
        double r3_ = 0, rse3_ = 0, rp3_ = 0, rt3_ = 0;
        double wideExponent_ = 1.0;
        double slideStep_ = 0, softTau_ = 0, vegTau_ = 0, vegSustain_ = 0;

        // capacitors and nodes
        double v46_ = 0, iDischarge_ = 0, wDischarge_ = -1, wStrike_ = -1, w24_ = -1, w27_ = -1;
        double v161_ = 0, v34_ = 0, v35_ = 0, v152_ = 0, v561_ = 0, v134_ = 0, v53_ = 0, c13Rest_ = 0;
        double iR73_ = 8e-6, i27_ = 0;
        double ladderCurrent_ = 7e-6, vcaCurrent_ = 0;

        // lines and timers
        bool gate_ = false, accent_ = false, slide_ = false;
        double strikeLeft_ = 0, time_ = 0, lastOff_ = -1e9;
        Note note_, previous_;
        double cvDac_ = 2.0, cv_ = 2.0;
    };
}
