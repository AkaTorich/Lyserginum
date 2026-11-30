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
        clicks.reserve (64);
        panel.noteOn = [this] (int note, bool accent)
        {
            previewAccent.store (accent);
            previewNote.store (note);
            previewSerial.fetch_add (1);
        };
        panel.noteOff = [this]
        {
            previewNote.store (-1);
            previewSerial.fetch_add (1);
        };
        // the factory patterns stand in group I, sections A and B, as the files are numbered
        const auto& stored = patternStore.patterns();
        for (int i = 0; i < (int) stored.size() && i < 16; ++i)
            if (const auto xml = juce::parseXML (stored[(size_t) i].xml))
            {
                Pattern steps;
                steps.fromXml (*xml);
                bassMemory.fromPattern (i, steps);
            }
        if (! stored.empty())
        {
            patternName = stored.front().name;
            patternIndex = 0;
        }
        store->addListener (this);
    }

    LyserginumProcessor::~LyserginumProcessor()
    {
        store->removeListener (this);
    }

    void LyserginumProcessor::placesMoved (int at, int by)
    {
        // a place held by number stays on its preset; when the one in use is taken out, no place is in use
        if (presetIndex < 0)
            return;
        if (by > 0)
            presetIndex += presetIndex >= at ? by : 0;
        else if (presetIndex >= at - by)
            presetIndex += by;
        else if (presetIndex >= at)
            presetIndex = -1;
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

        // a pitch the panel's keys sound: as a key of the keyboard, hard when accented
        const int serial = previewSerial.load (std::memory_order_relaxed);
        if (serial != previewSeen)
        {
            previewSeen = serial;
            if (previewSounding >= 0)
                midi.addEvent (juce::MidiMessage::noteOff (1, previewSounding), 0);
            previewSounding = previewNote.load (std::memory_order_relaxed);
            if (previewSounding >= 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, previewSounding, (juce::uint8) (previewAccent.load() ? 127 : 1)), 0);
        }

        engine.setSettings (reader.settings());
        events.clear();
        clicks.clear();
        const int accentVelocity = juce::roundToInt (reader.get (kAccentVelocity));
        player.process (midi, numSamples, clock, reader.get (kRun) > 0.5f, accentVelocity, bassMemory, seqLink,
                        juce::roundToInt (reader.get (kSeqMode)), juce::roundToInt (reader.get (kTrack)), events, clicks);

        float* left = buffer.getWritePointer (0);
        engine.render (left, numSamples, events.data(), (int) events.size());

        // the metronome that ticks while the time is tapped: a short falling tone, the measure's first one lower
        if (! clicks.empty() || clickLevel > 1e-4)
        {
            size_t next = 0;
            for (int i = 0; i < numSamples; ++i)
            {
                while (next < clicks.size() && clicks[next].offset <= i)
                {
                    clickStep = 2.0 * juce::MathConstants<double>::pi * (clicks[next].low ? 880.0 : 1760.0) / getSampleRate();
                    clickPhase = 0.0;
                    clickLevel = 0.25;
                    ++next;
                }
                left[i] += (float) (std::sin (clickPhase) * clickLevel);
                clickPhase += clickStep;
                clickLevel *= 0.9985;
            }
        }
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
        // RUN stays as the player left it
        for (int i = 0; i < kNumSoundParams; ++i)
            if (storedInPreset (i))
                setParam (apvts, i, values[(size_t) i]);
    }

    Preset LyserginumProcessor::panelSound() const
    {
        // the sound, the step sequencer's settings, the ARP tab whole and the step sequencer's memory
        Preset preset;
        preset.name = soundName;
        preset.values = valuesOf (sound());
        preset.extra = arpForPreset (*sequencer.toXml(), &bassMemory);
        return preset;
    }

    void LyserginumProcessor::putOnPanel (const Preset& preset)
    {
        setSound (soundOf (preset));
        soundName = preset.name;
        // the ARP tab whole, and the step sequencer's memory when the preset has it (a factory preset has none: the line
        // plays on)
        if (preset.extra.isNotEmpty())
            if (auto arp = juce::parseXML (preset.extra))
            {
                if (auto* memoryXml = arp->getChildByName (Memory303::kXmlTag))
                {
                    bassMemory.fromXml (*memoryXml);
                    arp->removeChildElement (memoryXml, true);
                }
                sequencer.fromXml (*arp);
                stateVersion.fetch_add (1);
            }
    }

    void LyserginumProcessor::loadPreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, store->size()))
            return;
        presetIndex = index;
        putOnPanel (store->get (index));
    }

    void LyserginumProcessor::applySound (const Preset& preset)
    {
        // a sound from a file is no place of the memory
        putOnPanel (preset);
        presetIndex = -1;
    }

    void LyserginumProcessor::initSound()
    {
        putOnPanel (store->initPreset());
        presetIndex = -1;
    }

    void LyserginumProcessor::storePreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, store->size()))
            return;
        // the place keeps the category it is filed under: a bank is not split into more of them
        Preset preset = panelSound();
        preset.category = store->get (index).category;
        store->set (index, preset);
        presetIndex = index;
    }

    int LyserginumProcessor::storeNewPreset (int bank)
    {
        // the new place joins the bank's last sounds under their category
        Preset preset = panelSound();
        if (juce::isPositiveAndBelow (bank, store->numBanks()) && store->bankSize (bank) > 0)
            preset.category = store->get (store->indexOf (bank, store->bankSize (bank) - 1)).category;
        presetIndex = store->add (bank, preset);
        return presetIndex;
    }

    void LyserginumProcessor::say (const juce::String& text)
    {
        message = text;
        ++messages;
    }

    void LyserginumProcessor::stepPreset (int delta)
    {
        const int count = store->size();
        if (count > 0)
            loadPreset (((presetIndex < 0 ? (delta > 0 ? -1 : 0) : presetIndex) + delta + count) % count);
    }

    void LyserginumProcessor::savePreset (const juce::String& name)
    {
        const int bank = store->userBank();
        Preset preset = panelSound();
        preset.name = name.substring (0, store->format().nameLength);
        int at = -1;
        for (int place = 0; place < store->bankSize (bank); ++place)
            if (store->get (store->indexOf (bank, place)).name == preset.name)
                at = store->indexOf (bank, place);
        if (at >= 0)
            store->set (at, preset);
        else
            at = store->add (bank, preset);
        presetIndex = at;
        soundName = preset.name;
    }

    void LyserginumProcessor::loadPattern (int index)
    {
        const auto& stored = patternStore.patterns();
        if (index < 0 || index >= (int) stored.size())
            return;
        if (const auto xml = juce::parseXML (stored[(size_t) index].xml))
        {
            // into the memory position the keys now stand at
            Pattern steps;
            steps.fromXml (*xml);
            panel.setKnobs (juce::roundToInt (reader.get (kSeqMode)), juce::roundToInt (reader.get (kTrack)));
            bassMemory.fromPattern (panel.selectedPattern(), steps);
            patternName = stored[(size_t) index].name;
            patternIndex = index;
        }
    }

    void LyserginumProcessor::stepPatternBy (int delta)
    {
        const int count = (int) patternStore.patterns().size();
        if (count > 0)
            loadPattern (((patternIndex < 0 ? (delta > 0 ? -1 : 0) : patternIndex) + delta + count) % count);
    }

    void LyserginumProcessor::savePattern (const juce::String& name)
    {
        Pattern steps;
        panel.setKnobs (juce::roundToInt (reader.get (kSeqMode)), juce::roundToInt (reader.get (kTrack)));
        bassMemory.toPattern (panel.selectedPattern(), steps);
        patternIndex = patternStore.savePattern (name, steps);
        patternName = name;
    }

    // ---- the project ----

    void LyserginumProcessor::getStateInformation (juce::MemoryBlock& destination)
    {
        const auto xml = apvts.copyState().createXml();
        if (xml == nullptr)
            return;
        xml->setAttribute ("presetName", soundName);
        xml->setAttribute ("presetIndex", presetIndex);
        // the place in use also by its bank and its number there: the row's own count moves as banks come and go
        if (juce::isPositiveAndBelow (presetIndex, store->size()))
        {
            const auto where = store->where (presetIndex);
            xml->setAttribute ("presetBank", store->bankName (where.bank));
            xml->setAttribute ("presetPlace", where.place);
        }
        xml->setAttribute ("patternIndex", patternIndex);
        xml->setAttribute ("precision", precision.load());
        xml->setAttribute ("patternName", patternName);
        xml->addChildElement (bassMemory.toXml().release());
        xml->addChildElement (sequencer.toXml().release());
        copyXmlToBinary (*xml, destination);
    }

    void LyserginumProcessor::setStateInformation (const void* data, int size)
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr)
            return;
        soundName = xml->getStringAttribute ("presetName", soundName);
        presetIndex = xml->getIntAttribute ("presetIndex", -1);
        if (presetIndex >= store->size())
            presetIndex = -1;
        const int bank = store->findBank (xml->getStringAttribute ("presetBank"));
        const int place = xml->getIntAttribute ("presetPlace", -1);
        if (bank >= 0 && juce::isPositiveAndBelow (place, store->bankSize (bank)))
            presetIndex = store->indexOf (bank, place);
        patternIndex = xml->getIntAttribute ("patternIndex", -1);
        precision.store (juce::jlimit (0, 1, xml->getIntAttribute ("precision", 0)));
        patternName = xml->getStringAttribute ("patternName", patternName);
        if (auto* memoryXml = xml->getChildByName (Memory303::kXmlTag))
        {
            bassMemory.fromXml (*memoryXml);
            xml->removeChildElement (memoryXml, true);
        }
        if (auto* patternXml = xml->getChildByName (Pattern::kXmlTag))
        {
            // a project of before the instrument's memory: its one pattern goes to group I, A, 1
            Pattern steps;
            patternName = steps.fromXml (*patternXml);
            bassMemory.fromPattern (0, steps);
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
