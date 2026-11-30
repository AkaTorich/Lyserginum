// Lyserginum: the host's parameters, made from param_list.h, and how the audio thread reads them.
#pragma once

#include "engine/settings.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace lyserginum
{
    enum ParamKind { kKnob, kSwitch, kNumber };

    enum Param
    {
       #define LYSERGINUM_PARAM(Name, id, lo, hi, def, kind, shown, choices) k##Name,
       #include "param_list.h"
       #undef LYSERGINUM_PARAM
        kNumParams,
        kNumSoundParams = kNumParams            // what a preset holds: every parameter but those storedInPreset leaves out
    };

    // Whether a preset keeps the parameter: the sound and the step sequencer's settings (TEMPO, SYNC, ACCENT VELOCITY,
    // the mode, the track) - everything but RUN, which starts and stops it
    bool storedInPreset (int param);

    struct ParamInfo
    {
        const char* id;
        float minimum, maximum, initial;
        ParamKind kind;
        const char* shown;
        const char* choices;
    };

    const ParamInfo& info (int param);
    juce::String paramId (int param);
    juce::StringArray choicesOf (int param);
    // The value as the display shows it while a knob is turned
    juce::String valueText (int param, float value);

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Sets a parameter from the window, as one gesture
    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value);

    using SoundValues = std::array<float, kNumSoundParams>;

    // The audio thread's view of the parameters: the atomics are looked up once
    class ParamReader
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& state);
        float get (int param) const             { return raw_[(size_t) param]->load (std::memory_order_relaxed); }
        Settings settings() const;

    private:
        std::array<std::atomic<float>*, kNumParams> raw_ {};
    };
}
