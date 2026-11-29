// Lyserginum: the memory. Presets hold the sound (the parameters down to Range), patterns hold the step sequencer's
// sixteen steps; the two are kept apart, so changing the sound leaves the line playing.
//   The plugin carries none of them: all live in Documents\Lyserginum as files, Banks\*.lyserginumbank (one file a
//   bank) and Patterns\*.lyserginumpattern (one a file). The factory ones are copied there from data/banks and
//   data/patterns of the project; the plugin's own sound without any file is the Init preset (param_list.h).
// A bank file:  <LyserginumBank name="..."> <Preset name="..." category="..."> <p id="cutoff" v="0.62"/> ...
//               <Arp .../> </Preset> ...
// Only values that differ from the plain sound are written. <Arp> is the ARP tab's pattern that goes with the sound.
#pragma once

#include "parameters.h"
#include "arp/arp_sequencer.h"
#include "seq/pattern.h"

#include <vector>

namespace lyserginum
{
    struct Preset
    {
        juce::String name, category;
        SoundValues values;
        // The ARP tab's pattern kept with the sound, as the text of an <Arp> element (ArpSequencer::toXml) without
        // its ON and LATCH; empty: the preset has none and leaves the pattern that is there
        juce::String arp;
    };

    struct Bank
    {
        juce::String name;
        juce::File file;
        std::vector<Preset> presets;
    };

    struct StoredPattern
    {
        juce::String name;
        juce::File file;
        juce::String xml;
    };

    juce::File dataFolder();                // Documents\Lyserginum
    SoundValues plainSound();

    std::unique_ptr<juce::XmlElement> presetToXml (const Preset& preset);
    Preset presetFromXml (const juce::XmlElement& xml);
    // An <Arp> element as a preset keeps it: one line of text, without ON and LATCH (those stay as the player has them)
    juce::String arpForPreset (const juce::XmlElement& arp);

    // Message thread only
    class Memory
    {
    public:
        static constexpr const char* kBankExtension = ".lyserginumbank";
        static constexpr const char* kUserBank = "User";

        Memory();
        void reload();

        const std::vector<Bank>& banks() const              { return banks_; }
        const std::vector<StoredPattern>& patterns() const  { return patterns_; }

        // All presets of all banks in one row, for stepping through them
        int presetCount() const;
        const Preset* presetAt (int index) const;
        int indexOf (int bank, int preset) const;

        // Stores a sound and the ARP tab's pattern under a name in the User bank (a preset of that name there is
        // replaced); returns its index
        int savePreset (const juce::String& name, const SoundValues& values, const juce::String& arp);
        // Stores the pattern as a file of that name; returns its index
        int savePattern (const juce::String& name, const Pattern& pattern);

    private:
        std::vector<Bank> banks_;
        std::vector<StoredPattern> patterns_;
    };
}
