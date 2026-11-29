// Lyserginum: GENERATE of the ARP tab without the window: a melody made by the Melody Atoms generators
// (src/melody_atoms) from the tab's settings, with VELOCITY, ACCENT and SLIDE laid over it. The ARP tab calls it for
// its GENERATE button; LyserginumTest --arps calls it to give every preset of a bank a pattern of its own.
#pragma once

#include "arp_sequencer.h"
#include "melody_atoms/MusicData.h"

namespace lyserginum::arp_generate
{
    enum Mode { kPsyArp, kArpRiff, kArpStyled, kBass, kPad, kNumModes };

    // The ARP tab's settings, as the tab shows them
    struct Request
    {
        int mode = kPsyArp;
        int key = 21;                       // a place in mg::MusicData::tonalities(): Am
        int scaleGroup = 0, scale = 0;      // a place in the scale library
        int params[4] = { 5, 4, 2, 0 };     // the mode's four settings
        bool harmonic = false;
        int chordCount = 4;
        int dynamics = 60, accents = 30, slides = 20;   // per cent
        int accentVelocity = 100;           // the synth's ACCENT VELOCITY
    };

    struct Result
    {
        std::vector<ArpSequencer::Note> notes;
        int length = 16, root = 60, patternChords = 0;
        juce::String info;                  // what the generator says about the melody, for the tab's line of text
    };

    // The scale library the generators read (data/scales.json, carried in the plugin)
    mg::MusicData& musicData();
    // Where "Natural minor" stands in the library; false when it has none
    bool naturalMinor (int& scaleGroup, int& scale);

    // false: nothing was made (no such scale, or the generator gave no notes)
    bool generate (const Request& request, juce::Random& random, Result& result);

    // The settings as the sequencer keeps them beside its pattern (ArpSequencer::setUiState)
    juce::StringPairArray uiState (const Request& request, const Result& result);
}
