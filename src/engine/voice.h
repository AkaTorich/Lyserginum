// Acidum: the one voice. The slow part of the circuit (control_path) runs once per output sample; the oscillator, the
// filter and the VCA run four times as often (twice at 88.2 kHz and above) and are brought down by a filter.
// While the VCA is shut the oscillator and the filter are not computed (only the oscillator's phase moves), and once
// the envelopes have run out nothing is computed at all.
#pragma once

#include "control_path.h"
#include "diode_ladder.h"
#include "oscillator.h"

#include <vector>

namespace acidum
{
    class Voice
    {
    public:
        // oversampling 0: as calibration.h says (line::kFastRate); another number is for the checks
        void prepare (double sampleRate, int oversampling = 0);
        void reset();
        void setSettings (const Settings& settings);

        ControlPath& lines()                    { return control_; }
        const ControlPath& lines() const        { return control_; }
        const DiodeLadder& filter() const       { return ladder_; }

        void render (float* out, int numSamples);
        bool silent() const                     { return silent_; }

    private:
        double sampleRate_ = 48000.0, h_ = 1.0 / 192000.0;
        int oversampling_ = 4;
        Settings settings_;
        ControlPath control_;
        Oscillator oscillator_;
        DiodeLadder ladder_;

        std::vector<double> fir_, ring_;
        int ringPos_ = 0;
        double lastCurrent_ = 7e-6;
        int controlEvery_ = 2, controlPhase_ = 0;          // the slow part's step, in samples
        double fromCurrent_ = 7e-6, toCurrent_ = 7e-6, fromVca_ = 0, toVca_ = 0, fromPitch_ = 2, toPitch_ = 2;
        double outputGain_ = 0, g38_ = 0, s38_ = 0;
        double tuneOctaves_ = 0, fmDepth_ = 0;
        double mufflerLevel_ = 0, mufflerStep_ = 0, mufflerLow_ = 0;
        double vcaVolts_ = 0;
        int quiet_ = 0;
        bool silent_ = true;
    };
}
