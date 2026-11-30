#include "presets.h"

#include "arpeggiator/arp_sequencer.h"

#include "LyserginumBanks.h"

#include <map>

namespace lyserginum
{
    juce::File dataFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Lyserginum");
    }

    SoundValues plainSound()
    {
        SoundValues values;
        for (int i = 0; i < kNumSoundParams; ++i)
            values[(size_t) i] = info (i).initial;
        return values;
    }

    SoundValues soundOf (const Preset& preset)
    {
        SoundValues values = plainSound();
        for (size_t i = 0; i < values.size() && i < preset.values.size(); ++i)
            values[i] = preset.values[i];
        return values;
    }

    std::vector<float> valuesOf (const SoundValues& values)
    {
        return { values.begin(), values.end() };
    }

    juce::String arpForPreset (const juce::XmlElement& arp, const Memory303* memory)
    {
        juce::XmlElement kept (arp);
        if (memory != nullptr)
            kept.addChildElement (memory->toXml().release());
        return kept.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
    }

    presetmenu::Format memoryFormat()
    {
        presetmenu::Format format;
        format.product = "Lyserginum";
        format.bankExtension = ".lyserginumbank";
        format.presetExtension = ".lyserginumpreset";
        format.initName = "Init";
        format.extraTag = arpeggiator::ArpSequencer::kXmlTag;
        for (int i = 0; i < kNumSoundParams; ++i)
        {
            presetmenu::Param param { info (i).id, info (i).minimum, info (i).maximum, info (i).initial };
            param.stored = storedInPreset (i);
            format.params.push_back (param);
        }
        return format;
    }

    const presetmenu::FileForm& fileForm()
    {
        static const presetmenu::FileForm form (memoryFormat());
        return form;
    }

    std::unique_ptr<juce::XmlElement> presetToXml (const Preset& preset)
    {
        return fileForm().presetToXml (preset);
    }

    Preset presetFromXml (const juce::XmlElement& xml)
    {
        Preset preset = fileForm().initPreset();
        fileForm().presetFromXml (xml, preset);
        return preset;
    }

    namespace
    {
        // The factory banks the plugin carries (data/banks), in the order of their files' names
        std::vector<presetmenu::FactoryBank> carriedBanks (const presetmenu::Format& format)
        {
            std::map<juce::String, juce::String> files;
            for (int i = 0; i < lyserginumbanks::namedResourceListSize; ++i)
            {
                int size = 0;
                if (const char* data = lyserginumbanks::getNamedResource (lyserginumbanks::namedResourceList[i], size))
                    files[lyserginumbanks::originalFilenames[i]] = juce::String::fromUTF8 (data, size);
            }
            juce::StringArray names, texts;
            for (const auto& [name, text] : files)
            {
                names.add (name);
                texts.add (text);
            }
            return presetmenu::factoryBanksFrom (format, names, texts);
        }
    }

    LyserginumMemory::LyserginumMemory()
        : presetmenu::BankMemory (memoryFormat(), carriedBanks (memoryFormat()))
    {
    }

    int LyserginumMemory::userBank()
    {
        const int found = findBank (kUserBank);
        return found >= 0 ? found : addBank (kUserBank);
    }

    // ---- the patterns ----

    PatternStore::PatternStore()
    {
        reload();
    }

    void PatternStore::reload()
    {
        patterns_.clear();
        // the plugin carries no patterns: all of them are files in Documents\Lyserginum\Patterns, in the order of
        // the files' names
        auto files = dataFolder().getChildFile ("Patterns").findChildFiles (juce::File::findFiles, false, juce::String ("*") + Pattern::kExtension);
        files.sort();
        for (const auto& file : files)
        {
            const auto text = file.loadFileAsString();
            const auto xml = juce::parseXML (text);
            patterns_.push_back ({ xml != nullptr ? xml->getStringAttribute ("name", file.getFileNameWithoutExtension())
                                                  : file.getFileNameWithoutExtension(), file, text });
        }
    }

    int PatternStore::savePattern (const juce::String& name, const Pattern& pattern)
    {
        const auto file = dataFolder().getChildFile ("Patterns").getChildFile (juce::File::createLegalFileName (name) + Pattern::kExtension);
        file.getParentDirectory().createDirectory();
        const auto xml = pattern.toXml (name);
        xml->writeTo (file);
        const auto text = xml->toString();
        for (int i = 0; i < (int) patterns_.size(); ++i)
            if (patterns_[(size_t) i].file == file)
            {
                patterns_[(size_t) i].xml = text;
                return i;
            }
        patterns_.push_back ({ name, file, text });
        return (int) patterns_.size() - 1;
    }
}
