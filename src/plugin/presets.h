// Lyserginum: the memory. Presets hold the sound (the parameters down to Range), patterns hold the step sequencer's
// sixteen steps; the two are kept apart, so changing the sound leaves the line playing.
//   Factory banks and patterns are carried inside the plugin (data/banks/*.lyserginumbank, data/patterns/*.lyserginumpattern).
//   Your own live in Documents\Lyserginum: Banks\*.lyserginumbank (one file a bank), Patterns\*.lyserginumpattern (one a file).
// A bank file:  <LyserginumBank name="..."> <Preset name="..." category="..."> <p id="cutoff" v="0.62"/> ... </Preset> ...
// Only values that differ from the plain sound are written.
#pragma once

#include "parameters.h"
#include "seq/pattern.h"

#include <vector>

namespace lyserginum
{
    struct Preset
    {
        juce::String name, category;
        SoundValues values;
    };

    struct Bank
    {
        juce::String name;
        juce::File file;                    // empty: a factory bank
        std::vector<Preset> presets;
        bool factory() const                { return file == juce::File(); }
    };

    struct StoredPattern
    {
        juce::String name;
        juce::File file;                    // empty: a factory pattern
        juce::String xml;
    };

    juce::File dataFolder();                // Documents\Lyserginum
    SoundValues plainSound();

    std::unique_ptr<juce::XmlElement> presetToXml (const Preset& preset);
    Preset presetFromXml (const juce::XmlElement& xml);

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

        // Stores a sound under a name in the User bank (a preset of that name there is replaced); returns its index
        int savePreset (const juce::String& name, const SoundValues& values);
        // Stores the pattern as a file of that name; returns its index
        int savePattern (const juce::String& name, const Pattern& pattern);

    private:
        std::vector<Bank> banks_;
        std::vector<StoredPattern> patterns_;
    };
}
