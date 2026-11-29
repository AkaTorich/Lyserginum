// Lyserginum: a pattern of the step sequencer. Sixteen steps; each is a note (one of thirteen, C to the C above),
// moved an octave down or up, with or without accent and slide, or a tie (the last note goes on sounding), or a
// rest. The audio thread reads the steps while the window edits them, so each step is kept as one atomic number.
#pragma once

#include <juce_core/juce_core.h>

#include <atomic>

namespace lyserginum
{
    struct Step
    {
        enum Gate { kNote, kTie, kRest };
        int note = 0;                   // 0 ... 12 semitones above C
        int octave = 0;                 // -1, 0, +1
        bool accent = false, slide = false;
        int gate = kRest;

        juce::uint32 packed() const
        {
            return (juce::uint32) juce::jlimit (0, 12, note) | ((juce::uint32) (juce::jlimit (-1, 1, octave) + 1) << 4)
                | ((juce::uint32) accent << 6) | ((juce::uint32) slide << 7) | ((juce::uint32) juce::jlimit (0, 2, gate) << 8);
        }

        static Step unpacked (juce::uint32 p)
        {
            Step s;
            s.note = juce::jlimit (0, 12, (int) (p & 15u));
            s.octave = (int) ((p >> 4) & 3u) - 1;
            s.accent = ((p >> 6) & 1u) != 0;
            s.slide = ((p >> 7) & 1u) != 0;
            s.gate = juce::jlimit (0, 2, (int) ((p >> 8) & 3u));
            return s;
        }
    };

    class Pattern
    {
    public:
        static constexpr int kSteps = 16;
        static constexpr const char* kXmlTag = "Pattern";
        static constexpr const char* kExtension = ".lyserginumpattern";

        Pattern()
        {
            for (auto& s : steps_)
                s.store (Step().packed());
        }

        Step step (int index) const                 { return Step::unpacked (steps_[(size_t) (index & 15)].load (std::memory_order_relaxed)); }
        void setStep (int index, const Step& s)     { steps_[(size_t) (index & 15)].store (s.packed(), std::memory_order_relaxed); }
        int length() const                          { return length_.load (std::memory_order_relaxed); }
        void setLength (int length)                 { length_.store (juce::jlimit (1, kSteps, length), std::memory_order_relaxed); }

        std::unique_ptr<juce::XmlElement> toXml (const juce::String& name) const
        {
            auto xml = std::make_unique<juce::XmlElement> (kXmlTag);
            xml->setAttribute ("name", name);
            xml->setAttribute ("length", length());
            for (int i = 0; i < kSteps; ++i)
            {
                const Step s = step (i);
                auto* e = xml->createNewChildElement ("s");
                e->setAttribute ("gate", s.gate == Step::kNote ? "note" : s.gate == Step::kTie ? "tie" : "rest");
                e->setAttribute ("note", s.note);
                e->setAttribute ("octave", s.octave);
                e->setAttribute ("accent", (int) s.accent);
                e->setAttribute ("slide", (int) s.slide);
            }
            return xml;
        }

        // Returns the pattern's name
        juce::String fromXml (const juce::XmlElement& xml)
        {
            setLength (xml.getIntAttribute ("length", kSteps));
            int i = 0;
            for (auto* e : xml.getChildWithTagNameIterator ("s"))
            {
                if (i >= kSteps)
                    break;
                Step s;
                const auto gate = e->getStringAttribute ("gate", "rest");
                s.gate = gate == "note" ? Step::kNote : gate == "tie" ? Step::kTie : Step::kRest;
                s.note = e->getIntAttribute ("note");
                s.octave = e->getIntAttribute ("octave");
                s.accent = e->getIntAttribute ("accent") != 0;
                s.slide = e->getIntAttribute ("slide") != 0;
                setStep (i++, s);
            }
            for (; i < kSteps; ++i)
                setStep (i, Step());
            return xml.getStringAttribute ("name");
        }

    private:
        std::atomic<juce::uint32> steps_[kSteps];
        std::atomic<int> length_ { kSteps };
    };
}
