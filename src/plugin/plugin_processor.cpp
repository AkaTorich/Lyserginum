#include "plugin_processor.h"

#include "engine/calibration.h"
#include "ui/plugin_editor.h"

namespace lyserginum
{
    LyserginumProcessor::LyserginumProcessor()
        : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "Lyserginum", createParameterLayout())
    {
        reader.attach (apvts);
        events.reserve (4096);
        if (! store.patterns().empty())
            loadPattern (0);
    }

    bool LyserginumProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    }

    void LyserginumProcessor::prepareToPlay (double sampleRate, int)
    {
        prepareEngine();
        player.prepare (sampleRate);
    }

    void LyserginumProcessor::prepareEngine()
    {
        preparedPrecision = precision.load();
        const double rate = juce::jmax (8000.0, getSampleRate());
        // PRECISION HIGH: the fast part at line::kFineRate; normal: as calibration.h says
        const int fine = juce::jmax (1, juce::roundToInt (line::kFineRate / rate));
        engine.prepare (rate, preparedPrecision > 0 ? fine : 0);
        engine.setSettings (reader.settings());
    }

    void LyserginumProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        const int numSamples = buffer.getNumSamples();
        if (numSamples <= 0 || buffer.getNumChannels() <= 0)
            return;
        if (precision.load (std::memory_order_relaxed) != preparedPrecision)
            prepareEngine();                            // PRECISION was changed in the menu: the model starts anew

        Player::Clock clock;
        clock.internal = reader.get (kSync) > 0.5f;
        clock.internalBpm = reader.get (kTempo);
        clock.hostBpm = clock.internalBpm;
        if (auto* playHead = getPlayHead())
            if (const auto position = playHead->getPosition())
            {
                if (const auto bpm = position->getBpm())
                    clock.hostBpm = *bpm;
                if (const auto ppq = position->getPpqPosition())
                {
                    clock.hostHasPosition = true;
                    clock.hostPpq = *ppq;
                    clock.hostPlaying = position->getIsPlaying();
                }
            }
        const bool followHost = clock.hostHasPosition && ! clock.internal;

        // the ARP tab's sequencer: with it on, the notes that came in are the tonic and its pattern is what plays
        sequencer.process (midi, numSamples, getSampleRate(), followHost ? clock.hostBpm : clock.internalBpm,
                           followHost && clock.hostPlaying, clock.hostPpq);

        engine.setSettings (reader.settings());
        events.clear();
        player.process (midi, numSamples, clock, reader.get (kRun) > 0.5f, juce::roundToInt (reader.get (kAccentVelocity)),
                        stepPattern, events);

        float* left = buffer.getWritePointer (0);
        engine.render (left, numSamples, events.data(), (int) events.size());
        for (int channel = 1; channel < buffer.getNumChannels(); ++channel)
            buffer.copyFrom (channel, 0, left, numSamples);

        const auto& lines = engine.voice().lines();
        gateLight.store (lines.gate(), std::memory_order_relaxed);
        accentLight.store (lines.gate() && lines.accent(), std::memory_order_relaxed);
        slideLight.store (lines.gate() && lines.slide(), std::memory_order_relaxed);
        midi.clear();
    }

    juce::AudioProcessorEditor* LyserginumProcessor::createEditor()
    {
        return new ui::LyserginumEditor (*this);
    }

    // ---- the memory ----

    SoundValues LyserginumProcessor::sound() const
    {
        SoundValues values;
        for (int i = 0; i < kNumSoundParams; ++i)
            values[(size_t) i] = reader.get (i);
        return values;
    }

    void LyserginumProcessor::setSound (const SoundValues& values)
    {
        for (int i = 0; i < kNumSoundParams; ++i)
            setParam (apvts, i, values[(size_t) i]);
    }

    void LyserginumProcessor::loadPreset (int index)
    {
        if (const auto* preset = store.presetAt (index))
        {
            setSound (preset->values);
            presetName = preset->name;
            presetIndex = index;
            // the ARP tab's pattern that goes with the sound; ON and LATCH stay as they are (the preset has none)
            if (preset->arp.isNotEmpty())
                if (const auto arp = juce::parseXML (preset->arp))
                {
                    sequencer.fromXml (*arp);
                    stateVersion.fetch_add (1);
                }
        }
    }

    void LyserginumProcessor::stepPreset (int delta)
    {
        const int count = store.presetCount();
        if (count > 0)
            loadPreset (((presetIndex < 0 ? (delta > 0 ? -1 : 0) : presetIndex) + delta + count) % count);
    }

    void LyserginumProcessor::savePreset (const juce::String& name)
    {
        presetIndex = store.savePreset (name, sound(), arpForPreset (*sequencer.toXml()));
        presetName = name;
    }

    void LyserginumProcessor::loadPattern (int index)
    {
        const auto& patterns = store.patterns();
        if (index < 0 || index >= (int) patterns.size())
            return;
        if (const auto xml = juce::parseXML (patterns[(size_t) index].xml))
        {
            stepPattern.fromXml (*xml);
            patternName = patterns[(size_t) index].name;
            patternIndex = index;
        }
    }

    void LyserginumProcessor::stepPatternBy (int delta)
    {
        const int count = (int) store.patterns().size();
        if (count > 0)
            loadPattern (((patternIndex < 0 ? (delta > 0 ? -1 : 0) : patternIndex) + delta + count) % count);
    }

    void LyserginumProcessor::savePattern (const juce::String& name)
    {
        patternIndex = store.savePattern (name, stepPattern);
        patternName = name;
    }

    void LyserginumProcessor::clearPattern()
    {
        for (int i = 0; i < Pattern::kSteps; ++i)
            stepPattern.setStep (i, Step());
        stepPattern.setLength (Pattern::kSteps);
        patternName = "Empty";
        patternIndex = -1;
    }

    // ---- the project ----

    void LyserginumProcessor::getStateInformation (juce::MemoryBlock& destination)
    {
        const auto xml = apvts.copyState().createXml();
        if (xml == nullptr)
            return;
        xml->setAttribute ("presetName", presetName);
        xml->setAttribute ("presetIndex", presetIndex);
        xml->setAttribute ("patternIndex", patternIndex);
        xml->setAttribute ("precision", precision.load());
        xml->addChildElement (stepPattern.toXml (patternName).release());
        xml->addChildElement (sequencer.toXml().release());
        copyXmlToBinary (*xml, destination);
    }

    void LyserginumProcessor::setStateInformation (const void* data, int size)
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr)
            return;
        presetName = xml->getStringAttribute ("presetName", presetName);
        presetIndex = xml->getIntAttribute ("presetIndex", -1);
        patternIndex = xml->getIntAttribute ("patternIndex", -1);
        precision.store (juce::jlimit (0, 1, xml->getIntAttribute ("precision", 0)));
        if (auto* patternXml = xml->getChildByName (Pattern::kXmlTag))
        {
            patternName = stepPattern.fromXml (*patternXml);
            xml->removeChildElement (patternXml, true);
        }
        if (auto* arpXml = xml->getChildByName (ArpSequencer::kXmlTag))
        {
            sequencer.fromXml (*arpXml);
            xml->removeChildElement (arpXml, true);
        }
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        stateVersion.fetch_add (1);
    }
}
