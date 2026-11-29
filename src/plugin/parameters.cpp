#include "parameters.h"

#include "engine/calibration.h"
#include "engine/parts.h"

namespace acidum
{
    namespace
    {
        const ParamInfo kInfo[kNumParams] = {
           #define ACIDUM_PARAM(Name, id, lo, hi, def, kind, shown, choices) { id, (float) lo, (float) hi, (float) def, kind, shown, choices },
           #include "param_list.h"
           #undef ACIDUM_PARAM
        };
    }

    const ParamInfo& info (int param)           { return kInfo[juce::jlimit (0, (int) kNumParams - 1, param)]; }
    juce::String paramId (int param)            { return info (param).id; }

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

        switch (param)
        {
            case kOverdrive:
            {
                const double x = value;
                const double gain = x <= mod::kOverdriveStock ? x / mod::kOverdriveStock
                    : std::pow (mod::kOverdriveMax, (x - mod::kOverdriveStock) / (1.0 - mod::kOverdriveStock));
                return "x" + juce::String (gain, gain < 10.0 ? 2 : 1);
            }
            case kSlideTime:
            {
                // the time to come within a twentieth of the new pitch: three time constants
                const double tau = (part::kRslide + mod::kSlidePot * value) * part::kC35;
                return juce::String (juce::roundToInt (tau * 3000.0)) + " ms";
            }
            case kSoftAttack:
                if (value <= 0.0f)
                    return "Stock";
                return juce::String (1000.0 * mod::kSoftAttackMin * std::pow (mod::kSoftAttackMax / mod::kSoftAttackMin, (double) value), 1) + " ms";
            case kAmpDecay:
                if (value > 0.5f)
                    return "Hold " + juce::String (juce::roundToInt ((value - 0.5f) * 200.0f)) + " %";
                if (value == 0.5f)
                    return "Stock";
                return juce::String (juce::roundToInt (1000.0 * mod::kAmpDecayMin * std::pow (mod::kAmpDecayStock / mod::kAmpDecayMin, value * 2.0))) + " ms";
            default:
                break;
        }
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
        s.overdrive = get (kOverdrive);
        s.accentDecay = get (kAccentDecay);
        s.softAttack = get (kSoftAttack);
        s.ampDecay = get (kAmpDecay);
        s.slideTime = get (kSlideTime);
        s.tracking = get (kTracking);
        s.filterFm = get (kFilterFm);
        s.sweepSpeed = juce::roundToInt (get (kSweepSpeed));
        s.accentSweep = get (kAccentSweep) > 0.5f;
        s.hiResonance = get (kHiResonance) > 0.5f;
        s.muffler = juce::roundToInt (get (kMuffler));
        s.wide = get (kRange) > 0.5f;
        return s;
    }
}
