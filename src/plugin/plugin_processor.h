// Lyserginum: the plugin. Notes come in from the host; the ARP tab's sequencer may stand in front (a held key becomes
// its tonic), then the player turns keys, or the step sequencer's pattern, into the circuit's lines, and the
// engine renders one voice to both channels. The PRESETS tab (Code\Libraries\PresetMenu) shows the memory of presets.
#pragma once

#include "engine/engine.h"
#include "parameters.h"
#include "presets.h"
#include "seq/console303.h"
#include "seq/player.h"

#include "arpeggiator/arp_sequencer.h"
#include "presetmenu/preset_host.h"

namespace lyserginum
{
    using arpeggiator::ArpSequencer;

    class LyserginumProcessor : public juce::AudioProcessor,
                                public presetmenu::Host,
                                private presetmenu::BankMemory::Listener
    {
    public:
        LyserginumProcessor();
        ~LyserginumProcessor() override;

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
        const juce::String getProgramName (int) override        { return soundName; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::AudioProcessorValueTreeState& state()             { return apvts; }
        ArpSequencer& arp()                                     { return sequencer; }
        Memory303& memory303()                                  { return bassMemory; }
        SeqLink& link()                                         { return seqLink; }
        Console303& console()                                   { return panel; }

        // Message thread: the presets. The place in use in the row of all banks (-1: none); a preset onto the panel,
        // the panel into a place, a sound from a file, the plain sound (presetmenu::Host: the PRESETS tab)
        LyserginumMemory& memory() override                     { return *store; }
        int presetNumber() const override                       { return presetIndex; }
        juce::String presetName() const override                { return soundName; }
        void loadPreset (int index) override;
        void storePreset (int index) override;
        int storeNewPreset (int bank) override;
        Preset panelSound() const override;
        void applySound (const Preset& sound) override;
        void initSound() override;
        void say (const juce::String& text) override;

        SoundValues sound() const;
        void setSound (const SoundValues& values);
        void stepPreset (int delta);
        // Save Preset As... in the display's menu: into the User bank (a preset of that name there is replaced)
        void savePreset (const juce::String& name);

        // Message thread: the step sequencer's patterns kept as files
        const std::vector<StoredPattern>& patterns() const      { return patternStore.patterns(); }
        void reloadPatterns()                                   { patternStore.reload(); }
        void loadPattern (int index);
        void stepPatternBy (int delta);
        void savePattern (const juce::String& name);

        juce::String soundName { "Init" }, patternName { "Empty" };
        int presetIndex = -1, patternIndex = -1;
        // A short message of the PRESETS tab ("Bank saved") and a count raised with each one: the window shows it
        juce::String message;
        int messages = 0;
        // Counts up whenever a project or a saved arp was loaded: the window then reads everything anew
        std::atomic<int> stateVersion { 0 };

        // For the window's lights
        std::atomic<bool> gateLight { false }, accentLight { false }, slideLight { false };
        int currentStep() const                                 { return seqLink.playingStep.load (std::memory_order_relaxed); }
        std::atomic<int> shownTab { 0 };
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
        Memory303 bassMemory;
        SeqLink seqLink;
        Console303 panel { bassMemory, seqLink };
        juce::SharedResourcePointer<LyserginumMemory> store;
        PatternStore patternStore;
        std::vector<LineEvent> events;
        std::vector<Player::Click> clicks;
        // a pitch the panel's keys sound (the window's thread asks, the audio thread plays)
        std::atomic<int> previewNote { -1 }, previewSerial { 0 };
        std::atomic<bool> previewAccent { false };
        int previewSeen = 0, previewSounding = -1;
        // the metronome's tick
        double clickPhase = 0.0, clickStep = 0.0, clickLevel = 0.0;
        int preparedPrecision = 0;
        void prepareEngine();
        void putOnPanel (const Preset& preset);
        void placesMoved (int at, int by) override;         // presets were added or taken out before the place in use

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LyserginumProcessor)
    };
}
