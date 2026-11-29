// Lyserginum: what plays the voice. It turns either the keys (notes from the DAW, a keyboard or the ARP tab) or the
// instrument's own sequencer into the four lines the circuit knows: gate, accent, slide and the pitch voltage.
//
// Keys (RUN off): a note pressed while another is held does not strike again, it slides (the SLIDE line goes on and
// the pitch glides); a note struck at or above the accent velocity is accented.
// Sequencer (RUN on): measure after measure, as the MODE selector says (docs/sequencer_303.md): the chosen pattern
// or chain of patterns over and over (PATTERN PLAY, PATTERN WRITE), the track's measures up to its D.C. (TRACK PLAY),
// or the measure the panel stands at (TRACK WRITE). What the panel asks for begins with the next measure. A step is
// six clock pulses long and its gate is high for three and a half; a step with slide keeps the gate high into the
// next step, and the SLIDE line is on during that next step. A key pressed while it runs moves the pattern (middle
// C: as written).
#pragma once

#include "engine/engine.h"
#include "link303.h"
#include "memory303.h"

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

        // A tick of the metronome that sounds while the time is tapped
        struct Click
        {
            int offset = 0;
            bool low = false;               // the measure's first
        };

        void prepare (double sampleRate);
        void reset();

        // Appends this block's line events, in order
        void process (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, bool run, int accentVelocity,
                      Memory303& memory, SeqLink& link, int mode, int track, std::vector<LineEvent>& events,
                      std::vector<Click>& clicks);

        static double voltsOf (double midiNote) { return 2.0 + (midiNote - 36.0) / 12.0; }

    private:
        void keys (const juce::MidiBuffer& midi, int accentVelocity, std::vector<LineEvent>& events);
        void sequence (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, Memory303& memory, SeqLink& link,
                       int mode, int track, std::vector<LineEvent>& events, std::vector<Click>& clicks);
        void nextMeasure (bool first, Memory303& memory, SeqLink& link, int mode, int track);
        void release (int offset, std::vector<LineEvent>& events);

        double sampleRate_ = 48000.0;
        std::vector<int> held_;
        double bend_ = 0.0;
        int sounding_ = -1;
        bool gate_ = false;

        bool wasRunning_ = false, wasMoving_ = false, previousSlide_ = false;
        double position_ = 0.0, expectedPpq_ = -1e9, measureStart_ = 0.0;
        int transpose_ = 0;

        // the measure that plays and where it came from
        Memory303::Measure measure_;
        int pattern_ = -1, shift_ = 0, bar_ = -1, pieceTrack_ = 0;
        int section_ = 0, first_ = 0, last_ = 0, at_ = 0, chosenSeen_ = -1, dsSeen_ = 0;
        // tapping the time
        int tapSeen_ = 0, lastTapStep_ = -1;
    };
}
