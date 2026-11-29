// Lyserginum: the oscillator, part by part, in volts as it reaches the filter.
//   The sawtooth. The exponential converter's current discharges C33; when C33 has fallen to the 5.333 V reference
//   the switch fires: Q25 (its emitter on C33, its base held one junction over the reference by Q24) and Q27 (a PNP
//   with its emitter on +12 V) latch like a thyristor and fill C33 from the rail through Q27's emitter-base junction
//   and the saturated Q25. The latch is told to let go two junctions under the rail (D25), but its transistors are
//   saturated and go on conducting while they clear, so C33 arrives where that path can take it: the rail less one
//   junction and a saturated transistor, about 11.25 V. The sheet prints the wave at the buffer's source as 12 V
//   down to 5.5 V. The buffer Q28, a JFET with a 10 k source resistor, follows C33 a little bent: its gate-source
//   voltage changes with its current.
//   The square. It is not a second oscillator: Q8, a PNP, makes it out of the sawtooth. Its emitter stands on C11,
//   fed from +12 V through R45, and so finds its own level; the sawtooth reaches its base through R35, with R34 and
//   C10 across to hurry the edges. While the sawtooth is under the emitter's level Q8 conducts and lifts its
//   collector (R36 to the 5.333 V reference) to the emitter's voltage, which sags while it does (C11 emptying into
//   R36): hence a pulse that is not symmetrical, a top that droops, a width that drifts with the pitch.
// The pitch itself is taken as exact (the converter is trimmed to 1 V per octave).
#pragma once

#include "circuit_math.h"

#include <algorithm>
#include <cmath>

namespace lyserginum
{
    class Oscillator
    {
    public:
        void reset()
        {
            phase_ = 0.0;
            emitter_ = 8.5;
            c10_ = 0.0;
            junction_ = -1.0;
        }

        // One step of h seconds at f hertz
        double step (double f, double h, bool square)
        {
            using namespace part;
            const double dt = f * h;
            phase_ += dt;
            if (phase_ >= 1.0)
                phase_ -= 1.0;

            // C33: at the top for the hold, then falling straight to the reference
            const double top = kSawTop, bottom = kVref;
            const double hold = std::min (kResetHold * f, 0.5);
            const double fall = phase_ <= hold ? 0.0 : (phase_ - hold) / (1.0 - hold);
            const double gate = top - (top - bottom) * fall + 0.5 * (top - bottom) * blep (phase_, dt);

            // Q28: Vs = Vg + Vp (1 - sqrt (Vs / (R105 Idss)))
            const double b = kJfetPinch / std::sqrt (kR105 * kJfetIdss);
            const double root = 0.5 * (-b + std::sqrt (b * b + 4.0 * (std::max (gate, 0.0) + kJfetPinch)));
            const double saw = root * root;
            if (! square)
                return saw;

            // Q8: the base sees the sawtooth through R35 with R34 + C10 across it
            const double rp = 1.0 / (1.0 / kR35 + 1.0 / kR34);
            const double open = (saw / kR35 + (saw - c10_) / kR34) * rp;
            // the base current: the emitter-base junction in series with that network
            const double is = kIsSmall / kBetaPnp;
            double ib = 0.0;
            const double across = emitter_ - open;
            if (across > 0.3)
            {
                // solved for the junction's voltage over Vt, from above: the answer lies under both bounds, and from
                // there Newton's steps only ever come down to it
                const double limit = std::min (across / kVt, std::log1p (across / (rp * is)));
                double w = (junction_ > 0.0 && junction_ < limit) ? junction_ : limit;
                for (int i = 0; i < 50; ++i)
                {
                    const double e = fastExp (w);
                    const double dw = (rp * is * (e - 1.0) + kVt * w - across) / (rp * is * e + kVt);
                    w = std::min (w - dw, limit);
                    if (std::abs (dw) < 1e-10)
                        break;
                }
                junction_ = w;
                ib = is * (fastExp (w) - 1.0);
            }
            const double base = open + ib * rp;
            c10_ += h * (saw - c10_ - base) / (kR34 * kC10);
            const double room = std::max (0.0, (emitter_ - kVceSat - kVref) / kR36);
            const double ic = std::min (kBetaPnp * ib, room);
            emitter_ = std::clamp (emitter_ + h * ((kVcc - emitter_) / kR45 - ib - ic) / kC11, kVref, kVcc);
            return kVref + ic * kR36;
        }

        // The oscillator keeps running while the instrument is silent: only its phase is moved
        void skip (double f, double seconds)
        {
            phase_ += f * seconds;
            phase_ -= std::floor (phase_);
        }

        // The middle of the sawtooth at the buffer's source, where the filter's input capacitor rests
        static double restVolts()               { return 0.5 * (part::kSawTop + part::kVref) + 0.15; }

    private:
        // rounds the snap back so that it stays under half the sample rate
        static double blep (double t, double dt)
        {
            if (t < dt)
            {
                const double x = t / dt;
                return x + x - x * x - 1.0;
            }
            if (t > 1.0 - dt)
            {
                const double x = (t - 1.0) / dt;
                return x * x + x + x + 1.0;
            }
            return 0.0;
        }

        double phase_ = 0.0, emitter_ = 8.5, c10_ = 0.0, junction_ = -1.0;
    };
}
