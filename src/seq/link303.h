// Lyserginum: what the panel's switches tell the sequencer (the window's thread) and what the sequencer tells the
// lamps (the audio thread). Everything is a plain atomic number; the sequencer reads the panel's wishes at the
// start of a measure, as the instrument does.
#pragma once

#include <atomic>

namespace lyserginum
{
    // The MODE selector's positions, in the order the parameter lists them
    enum SeqMode { kTrackWrite, kTrackPlay, kPatternPlay, kPatternWrite };

    struct SeqLink
    {
        // the pattern chosen on the keys: section (A 0, B 1), the first and last key of a chain, the shift
        std::atomic<int> section { 0 }, first { 0 }, last { 0 }, shift { 0 };
        std::atomic<int> chosenSerial { 0 }, shiftSerial { 0 };     // counted up at every choice
        std::atomic<int> bar { -1 };                                // the track's measure the panel stands at, -1: its first
        std::atomic<bool> audition { false };                       // TRACK WRITE: a pattern was chosen for this measure
        std::atomic<int> dsSerial { 0 };                            // TRACK PLAY: D.S. pressed
        // PATTERN WRITE, running: the time is being tapped
        std::atomic<bool> tapArmed { false }, sustain { false }, recording { false };
        std::atomic<int> tapDowns { 0 }, tapUps { 0 };

        // what plays
        std::atomic<bool> running { false };
        std::atomic<int> playingBar { -1 }, playingPattern { -1 }, playingShift { 0 }, playingStep { -1 }, playingCount { 16 };
    };
}
