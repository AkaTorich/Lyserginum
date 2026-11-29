// Lyserginum: the one voice. The TB-303's oscillator and its control circuits (the gate, both envelopes, the accent,
// the cutoff control, the slide: control_path) drive Vital's diode filter (vital/diode_filter.h), and the result goes
// through the VCA and the mixer. The slow part is stepped at about line::kSlowRate; the oscillator, the filter and
// the VCA at about line::kFastRate, and are brought down to the output's rate by a filter. While the VCA is shut the
// oscillator and the filter are not computed (only the oscillator's phase moves), and once the envelopes have run
// out nothing is computed at all.
#pragma once

#include "control_path.h"
#include "oscillator.h"
#include "vital/diode_filter.h"

#include <vector>

namespace lyserginum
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
        // the filter's cutoff for a ladder current of the control circuits, and RESONANCE's share for Vital's filter
        static double cutoffHertz (double ladderCurrent);
        static double resonancePercent (double knob);

        void render (float* out, int numSamples);
        bool silent() const                     { return silent_; }

    private:
        double sampleRate_ = 48000.0, h_ = 1.0 / 192000.0;
        int oversampling_ = 4;
        Settings settings_;
        ControlPath control_;
        Oscillator oscillator_;
        vital::DiodeFilter filter_;

        std::vector<double> fir_, ring_;
        int ringPos_ = 0;
        double lastCurrent_ = 7e-6;
        int controlEvery_ = 2, controlPhase_ = 0;          // the slow part's step, in samples
        double fromCurrent_ = 7e-6, toCurrent_ = 7e-6, fromVca_ = 0, toVca_ = 0, fromPitch_ = 2, toPitch_ = 2;
        double outputGain_ = 0, g38_ = 0, s38_ = 0;
        double tuneOctaves_ = 0;
        int quiet_ = 0;
        bool silent_ = true;
    };
}
