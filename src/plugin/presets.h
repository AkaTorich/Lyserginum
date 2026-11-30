// Lyserginum: the memory. Presets hold the sound (the parameters down to Range), patterns hold the step sequencer's
// sixteen steps; the two are kept apart, so changing the sound leaves the line playing.
//   Presets: the memory of Code\Libraries\PresetMenu that the synths of the line share. The sixteen factory banks
//   (data/banks of the project) are carried inside the plugin and written to Documents\Lyserginum\Banks when their
//   files are missing or come from an older issue; the player's banks are the other files there, the User bank among
//   them (Save Preset As... stores there). A preset also keeps the ARP tab's pattern that goes with the sound (<Arp>,
//   without its ON and LATCH).
//   Patterns: Documents\Lyserginum\Patterns\*.lyserginumpattern, one a file; the factory ones are copied there from
//   data/patterns of the project.
// A bank file:  <LyserginumBank name="..." factory="..." edited="0"> <Preset name="..." category="...">
//               <p id="cutoff" v="0.62"/> ... <Arp .../> </Preset> ...
// Only values that differ from the plain sound are written.
#pragma once

#include "parameters.h"
#include "seq/pattern.h"

#include "presetmenu/bank_memory.h"

#include <vector>

namespace lyserginum
{
    using presetmenu::Preset;

    juce::File dataFolder();                // Documents\Lyserginum
    SoundValues plainSound();
    SoundValues soundOf (const Preset& preset);
    std::vector<float> valuesOf (const SoundValues& values);

    // An <Arp> element as a preset keeps it: one line of text, without ON and LATCH (those stay as the player has them)
    juce::String arpForPreset (const juce::XmlElement& arp);

    // How Lyserginum keeps its presets: the sound's parameters by their ids, the files' names, <Arp> beside the values
    presetmenu::Format memoryFormat();
    const presetmenu::FileForm& fileForm();

    // A preset as XML and back (the checks and the tools read and write bank files with them)
    std::unique_ptr<juce::XmlElement> presetToXml (const Preset& preset);
    Preset presetFromXml (const juce::XmlElement& xml);

    // One memory of presets for every copy of the plugin (a juce::SharedResourcePointer); the window's thread only
    class LyserginumMemory : public presetmenu::BankMemory
    {
    public:
        static constexpr const char* kUserBank = "User";

        LyserginumMemory();

        // The User bank's number; made when there is none
        int userBank();
    };

    struct StoredPattern
    {
        juce::String name;
        juce::File file;
        juce::String xml;
    };

    // The step sequencer's patterns kept as files; message thread only
    class PatternStore
    {
    public:
        PatternStore();
        void reload();

        const std::vector<StoredPattern>& patterns() const  { return patterns_; }
        // Stores the pattern as a file of that name; returns its index
        int savePattern (const juce::String& name, const Pattern& pattern);

    private:
        std::vector<StoredPattern> patterns_;
    };
}
