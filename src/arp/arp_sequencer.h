/* Taken from Corpuscular (a synthesizer based on Vital by Matt Tytel, GPLv3): src/common/arp_sequencer.h.
 * Modified for Wanderer, 2026, and for Lyserginum, 2026: JUCE names spelled out, the pattern kept as XML, no modulation of its length.
 *
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

// Lyserginum: the ARP tab's sequencer. It sits in front of the synth: a held note (from the DAW, a MIDI keyboard)
// becomes the tonic and the pattern plays from it into the synth itself. In a DAW that plays it follows the host
// tempo and bar grid, otherwise it runs from the moment the note is pressed. When it is off the MIDI passes
// through untouched. The synth has one voice: of notes that sound together it plays the one its key mode picks.
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <vector>

namespace lyserginum
{
    class ArpSequencer
    {
    public:
        struct Note
        {
            int midi = 60;
            int start = 0;          // in steps (a step is a sixteenth at rate 1/16)
            int length = 1;
            int velocity = 100;     // at or above the synth's accent velocity the note is accented
            bool slide = false;     // the note is held into the next one, which then slides instead of striking
        };

        // How far a sliding note reaches past the start of the next one, in steps
        static constexpr double kSlideOverlap = 0.15;

        enum Rate { k32nd, k16thTriplet, k16th, k8thTriplet, k8th, kQuarter, kNumRates };
        static constexpr int kMaxSteps = 16 * 64;
        // Saved arps: Documents\Lyserginum\Arps\*.lyserginumarp
        static constexpr const char* kFolderName = "Arps";
        static constexpr const char* kExtension = ".lyserginumarp";
        static constexpr const char* kXmlTag = "Arp";
        static constexpr int kMaxNotes = 2048;

        static juce::String rateName (int rate);

        ArpSequencer();

        // Message thread
        void setPattern (const std::vector<Note>& notes, int length, int root);
        std::vector<Note> getNotes() const;
        int getLength() const;
        int getRoot() const;

        void setEnabled (bool enabled)      { enabled_.store (enabled); }
        bool isEnabled() const              { return enabled_.load(); }
        void setLatch (bool latch)          { latch_.store (latch); }
        bool isLatched() const              { return latch_.load(); }
        void setRate (int rate);
        int getRate() const                 { return rate_.load(); }
        void setOctave (int octave)         { octave_.store (juce::jlimit (-3, 3, octave)); }
        int getOctave() const               { return octave_.load(); }
        void setGate (float gate);
        float getGate() const               { return gate_.load(); }

        // Pattern position in steps while it sounds, -1 when silent
        float getPlayhead() const           { return playhead_.load(); }

        // Free-form settings of the ARP tab (mode, key, scale...) kept with the pattern
        void setUiState (const juce::StringPairArray& state);
        juce::StringPairArray getUiState() const;

        // The pattern with everything above, as <Arp ...>
        std::unique_ptr<juce::XmlElement> toXml() const;
        void fromXml (const juce::XmlElement& xml);

        // Message thread: the pattern as it plays (rate, gate, octave) as a standard MIDI file,
        // one track, the clip as long as the pattern
        bool writeMidiFile (const juce::File& file, const juce::String& trackName) const;
        // A MIDI file (all tracks) as a pattern on the step grid of `rate`; the length is whole bars
        static bool readMidiFile (const juce::File& file, int rate, std::vector<Note>& notes, int& length);

        // Audio thread: rewrites `midi` (note input -> generated notes, other messages kept)
        void process (juce::MidiBuffer& midi, int numSamples, double sampleRate, double bpm,
                      bool hostPlaying, double hostPpq);

    private:
        struct Event
        {
            double time;
            bool on;
            int note;
            int velocity;
            double duration;        // note ons: how long the note sounds, in steps
        };

        struct PendingOff
        {
            int note;
            double time;
        };

        void rebuildSchedule();
        void flush (juce::MidiBuffer& out, int sample);
        static double rateFactor (int rate);

        mutable juce::CriticalSection lock_;
        std::vector<Note> notes_;
        std::vector<Event> schedule_;
        int length_;
        int root_;
        juce::StringPairArray uiState_;

        std::atomic<bool> enabled_;
        std::atomic<bool> latch_;
        std::atomic<int> rate_;
        std::atomic<int> octave_;
        std::atomic<float> gate_;
        std::atomic<float> playhead_;
        std::atomic<bool> patternChanged_;

        // Audio thread state
        juce::MidiBuffer output_;
        std::vector<int> held_;
        int latchedTonic_;
        int previousTranspose_;
        bool wasActive_;
        bool wasEnabled_;
        double freePosition_;
        double expectedHostPosition_;
        std::vector<PendingOff> pendingOffs_;
        bool activeNotes_[128];
    };
}
