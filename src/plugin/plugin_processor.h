// Lyserginum: the plugin. Notes come in from the host; the ARP tab's sequencer may stand in front (a held key becomes
// its tonic), then the player turns keys, or the step sequencer's pattern, into the circuit's lines, and the
// engine renders one voice to both channels.
#pragma once

#include "arp/arp_sequencer.h"
#include "engine/engine.h"
#include "parameters.h"
#include "presets.h"
#include "seq/player.h"

namespace lyserginum
{
    class LyserginumProcessor : public juce::AudioProcessor
    {
    public:
        LyserginumProcessor();

        void prepareToPlay (double sampleRate, int samplesPerBlock) override;
        void releaseResources() override {}
        bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override                         { return true; }
        const juce::String getName() const override             { return "Lyserginum"; }
        bool acceptsMidi() const override                       { return true; }
        bool producesMidi() const override                      { return false; }
        double getTailLengthSeconds() const override            { return 0.0; }
        int getNumPrograms() override                           { return 1; }
        int getCurrentProgram() override                        { return 0; }
        void setCurrentProgram (int) override                   {}
        const juce::String getProgramName (int) override        { return presetName; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::AudioProcessorValueTreeState& state()             { return apvts; }
        ArpSequencer& arp()                                     { return sequencer; }
        Pattern& pattern()                                      { return stepPattern; }
        Memory& memory()                                        { return store; }

        // Message thread: the memory
        SoundValues sound() const;
        void setSound (const SoundValues& values);
        void loadPreset (int index);
        void stepPreset (int delta);
        void savePreset (const juce::String& name);
        void loadPattern (int index);
        void stepPatternBy (int delta);
        void savePattern (const juce::String& name);
        void clearPattern();

        juce::String presetName { "Init" }, patternName { "Empty" };
        int presetIndex = -1, patternIndex = -1;
        // Counts up whenever a project or a saved arp was loaded: the window then reads everything anew
        std::atomic<int> stateVersion { 0 };

        // For the window's lights
        std::atomic<bool> gateLight { false }, accentLight { false }, slideLight { false };
        int currentStep() const                                 { return player.currentStep(); }
        std::atomic<int> shownTab { 0 };
        std::atomic<int> chosenStep { 0 };                      // the step the keys write to
        // PRECISION in the display's menu: 0 normal, 1 high (the fast part of the model stepped twice as often)
        std::atomic<int> precision { 0 };
        std::atomic<int> editorWidth { 0 };                     // the window's width when it was last open

        // For the checks: the engine itself
        Engine& engineForTests()                                { return engine; }

    private:
        juce::AudioProcessorValueTreeState apvts;
        ParamReader reader;
        Engine engine;
        Player player;
        ArpSequencer sequencer;
        Pattern stepPattern;
        Memory store;
        std::vector<LineEvent> events;
        int preparedPrecision = 0;
        void prepareEngine();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LyserginumProcessor)
    };
}
