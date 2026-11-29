// Lyserginum: the instrument's switches and what each does in each mode, after its owner's manual of 1982
// (docs/sequencer_303.md). The window tells it which switch went down and which came up; it writes the memory,
// tells the sequencer what was chosen (link303.h) and says which lamps are lit. Several switches are held together
// on the instrument (a pattern's key with PATTERN CLEAR, FUNCTION with STEP, PITCH MODE with a key, TAP with ACCENT):
// the window lets a switch be held by a right click.
// The window's thread only.
#pragma once

#include "link303.h"
#include "memory303.h"

#include <functional>

namespace lyserginum
{
    class Console303
    {
    public:
        enum Switch
        {
            kClear, kPitch, kFunction, kTime, kBack, kTap, kDown, kUp, kAccent, kSlide,
            kKey,                               // kKey + 0 ... 12: the keyboard, C to the C above
            kNumSwitches = kKey + 13
        };

        struct Lamps
        {
            bool key[13] = {};
            bool down = false, up = false, accent = false, slide = false, pitch = false, normal = false, time = false;
        };

        Console303 (Memory303& memory, SeqLink& link);

        // a pitch to be heard (a key written, TAP stepping through): MIDI note and accent; and its end
        std::function<void (int note, bool accent)> noteOn;
        std::function<void()> noteOff;

        void setKnobs (int mode, int track);    // the two selectors, looked at before every press and lamp
        void press (int sw);
        void release (int sw);

        Lamps lamps (bool blink) const;         // blink: the flashing lamps' phase
        juce::String status() const;            // one line for the display
        int selectedPattern() const;            // the memory position the keys now write to
        int steps() const                       { return memory_.steps (selectedPattern()); }

    private:
        enum Sub { kNormal, kPitchSub, kTimeSub };

        static int numberOfKey (int note);      // a white key's pattern number 0 ... 7, -1 for a black key
        int group() const                       { return Memory303::groupOfTrack (track_); }
        int start() const                       { return Memory303::trackStart (track_); }
        int currentBar() const;
        bool running() const                    { return link_.running.load(); }
        bool whiteHeld (int except = -1) const;
        void choose (int number);
        void chooseSection (int section);
        void sound (const Pitch& pitch);
        void patternWrite (int sw);
        void patternPlay (int sw);
        void track (int sw);
        void barDigit (int sw);

        Memory303& memory_;
        SeqLink& link_;
        int mode_ = kPatternPlay, track_ = 0;
        bool held_[kNumSwitches] = {};
        int sub_ = kNormal, place_ = 0, shownPitch_ = -1, shownStep_ = -1, stepCount_ = 0, tuneNote_ = 9;
        int barHundreds_ = 0, barDigits_ = 0;
        bool barTyped_ = false, dcPending_ = false, timeDone_ = false;
    };
}
