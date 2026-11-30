#include "parameters.h"

namespace lyserginum
{
    namespace
    {
        const ParamInfo kInfo[kNumParams] = {
           #define LYSERGINUM_PARAM(Name, id, lo, hi, def, kind, shown, choices) { id, (float) lo, (float) hi, (float) def, kind, shown, choices },
           #include "param_list.h"
           #undef LYSERGINUM_PARAM
        };
    }

    const ParamInfo& info (int param)           { return kInfo[juce::jlimit (0, (int) kNumParams - 1, param)]; }
    juce::String paramId (int param)            { return info (param).id; }
    bool storedInPreset (int param)             { return param != kRun; }

    juce::StringArray choicesOf (int param)
    {
        return juce::StringArray::fromTokens (info (param).choices, "|", "");
    }

    juce::String valueText (int param, float value)
    {
        const auto& p = info (param);
        if (p.kind == kSwitch)
        {
            const auto names = choicesOf (param);
            return names[juce::jlimit (0, names.size() - 1, juce::roundToInt (value))];
        }
        if (param == kTempo)
            return juce::String (value, 1) + " BPM";
        if (p.kind == kNumber)
            return juce::String (juce::roundToInt (value));
        return juce::String (value * 10.0f, 1);         // a knob's scale: 0 ... 10
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& p = kInfo[i];
            const juce::ParameterID id (p.id, 1);
            if (p.kind == kSwitch)
                layout.add (std::make_unique<juce::AudioParameterChoice> (id, p.shown, choicesOf (i), juce::roundToInt (p.initial)));
            else
            {
                const float step = p.kind == kNumber && i != kTempo ? 1.0f : 0.0f;
                layout.add (std::make_unique<juce::AudioParameterFloat> (id, p.shown,
                    juce::NormalisableRange<float> (p.minimum, p.maximum, step), p.initial,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                        [i] (float value, int) { return valueText (i, value); })));
            }
        }
        return layout;
    }

    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value)
    {
        if (auto* p = state.getParameter (paramId (param)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }

    void ParamReader::attach (juce::AudioProcessorValueTreeState& state)
    {
        for (int i = 0; i < kNumParams; ++i)
            raw_[(size_t) i] = state.getRawParameterValue (paramId (i));
    }

    Settings ParamReader::settings() const
    {
        Settings s;
        s.tune = get (kTune);
        s.cutoff = get (kCutoff);
        s.resonance = get (kResonance);
        s.envMod = get (kEnvMod);
        s.decay = get (kDecay);
        s.accent = get (kAccent);
        s.volume = get (kVolume);
        s.square = get (kWave) > 0.5f;
        return s;
    }
}
