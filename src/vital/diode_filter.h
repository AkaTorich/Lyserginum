/* Copyright 2013-2019 Matt Tytel
 *
 * vital is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * vital is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with vital.  If not, see <http://www.gnu.org/licenses/>.
 */

// Modified for Lyserginum, 2026: Vital's diode ladder filter (synthesis/filters/diode_filter.*, one_pole_filter.h,
// framework/futils.h tanh, SynthFilter::computeOnePoleFilterCoefficient), for one voice in double precision and
// without Vital's processor framework. The arithmetic of setupFilter() (24 dB style) and of tick() is Vital's own;
// the cutoff is given in hertz for every sample instead of through Vital's MIDI-cutoff buffer.
#pragma once

#include <algorithm>
#include <cmath>

namespace lyserginum::vital
{
    // futils::tanh: Vital's rational approximation
    inline double tanh (double value)
    {
        const double absValue = std::abs (value);
        const double square = value * value;
        const double partNum1 = absValue * 0.821226666969744 + 0.893229853513558;
        const double partNum2 = square * partNum1 + 2.45550750702956;
        const double num = value * (absValue * 2.45550750702956 + partNum2);
        const double partDen = std::abs (absValue * 0.814642734961073 * value + value);
        const double den = partDen * (square + 2.44506634652299) + 2.44506634652299;
        return num / den;
    }

    inline double pass (double value)       { return value; }
    inline double clampOne (double value)   { return std::clamp (value, -1.0, 1.0); }

    // SynthFilter::computeOnePoleFilterCoefficient: the one-pole stages' coefficient for a frequency over the rate
    inline double onePoleCoefficient (double frequencyRatio)
    {
        constexpr double kPi = 3.14159265358979323846;
        constexpr double kMaxRads = 0.499 * kPi;
        const double scaled = std::min (frequencyRatio, 1.0) * kPi;
        return std::tan (std::min (kMaxRads, scaled / (scaled + 1.0)));
    }

    // OnePoleFilter<saturate>
    template <double (*saturate) (double)>
    class OnePoleFilter
    {
    public:
        void reset()                            { current_ = state_ = satState_ = 0.0; }

        double tickBasic (double in, double coefficient)
        {
            const double delta = coefficient * (in - state_);
            state_ += delta;
            current_ = state_;
            state_ += delta;
            return current_;
        }

        double tick (double in, double coefficient)
        {
            const double delta = coefficient * (in - satState_);
            state_ += delta;
            current_ = saturate (state_);
            state_ += delta;
            satState_ = saturate (state_);
            return current_;
        }

        double current() const                  { return current_; }
        double nextSatState() const             { return satState_; }
        double nextState() const                { return state_; }

    private:
        double current_ = 0.0, state_ = 0.0, satState_ = 0.0;
    };

    // DiodeFilter, the 24 dB style
    class DiodeFilter
    {
    public:
        static constexpr double kMinResonance = 0.7;
        static constexpr double kMaxResonance = 17.0;
        static constexpr double kHighPassFrequency = 20.0;

        void prepare (double sampleRate)
        {
            sampleRate_ = sampleRate;
            highPassFeedbackCoefficient_ = onePoleCoefficient (kHighPassFrequency / sampleRate_);
            reset();
        }

        void reset()
        {
            highPass1_.reset();
            highPass2_.reset();
            highPassFeedback_.reset();
            stage1_.reset();
            stage2_.reset();
            stage3_.reset();
            stage4_.reset();
        }

        // setupFilter(): resonancePercent 0 ... 1 (cubed, as Vital does), drive as a gain (1 = 0 dB), passBlend 0 ... 2
        // (where the low cut that follows the cutoff sits: 2^-9 of it at 0, half of it at 2)
        void setup (double resonancePercent, double drive, double passBlend)
        {
            constexpr double kHighPassStart = -9.0, kHighPassEnd = -1.0, kHighPassRange = kHighPassEnd - kHighPassStart;
            double r = std::clamp (resonancePercent, 0.0, 1.0);
            r *= r * r;
            resonance_ = kMinResonance + (kMaxResonance - kMinResonance) * r;
            drive_ = (resonance_ * 0.5 + 1.0) * drive;
            postMultiply_ = 1.0 / std::sqrt (drive);
            const double blendAmount = passBlend * 0.5;
            highPassRatio_ = std::exp2 (blendAmount * kHighPassRange + kHighPassStart);
            highPassAmount_ = 1.0;
        }

        // one sample at this cutoff (hertz); returns the filter's output
        double tick (double in, double cutoffHertz)
        {
            const double coefficient = onePoleCoefficient (std::max (cutoffHertz, 1.0) / sampleRate_);

            const double highPassCoefficient = coefficient * highPassRatio_;
            const double highPassCoefficient2 = highPassCoefficient * 2.0;
            const double highPassCoefficientSquared = highPassCoefficient * highPassCoefficient;
            const double highPassCoefficientDiff = highPassCoefficientSquared - highPassCoefficient;
            const double highPassFeedbackMult = highPassCoefficient2 - highPassCoefficientSquared - 1.0;
            const double highPassNormalizer = 1.0 / (highPassCoefficientDiff + 1.0);

            const double highPassMultStage2 = -highPassCoefficient + 1.0;
            const double highPassFeedback = highPassFeedbackMult * highPass1_.nextState() + highPassMultStage2 * highPass2_.nextState();
            const double highPassInput = (in - highPassFeedback) * highPassNormalizer;

            const double highPass1Out = highPass1_.tickBasic (highPassInput, highPassCoefficient);
            const double highPass2Out = highPass2_.tickBasic (highPass1Out, highPassCoefficient);
            double highPassOut = highPassInput - highPass1Out * 2.0 + highPass2Out;
            highPassOut = in + (highPassOut - in) * highPassAmount_;

            const double filterState = stage4_.nextSatState();
            const double filterInput = (drive_ * highPassOut - resonance_ * filterState) * 0.5;
            const double satInput = tanh (filterInput);

            const double feedbackInput = satInput + stage2_.nextSatState();
            const double feedback = highPassFeedback_.tickBasic (feedbackInput, highPassFeedbackCoefficient_);
            stage1_.tick (feedbackInput - feedback, coefficient);
            stage2_.tick ((stage1_.current() + stage3_.nextSatState()) * 0.5, coefficient);
            stage3_.tick ((stage2_.current() + stage4_.nextSatState()) * 0.5, coefficient);
            stage4_.tick (stage3_.current(), coefficient);
            return stage4_.current() * postMultiply_;
        }

        double resonance() const                { return resonance_; }

    private:
        double sampleRate_ = 96000.0, highPassFeedbackCoefficient_ = 0.0;
        double resonance_ = kMinResonance, drive_ = 1.0, postMultiply_ = 1.0, highPassRatio_ = 1.0 / 512.0, highPassAmount_ = 1.0;

        OnePoleFilter<pass> highPass1_, highPass2_, highPassFeedback_;
        OnePoleFilter<tanh> stage1_;
        OnePoleFilter<pass> stage2_, stage3_;
        OnePoleFilter<clampOne> stage4_;
    };
}
