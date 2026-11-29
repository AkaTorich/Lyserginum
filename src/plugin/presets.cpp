#include "presets.h"

#include <BinaryData.h>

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

    std::unique_ptr<juce::XmlElement> presetToXml (const Preset& preset)
    {
        auto xml = std::make_unique<juce::XmlElement> ("Preset");
        xml->setAttribute ("name", preset.name);
        if (preset.category.isNotEmpty())
            xml->setAttribute ("category", preset.category);
        for (int i = 0; i < kNumSoundParams; ++i)
            if (std::abs (preset.values[(size_t) i] - info (i).initial) > 1e-6f)
            {
                auto* p = xml->createNewChildElement ("p");
                p->setAttribute ("id", info (i).id);
                p->setAttribute ("v", juce::String (preset.values[(size_t) i], 4));
            }
        return xml;
    }

    Preset presetFromXml (const juce::XmlElement& xml)
    {
        Preset preset;
        preset.name = xml.getStringAttribute ("name", "Preset");
        preset.category = xml.getStringAttribute ("category");
        preset.values = plainSound();
        for (auto* p : xml.getChildWithTagNameIterator ("p"))
        {
            const auto id = p->getStringAttribute ("id");
            for (int i = 0; i < kNumSoundParams; ++i)
                if (id == info (i).id)
                    preset.values[(size_t) i] = juce::jlimit (info (i).minimum, info (i).maximum, (float) p->getDoubleAttribute ("v"));
        }
        return preset;
    }

    namespace
    {
        bool readBank (const juce::String& text, Bank& bank)
        {
            const auto xml = juce::parseXML (text);
            if (xml == nullptr || ! xml->hasTagName ("LyserginumBank"))
                return false;
            bank.name = xml->getStringAttribute ("name", "Bank");
            for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
                bank.presets.push_back (presetFromXml (*e));
            return true;
        }

        void writeBank (const Bank& bank)
        {
            juce::XmlElement xml ("LyserginumBank");
            xml.setAttribute ("name", bank.name);
            for (const auto& preset : bank.presets)
                xml.addChildElement (presetToXml (preset).release());
            bank.file.getParentDirectory().createDirectory();
            xml.writeTo (bank.file);
        }
    }

    Memory::Memory()
    {
        reload();
    }

    void Memory::reload()
    {
        banks_.clear();
        patterns_.clear();

        // what the plugin carries, in the order of the files' names
        juce::StringArray names;
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
            names.add (BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i]));
        juce::StringArray sorted (names);
        sorted.sort (true);
        for (const auto& fileName : sorted)
        {
            const int index = names.indexOf (fileName);
            int size = 0;
            const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[index], size);
            const auto text = juce::String::fromUTF8 (data, size);
            if (fileName.endsWithIgnoreCase (kBankExtension))
            {
                Bank bank;
                if (readBank (text, bank))
                    banks_.push_back (std::move (bank));
            }
            else if (fileName.endsWithIgnoreCase (Pattern::kExtension))
            {
                if (const auto xml = juce::parseXML (text))
                    patterns_.push_back ({ xml->getStringAttribute ("name", fileName.upToLastOccurrenceOf (".", false, false)), {}, text });
            }
        }

        // the owner's own
        auto files = dataFolder().getChildFile ("Banks").findChildFiles (juce::File::findFiles, false, juce::String ("*") + kBankExtension);
        files.sort();
        for (const auto& file : files)
        {
            Bank bank;
            if (readBank (file.loadFileAsString(), bank))
            {
                bank.file = file;
                banks_.push_back (std::move (bank));
            }
        }
        files = dataFolder().getChildFile ("Patterns").findChildFiles (juce::File::findFiles, false, juce::String ("*") + Pattern::kExtension);
        files.sort();
        for (const auto& file : files)
            patterns_.push_back ({ file.getFileNameWithoutExtension(), file, file.loadFileAsString() });
    }

    int Memory::presetCount() const
    {
        int count = 0;
        for (const auto& bank : banks_)
            count += (int) bank.presets.size();
        return count;
    }

    const Preset* Memory::presetAt (int index) const
    {
        for (const auto& bank : banks_)
        {
            if (index < (int) bank.presets.size())
                return index >= 0 ? &bank.presets[(size_t) index] : nullptr;
            index -= (int) bank.presets.size();
        }
        return nullptr;
    }

    int Memory::indexOf (int bankIndex, int preset) const
    {
        int index = 0;
        for (int b = 0; b < bankIndex && b < (int) banks_.size(); ++b)
            index += (int) banks_[(size_t) b].presets.size();
        return index + preset;
    }

    int Memory::savePreset (const juce::String& name, const SoundValues& values)
    {
        int bankIndex = -1;
        for (int b = 0; b < (int) banks_.size(); ++b)
            if (! banks_[(size_t) b].factory() && banks_[(size_t) b].name == kUserBank)
                bankIndex = b;
        if (bankIndex < 0)
        {
            Bank bank;
            bank.name = kUserBank;
            bank.file = dataFolder().getChildFile ("Banks").getChildFile (juce::String (kUserBank) + kBankExtension);
            banks_.push_back (std::move (bank));
            bankIndex = (int) banks_.size() - 1;
        }
        auto& bank = banks_[(size_t) bankIndex];
        int at = -1;
        for (int i = 0; i < (int) bank.presets.size(); ++i)
            if (bank.presets[(size_t) i].name == name)
                at = i;
        if (at < 0)
        {
            bank.presets.push_back ({ name, "User", values });
            at = (int) bank.presets.size() - 1;
        }
        else
            bank.presets[(size_t) at].values = values;
        writeBank (bank);
        return indexOf (bankIndex, at);
    }

    int Memory::savePattern (const juce::String& name, const Pattern& pattern)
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
