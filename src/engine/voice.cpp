#include "voice.h"

#include "calibration.h"

namespace acidum
{
    using namespace part;

    namespace
    {
        constexpr double kInv2Vt = 1.0 / (2.0 * kVt);
        constexpr double kPi = 3.14159265358979323846;
        // IC15's output node sees (R127 + R129) || R128
        constexpr double kOtaLoad = (kR127 + kR129) * kR128 / (kR127 + kR129 + kR128);
        // TUNING: VR2 (0 ... 5.333 V) through R118 against R106 + the WIDTH trimmer at the exponential converter
        constexpr double kTuneOctavesPerVolt = (kR106 + fit::kTM5Set) / kR118;
        // the mixer's rest: Q34's emitter less the drop in R153 of its collector current (a junction's worth across R154)
        constexpr double kMixerFall = (kVref - 0.6) - 0.6 / kR154 * kR153;
        constexpr double kMixerRise = (kVcc - kVceSat) - kMixerFall;
        constexpr double kMixerKnee = 0.2;                 // volts over which a transistor's end stop comes on
        constexpr double kSleepCurrent = 1e-11;            // a VCA control current under this is a shut VCA
        constexpr int kSleepAfter = 64;                    // samples of a shut VCA before the filter stops

        // how many steps of about `rate` fit in a sample (upwards for the fast part, downwards for the slow one)
        int stepsFor (double sampleRate, double rate, bool fast)
        {
            const double ratio = fast ? rate / sampleRate : sampleRate / rate;
            return std::max (1, (int) (ratio + 0.5));
        }
    }

    void Voice::prepare (double sampleRate, int oversampling)
    {
        sampleRate_ = sampleRate;
        // the fast part of the circuit is stepped at about line::kFastRate, the slow part at about line::kSlowRate
        oversampling_ = oversampling > 0 ? oversampling : stepsFor (sampleRate, line::kFastRate, true);
        controlEvery_ = stepsFor (sampleRate, line::kSlowRate, false);
        controlPhase_ = 0;
        h_ = 1.0 / (sampleRate * oversampling_);
        control_.prepare (sampleRate / controlEvery_);
        ladder_.prepare (h_);

        // the filter that brings the rate down: a windowed sinc, cutoff at 0.45 of the output rate
        const int n = oversampling_ > 1 ? 16 * oversampling_ + 1 : 1;
        fir_.assign ((size_t) n, 0.0);
        ring_.assign ((size_t) n, 0.0);
        const double fc = 0.45 / oversampling_;
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double m = i - (n - 1) / 2.0;
            const double sinc = m == 0.0 ? 2.0 * fc : std::sin (2.0 * kPi * fc * m) / (kPi * m);
            const double w = 0.42 - 0.5 * std::cos (2.0 * kPi * i / (n - 1)) + 0.08 * std::cos (4.0 * kPi * i / (n - 1));
            fir_[(size_t) i] = sinc * w;
            sum += sinc * w;
        }
        for (auto& c : fir_)
            c /= sum;
        if (n == 1)
            fir_[0] = 1.0;

        const double gh = (1.0 / sampleRate) / (2.0 * kC38 * kVR8);
        g38_ = gh / (1.0 + gh);
        mufflerStep_ = 1.0 - std::exp (-2.0 * kPi * mod::kMufflerSplitHz * h_);
        setSettings (settings_);
        reset();
    }

    void Voice::reset()
    {
        control_.reset();
        oscillator_.reset();
        ladder_.reset();
        std::fill (ring_.begin(), ring_.end(), 0.0);
        ringPos_ = 0;
        lastCurrent_ = fromCurrent_ = toCurrent_ = control_.ladderCurrent();
        fromVca_ = toVca_ = 0.0;
        fromPitch_ = toPitch_ = control_.pitchVolts();
        controlPhase_ = 0;
        s38_ = 0.0;
        mufflerLow_ = 0.0;
        vcaVolts_ = 0.0;
        quiet_ = 0;
        silent_ = true;
    }

    void Voice::setSettings (const Settings& s)
    {
        settings_ = s;
        control_.setSettings (s);

        double scale;                             // OVERDRIVE: nothing ... stock ... 66.6 times stock
        if (s.overdrive <= mod::kOverdriveStock)
            scale = s.overdrive / mod::kOverdriveStock;
        else
            scale = std::pow (mod::kOverdriveMax, (s.overdrive - mod::kOverdriveStock) / (1.0 - mod::kOverdriveStock));
        ladder_.setLoop (scale, s.hiResonance ? mod::kHiResonance : 1.0);
        ladder_.setResonance (s.resonance);

        // VOLUME's wiper feeds the mixer through R155; the mixer's gain is its feedback R153 over that path
        const double wiper = taperA (s.volume, fit::kTaperA);
        outputGain_ = wiper * kR153 / (kR155 + wiper * (1.0 - wiper) * kVR8);
        tuneOctaves_ = (s.tune - 0.5) * kVref * kTuneOctavesPerVolt;
        fmDepth_ = s.filterFm * mod::kFmOctavesPerVolt * std::log (2.0);
        mufflerLevel_ = s.muffler == 1 ? mod::kMufflerSoftVolts : s.muffler == 2 ? mod::kMufflerHardVolts : 0.0;
    }

    void Voice::render (float* out, int numSamples)
    {
        const int os = oversampling_, taps = (int) fir_.size();

        // nothing sounds and nothing moves: leave the block empty, only the oscillator keeps its time
        if (silent_ && control_.settled())
        {
            std::fill (out, out + numSamples, 0.0f);
            const double f = fit::kLowC * std::exp2 (control_.pitchVolts() - 2.0 + tuneOctaves_);
            oscillator_.skip (f, numSamples / sampleRate_);
            return;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            // the slow part of the circuit moves once in a few samples; between its steps its three outputs (the
            // ladder's current, the VCA's current, the pitch) go in straight lines
            if (controlPhase_ == 0)
            {
                fromCurrent_ = toCurrent_;
                fromVca_ = toVca_;
                fromPitch_ = toPitch_;
                control_.step();
                toCurrent_ = control_.ladderCurrent();
                toVca_ = control_.vcaCurrent();
                toPitch_ = control_.pitchVolts();
            }
            controlPhase_ = controlPhase_ + 1 == controlEvery_ ? 0 : controlPhase_ + 1;
            const double along = controlPhase_ == 0 ? 1.0 : (double) controlPhase_ / controlEvery_;
            const double i0 = lastCurrent_;
            const double i1 = fromCurrent_ + (toCurrent_ - fromCurrent_) * along;
            const double ia = fromVca_ + (toVca_ - fromVca_) * along;
            lastCurrent_ = i1;
            const double f = fit::kLowC * fastExp ((fromPitch_ + (toPitch_ - fromPitch_) * along - 2.0 + tuneOctaves_) * 0.6931471805599453);

            // the filter is kept running from the moment a gate is asked for (about 5 ms before the VCA opens), so
            // that it has settled when the sound begins; it stops only when the VCA has shut and no gate is on
            quiet_ = (ia < kSleepCurrent && ! control_.gate()) ? std::min (quiet_ + 1, 1 << 20) : 0;
            if (quiet_ > kSleepAfter)
            {
                // the VCA is shut: the filter's output cannot be heard, so it is not computed
                oscillator_.skip (f, 1.0 / sampleRate_);
                for (int s = 0; s < os; ++s)
                {
                    ring_[(size_t) ringPos_] = 0.0;
                    ringPos_ = ringPos_ + 1 == taps ? 0 : ringPos_ + 1;
                }
                vcaVolts_ = 0.0;
            }
            else
            {
                for (int s = 1; s <= os; ++s)
                {
                    double current = i0 + (i1 - i0) * ((double) s / os);
                    if (fmDepth_ > 0.0)           // FILTER FM: the VCA's output moves the cutoff
                        current = std::min (current * fastExp (std::clamp (fmDepth_ * vcaVolts_, -4.0, 4.0)), mod::kMaxLadderCurrent);
                    ladder_.step (oscillator_.step (f, h_, settings_.square), current);
                    // IC15: its control current times tanh of its input, into the load at its output
                    double v = ia * kOtaLoad * fastTanh (ladder_.vcaInput() * kInv2Vt);
                    if (mufflerLevel_ > 0.0)      // MUFFLER: what is above the bass is clipped softly
                    {
                        mufflerLow_ += (v - mufflerLow_) * mufflerStep_;
                        v = mufflerLow_ + mufflerLevel_ * fastTanh ((v - mufflerLow_) / mufflerLevel_);
                    }
                    vcaVolts_ = v;
                    ring_[(size_t) ringPos_] = v;
                    ringPos_ = ringPos_ + 1 == taps ? 0 : ringPos_ + 1;
                }
            }

            double acc = 0.0;
            if (quiet_ <= kSleepAfter + taps)
                for (int j = 0, p = ringPos_; j < taps; ++j)
                {
                    acc += fir_[(size_t) j] * ring_[(size_t) p];
                    p = p + 1 == taps ? 0 : p + 1;
                }

            // C38 into VOLUME, then the mixer
            const double vv = (acc - s38_) * g38_;
            const double lp = vv + s38_;
            s38_ = lp + vv;
            double y = (acc - lp) * outputGain_;
            // the mixer's output rests where Q34's emitter (a junction under the 5.333 V reference) less the drop of
            // its collector current in R153 puts it, about 4 V: it can fall to nought and rise to the rail, no further
            if (y < -kMixerFall + kMixerKnee)
                y = -kMixerFall + kMixerKnee * (1.0 + fastTanh ((y + kMixerFall - kMixerKnee) / kMixerKnee));
            else if (y > kMixerRise - kMixerKnee)
                y = kMixerRise - kMixerKnee * (1.0 - fastTanh ((y - kMixerRise + kMixerKnee) / kMixerKnee));
            // the plugin's line level (calibration.h, line::), and full scale never passed
            y /= line::kFullScaleVolts;
            const double al = std::abs (y);
            if (al > 0.9)
                y = (y < 0.0 ? -1.0 : 1.0) * (0.9 + 0.1 * fastTanh ((al - 0.9) / 0.1));
            out[i] = (float) y;
        }

        silent_ = quiet_ > kSleepAfter + taps && std::abs (s38_) < 1e-9;
        if (silent_)
            s38_ = 0.0;
    }
}
