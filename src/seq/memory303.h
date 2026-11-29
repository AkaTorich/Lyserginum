// Lyserginum: the instrument's memory, as its owner's manual of 1982 describes it (docs/sequencer_303.md).
// 64 patterns: 4 groups x sections A, B x 8. A pattern keeps its pitches in the order they are played (each with
// transpose down or up, accent, slide) apart from its time (for every step: a note begins, the note goes on, rest),
// its step number (1 ... 16) and step mode (4 steps to a beat, or 3 for triplets). A step that begins a note takes
// the next pitch of the list.
// 7 tracks of 64 measures, kept as one row of 448: a piece longer than 64 measures runs on into the next tracks
// (256 at most). A measure holds a pattern of the piece's group and a shift (0 ... 12 semitones up); a piece has one
// D.C. measure (its last) and one segno measure.
// The window writes and the audio thread reads, so every word is atomic.
#pragma once

#include "pattern.h"

#include <array>

namespace lyserginum
{
    struct Pitch
    {
        int note = 0;                   // 0 ... 12 semitones above C
        int octave = 0;                 // -1 transpose down, +1 up
        bool accent = false, slide = false;

        juce::uint32 packed() const
        {
            return (juce::uint32) juce::jlimit (0, 12, note) | ((juce::uint32) (juce::jlimit (-1, 1, octave) + 1) << 4)
                | ((juce::uint32) accent << 6) | ((juce::uint32) slide << 7);
        }

        static Pitch unpacked (juce::uint32 p)
        {
            Pitch pitch;
            pitch.note = juce::jlimit (0, 12, (int) (p & 15u));
            pitch.octave = juce::jlimit (-1, 1, (int) ((p >> 4) & 3u) - 1);
            pitch.accent = ((p >> 6) & 1u) != 0;
            pitch.slide = ((p >> 7) & 1u) != 0;
            return pitch;
        }
    };

    struct Bar
    {
        int pattern = -1;               // 0 ... 15 in the piece's group (section * 8 + key), -1: nothing written
        int shift = 0;                  // 0 ... 12
    };

    class Memory303
    {
    public:
        static constexpr int kGroups = 4, kKeys = 8, kPatterns = 64, kPlaces = 16;
        static constexpr int kTracks = 7, kBarsPerTrack = 64, kBars = kTracks * kBarsPerTrack, kMaxPiece = 256;
        static constexpr const char* kXmlTag = "Memory303";

        static int patternOf (int group, int section, int key)  { return (group * 2 + section) * kKeys + key; }
        // TRACK / PATT. GROUP: tracks 1, 2 use group I, 3, 4 group II, 5, 6 group III, 7 group IV
        static int groupOfTrack (int track)                     { return track < 2 ? 0 : track < 4 ? 1 : track < 6 ? 2 : 3; }
        static int trackStart (int track)                       { return juce::jlimit (0, kTracks - 1, track) * kBarsPerTrack; }
        static int trackEnd (int track)                         { return juce::jmin (kBars, trackStart (track) + kMaxPiece); }

        Memory303();

        Pitch pitch (int pattern, int place) const;
        void setPitch (int pattern, int place, const Pitch& pitch);
        int time (int pattern, int step) const;                 // Step::kNote, kTie, kRest
        void setTime (int pattern, int step, int sign);
        int steps (int pattern) const;
        bool triplet (int pattern) const;
        void setSteps (int pattern, int steps);
        void setTriplet (int pattern, bool triplet);
        void clear (int pattern);                               // PATTERN CLEAR: rests, 16 steps, 4 to a beat
        void clearTime (int pattern);

        Bar bar (int index) const;
        void setBar (int index, const Bar& bar);
        int dc (int track) const                                { return dc_[(size_t) juce::jlimit (0, kTracks - 1, track)].load(); }
        void setDc (int track, int bar)                         { dc_[(size_t) juce::jlimit (0, kTracks - 1, track)].store (bar); }
        int segno (int track) const                             { return segno_[(size_t) juce::jlimit (0, kTracks - 1, track)].load(); }
        void setSegno (int track, int bar)                      { segno_[(size_t) juce::jlimit (0, kTracks - 1, track)].store (bar); }
        // The last measure of the piece that begins at this track: its D.C., or else the last one written
        int lastBar (int track) const;
        void deleteBar (int track, int at);                     // DEL: the measures after it move up
        void insertBar (int track, int at);                     // INS: the measure is doubled, the rest move down

        // One measure as it plays: a step a sixteenth (or a third of a beat), each a note with its pitch, a tie or
        // a rest; a pitch's slide sits on the last step of its note
        struct Measure
        {
            Step steps[kPlaces];
            int count = kPlaces;
            bool triplet = false;
        };
        void compile (int pattern, Measure& out) const;         // pattern -1: a measure of rests

        // The pattern files (seq/pattern.h, one step a line) to and from a memory position
        void fromPattern (int pattern, const Pattern& steps);
        void toPattern (int pattern, Pattern& steps) const;

        std::unique_ptr<juce::XmlElement> toXml() const;
        void fromXml (const juce::XmlElement& xml);

    private:
        static constexpr juce::uint32 kAllRests = 0xaaaaaaaau, kPlainMeta = 15u;
        std::array<std::atomic<juce::uint32>, kPatterns * kPlaces> pitches_;
        std::array<std::atomic<juce::uint32>, kPatterns> times_, meta_;
        std::array<std::atomic<juce::uint32>, kBars> bars_;
        std::array<std::atomic<int>, kTracks> dc_, segno_;
    };
}
