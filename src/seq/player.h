// Lyserginum: what plays the voice. It turns either the keys (notes from the DAW, a keyboard or the ARP tab) or the
// step sequencer's pattern into the four lines the circuit knows: gate, accent, slide and the pitch voltage.
//
// Keys (RUN off): a note pressed while another is held does not strike again, it slides (the SLIDE line goes on and
// the pitch glides); a note struck at or above the accent velocity is accented.
// Step sequencer (RUN on): the lines move as the instrument's own sequencer moves them. A step is six clock pulses
// long and its gate is high for three and a half; a step with slide keeps the gate high into the next step, and the
// SLIDE line is on during that next step. A key pressed while it runs moves the pattern (middle C: as written).
#pragma once

#include "engine/engine.h"
#include "pattern.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <vector>

namespace lyserginum
{
    class Player
    {
    public:
        struct Clock
        {
            bool hostHasPosition = false, hostPlaying = false;
            double hostPpq = 0.0, hostBpm = 120.0;
            bool internal = false;          // SYNC INT: run from the plugin's own tempo
            double internalBpm = 125.0;
        };

        void prepare (double sampleRate);
        void reset();

        // Appends this block's line events, in order
        void process (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, bool run, int accentVelocity,
                      const Pattern& pattern, std::vector<LineEvent>& events);

        // The step that sounds (for the running light), -1 when the sequencer stands
        int currentStep() const                 { return currentStep_.load (std::memory_order_relaxed); }

        static double voltsOf (double midiNote) { return 2.0 + (midiNote - 36.0) / 12.0; }

    private:
        void keys (const juce::MidiBuffer& midi, int accentVelocity, std::vector<LineEvent>& events);
        void sequence (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, const Pattern& pattern,
                       std::vector<LineEvent>& events);
        void release (int offset, std::vector<LineEvent>& events);

        double sampleRate_ = 48000.0;
        std::vector<int> held_;
        double bend_ = 0.0;
        int sounding_ = -1;
        bool gate_ = false;

        bool wasRunning_ = false, wasMoving_ = false, previousSlide_ = false;
        double position_ = 0.0, expectedPpq_ = -1e9;
        int transpose_ = 0;
        std::atomic<int> currentStep_ { -1 };
    };
}
