// Acidum: the filter, as its circuit. All voltages are deviations from the working point.
//   the oscillator -> R62 / C17 / R70 -> Q12, a differential pair (it bends the signal: tanh)
//   -> four rungs of transistors wired as diodes with C18 (half the value, at the bottom), C19, C24, C26;
//      each rung passes I * tanh(dv / 2Vt), I being the ladder's current: the cutoff
//   -> C25 / C27 -> Q21, a differential amplifier (tanh again) -> Q19 -> C14 -> RESONANCE (VR4a) -> C15 -> Q18
//   -> C23 -> R97 / R98 -> back into Q12's other base.
// The output taps C20 / R122 and C21 / R121 give the VCA's input.
// The four rungs and the whole feedback loop are solved together at every step (trapezoidal rule, Newton's method),
// so there is no delay in the loop.
#pragma once

#include "circuit_math.h"

#include <complex>

namespace acidum
{
    class DiodeLadder
    {
    public:
        void prepare (double step);                        // seconds per (oversampled) step
        void reset();

        // inputScale: the oscillator's level against stock (OVERDRIVE); feedback: 1 stock, 2 HI RESONANCE
        void setLoop (double inputScale, double feedback);
        void setResonance (double resonance);

        void step (double oscillatorVolts, double ladderCurrent);
        double vcaInput() const                 { return vcaInput_; }
        double q19Emitter() const               { return u144_; }      // test point TP6, about its working point

        // Small-signal gain from the oscillator to the VCA's input at f hertz, with this ladder current: the
        // model's own frequency response, for the checks
        double response (double hertz, double ladderCurrent) const;
        // The gain round the resonance loop where its phase is zero: 1 is the edge of self-oscillation
        double loopGain (double ladderCurrent) const;

        // For the checks: how hard the solver worked
        long steps = 0, passes = 0, unsolved = 0;
        // For AcidumTest's trials only: the loop's feedback is multiplied by this (1 everywhere else)
        static inline double trialFeedback = 1.0;

    private:
        double analyse (double hertz, double ladderCurrent, std::complex<double>& loop) const;
        void rebuildInput();

        double h_ = 1.0 / 192000.0;
        double inputScale_ = 1.0, feedback_ = 1.0, resonance_ = -1.0;
        double r62_ = 0, r97_ = 0, rin_ = 0, a21_ = 0, g19_ = 0, g18_ = 0, g25_ = 0;
        Network tapNet_, inNet_;
        SteppedNetwork tap_, in_;

        double v_[4] = {}, f_[4] = {};                     // the rungs' voltages and their last derivatives
        double before_[4] = {}, earlier_[4] = {};          // the rungs' voltages one and two steps earlier
        double xi_[3] = {}, ui1_ = 0, ui2_ = 0;            // C17, C16, C23 and the input network's last inputs
        double xn_[5] = {}, u144_ = 0;                     // C14, C15, C21, C20, C22 and Q19's last output
        double s25_ = 0;
        double vcaInput_ = 0;
    };
}
