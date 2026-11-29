// Acidum: the oscillator, in volts as it reaches the filter. A capacitor (C33) is discharged by the exponential
// converter's current and snapped back by the switch Q25/Q27: a falling sawtooth. The square is not a second
// oscillator: Q8 makes it out of the sawtooth, so it is low until the sawtooth has fallen past a level that moves
// with the pitch, and its top droops (calibration.h, fit::kSquare...).
#pragma once

#include "calibration.h"

#include <algorithm>
#include <cmath>

namespace acidum
{
    class Oscillator
    {
    public:
        void reset()
        {
            phase_ = 0.0;
            squareTime_ = 0.0;
            squareHigh_ = false;
            squareLevel_ = fit::kSquareLow;
            edgeFor_ = 0.0;
            edgePhase_ = 0.5;
        }

        // One step of h seconds at f hertz
        double step (double f, double h, bool square)
        {
            const double dt = f * h;
            phase_ += dt;
            if (phase_ >= 1.0)
                phase_ -= 1.0;
            const double p = phase_;
            const double mean = 0.5 * (fit::kSawHigh + fit::kSawLow), half = 0.5 * (fit::kSawHigh - fit::kSawLow);
            if (! square)
                return mean + half * (1.0 - 2.0 * p) + half * blep (p, dt);

            if (f != edgeFor_)
                findEdge (f);
            const double pr = edgePhase_;
            double y;
            if (p >= pr)
            {
                if (! squareHigh_)
                {
                    squareHigh_ = true;
                    squareTime_ = (p - pr) / f;
                }
                else
                    squareTime_ += h;
                const double top = fit::kSquareInf + (fit::kSquareStart - fit::kSquareInf) * std::exp (-squareTime_ / fit::kSquareTau);
                const double ramp = std::min (squareTime_ * f / fit::kSquareRisePhase, 1.0);
                squareLevel_ = top;
                y = fit::kSquareLow + (top - fit::kSquareLow) * ramp * ramp * (3.0 - 2.0 * ramp);
            }
            else
            {
                squareHigh_ = false;
                y = fit::kSquareLow;
            }
            // the fall at the sawtooth's reset is fast: its step is rounded to stay under half the sample rate
            const double drop = squareLevel_ - fit::kSquareLow;
            if (p < dt || (p > 1.0 - dt && p >= pr))
                y += -0.5 * drop * blep (p, dt);
            return y;
        }

        // The oscillator keeps running while the instrument is silent: only its phase is moved
        void skip (double f, double seconds)
        {
            phase_ += f * seconds;
            phase_ -= std::floor (phase_);
            squareHigh_ = false;
        }

    private:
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

        // The sawtooth's level at the square's rising edge, read between the fitted pitches in octaves
        void findEdge (double f)
        {
            const double l = std::log2 (f);
            int j = 0;
            while (j < fit::kSquareEdges - 2 && l > std::log2 (fit::kSquareEdgeHz[j + 1]))
                ++j;
            const double l0 = std::log2 (fit::kSquareEdgeHz[j]), l1 = std::log2 (fit::kSquareEdgeHz[j + 1]);
            const double volts = fit::kSquareEdgeVolts[j] + (fit::kSquareEdgeVolts[j + 1] - fit::kSquareEdgeVolts[j]) * (l - l0) / (l1 - l0);
            edgeFor_ = f;
            edgePhase_ = std::clamp ((fit::kSawHigh - volts) / (fit::kSawHigh - fit::kSawLow), 0.05, 0.95);
        }

        double phase_ = 0.0, squareTime_ = 0.0, squareLevel_ = fit::kSquareLow, edgeFor_ = 0.0, edgePhase_ = 0.5;
        bool squareHigh_ = false;
    };
}
