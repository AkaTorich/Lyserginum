#include "memory303.h"

namespace lyserginum
{
    namespace
    {
        int clampPattern (int p)    { return juce::jlimit (0, Memory303::kPatterns - 1, p); }
    }

    Memory303::Memory303()
    {
        for (auto& p : pitches_) p.store (0);
        for (auto& t : times_) t.store (kAllRests);
        for (auto& m : meta_) m.store (kPlainMeta);
        for (auto& b : bars_) b.store (0);
        for (auto& d : dc_) d.store (-1);
        for (auto& s : segno_) s.store (-1);
    }

    Pitch Memory303::pitch (int pattern, int place) const
    {
        return Pitch::unpacked (pitches_[(size_t) (clampPattern (pattern) * kPlaces + (place & 15))].load (std::memory_order_relaxed));
    }

    void Memory303::setPitch (int pattern, int place, const Pitch& pitch)
    {
        pitches_[(size_t) (clampPattern (pattern) * kPlaces + (place & 15))].store (pitch.packed(), std::memory_order_relaxed);
    }

    int Memory303::time (int pattern, int step) const
    {
        return (int) ((times_[(size_t) clampPattern (pattern)].load (std::memory_order_relaxed) >> (2 * (step & 15))) & 3u);
    }

    void Memory303::setTime (int pattern, int step, int sign)
    {
        auto& word = times_[(size_t) clampPattern (pattern)];
        const int shift = 2 * (step & 15);
        auto old = word.load();
        while (! word.compare_exchange_weak (old, (old & ~(3u << shift)) | ((juce::uint32) juce::jlimit (0, 2, sign) << shift)))
        {
        }
    }

    int Memory303::steps (int pattern) const
    {
        return (int) (meta_[(size_t) clampPattern (pattern)].load (std::memory_order_relaxed) & 15u) + 1;
    }

    bool Memory303::triplet (int pattern) const
    {
        return ((meta_[(size_t) clampPattern (pattern)].load (std::memory_order_relaxed) >> 4) & 1u) != 0;
    }

    void Memory303::setSteps (int pattern, int count)
    {
        const bool t = triplet (pattern);
        count = juce::jlimit (1, t ? 15 : 16, count);
        meta_[(size_t) clampPattern (pattern)].store ((juce::uint32) (count - 1) | ((juce::uint32) t << 4));
    }

    void Memory303::setTriplet (int pattern, bool t)
    {
        const int count = juce::jlimit (1, t ? 15 : 16, steps (pattern));
        meta_[(size_t) clampPattern (pattern)].store ((juce::uint32) (count - 1) | ((juce::uint32) t << 4));
    }

    void Memory303::clear (int pattern)
    {
        for (int i = 0; i < kPlaces; ++i)
            setPitch (pattern, i, Pitch());
        times_[(size_t) clampPattern (pattern)].store (kAllRests);
        meta_[(size_t) clampPattern (pattern)].store (kPlainMeta);
    }

    void Memory303::clearTime (int pattern)
    {
        times_[(size_t) clampPattern (pattern)].store (kAllRests);
    }

    Bar Memory303::bar (int index) const
    {
        const auto word = bars_[(size_t) juce::jlimit (0, kBars - 1, index)].load (std::memory_order_relaxed);
        Bar b;
        b.pattern = (int) (word & 31u) - 1;
        b.shift = juce::jlimit (0, 12, (int) ((word >> 5) & 15u));
        return b;
    }

    void Memory303::setBar (int index, const Bar& b)
    {
        const juce::uint32 word = b.pattern < 0 ? 0u
                                                : ((juce::uint32) (juce::jlimit (0, 15, b.pattern) + 1) | ((juce::uint32) juce::jlimit (0, 12, b.shift) << 5));
        bars_[(size_t) juce::jlimit (0, kBars - 1, index)].store (word, std::memory_order_relaxed);
    }

    int Memory303::lastBar (int track) const
    {
        const int start = trackStart (track), end = trackEnd (track);
        const int d = dc (track);
        if (d >= start && d < end)
            return d;
        for (int i = end - 1; i > start; --i)
            if (bar (i).pattern >= 0)
                return i;
        return start;
    }

    void Memory303::deleteBar (int track, int at)
    {
        const int start = trackStart (track), end = trackEnd (track);
        if (at < start || at >= end)
            return;
        for (int i = at; i < end - 1; ++i)
            setBar (i, bar (i + 1));
        setBar (end - 1, Bar());
        if (dc (track) > at)
            setDc (track, dc (track) - 1);
    }

    void Memory303::insertBar (int track, int at)
    {
        const int start = trackStart (track), end = trackEnd (track);
        if (at < start || at >= end)
            return;
        for (int i = end - 1; i > at; --i)
            setBar (i, bar (i - 1));
        if (dc (track) >= at && dc (track) < end - 1)
            setDc (track, dc (track) + 1);
    }

    void Memory303::compile (int pattern, Measure& out) const
    {
        if (pattern < 0)
        {
            out.count = kPlaces;
            out.triplet = false;
            for (auto& s : out.steps)
                s = Step();
            return;
        }
        out.count = steps (pattern);
        out.triplet = triplet (pattern);
        bool slideOf[kPlaces] = {};
        int place = 0;
        for (int s = 0; s < kPlaces; ++s)
        {
            Step step;
            const int sign = s < out.count ? time (pattern, s) : Step::kRest;
            if (sign == Step::kNote)
            {
                const Pitch p = pitch (pattern, place++);
                step.gate = Step::kNote;
                step.note = p.note;
                step.octave = p.octave;
                step.accent = p.accent;
                slideOf[s] = p.slide;
            }
            else if (sign == Step::kTie && (s == 0 || out.steps[s - 1].gate != Step::kRest))
            {
                step.gate = Step::kTie;
                if (s > 0)
                {
                    step.note = out.steps[s - 1].note;
                    step.octave = out.steps[s - 1].octave;
                    slideOf[s] = slideOf[s - 1];
                }
            }
            out.steps[s] = step;
        }
        // a pitch's slide holds its last step into the next note
        for (int s = 0; s < out.count; ++s)
            if (out.steps[s].gate != Step::kRest && (s + 1 >= out.count || out.steps[s + 1].gate != Step::kTie))
                out.steps[s].slide = slideOf[s];
    }

    void Memory303::fromPattern (int pattern, const Pattern& from)
    {
        clear (pattern);
        const int count = juce::jlimit (1, kPlaces, from.length());
        int place = 0;
        for (int s = 0; s < count; ++s)
        {
            const Step step = from.step (s);
            setTime (pattern, s, step.gate);
            if (step.gate != Step::kNote)
                continue;
            int end = s;
            while (end + 1 < count && from.step (end + 1).gate == Step::kTie)
                ++end;
            Pitch p;
            p.note = step.note;
            p.octave = step.octave;
            p.accent = step.accent;
            p.slide = from.step (end).slide;
            setPitch (pattern, place++, p);
        }
        setSteps (pattern, count);
    }

    void Memory303::toPattern (int pattern, Pattern& to) const
    {
        Measure m;
        compile (pattern, m);
        for (int s = 0; s < kPlaces; ++s)
            to.setStep (s, s < m.count ? m.steps[s] : Step());
        to.setLength (m.count);
    }

    std::unique_ptr<juce::XmlElement> Memory303::toXml() const
    {
        auto xml = std::make_unique<juce::XmlElement> (kXmlTag);
        for (int p = 0; p < kPatterns; ++p)
        {
            auto* e = xml->createNewChildElement ("p");
            e->setAttribute ("i", p);
            juce::String pitches;
            for (int i = 0; i < kPlaces; ++i)
                pitches << (int) pitch (p, i).packed() << ' ';
            e->setAttribute ("pitches", pitches.trimEnd());
            e->setAttribute ("time", juce::String ((juce::int64) times_[(size_t) p].load()));
            e->setAttribute ("meta", (int) meta_[(size_t) p].load());
        }
        juce::String bars, dcs, segnos;
        for (int i = 0; i < kBars; ++i)
            bars << (int) bars_[(size_t) i].load() << ' ';
        for (int t = 0; t < kTracks; ++t)
        {
            dcs << dc (t) << ' ';
            segnos << segno (t) << ' ';
        }
        xml->setAttribute ("bars", bars.trimEnd());
        xml->setAttribute ("dc", dcs.trimEnd());
        xml->setAttribute ("segno", segnos.trimEnd());
        return xml;
    }

    void Memory303::fromXml (const juce::XmlElement& xml)
    {
        auto numbers = [] (const juce::String& text)
        {
            juce::StringArray list;
            list.addTokens (text, " ", "");
            list.removeEmptyStrings();
            return list;
        };
        for (auto* e : xml.getChildWithTagNameIterator ("p"))
        {
            const int p = e->getIntAttribute ("i", -1);
            if (p < 0 || p >= kPatterns)
                continue;
            const auto pitches = numbers (e->getStringAttribute ("pitches"));
            for (int i = 0; i < kPlaces && i < pitches.size(); ++i)
                pitches_[(size_t) (p * kPlaces + i)].store ((juce::uint32) pitches[i].getLargeIntValue());
            times_[(size_t) p].store ((juce::uint32) e->getStringAttribute ("time", juce::String ((juce::int64) kAllRests)).getLargeIntValue());
            meta_[(size_t) p].store ((juce::uint32) e->getIntAttribute ("meta", (int) kPlainMeta) & 31u);
        }
        const auto bars = numbers (xml.getStringAttribute ("bars"));
        for (int i = 0; i < kBars && i < bars.size(); ++i)
            bars_[(size_t) i].store ((juce::uint32) bars[i].getIntValue());
        const auto dcs = numbers (xml.getStringAttribute ("dc")), segnos = numbers (xml.getStringAttribute ("segno"));
        for (int t = 0; t < kTracks; ++t)
        {
            dc_[(size_t) t].store (t < dcs.size() ? dcs[t].getIntValue() : -1);
            segno_[(size_t) t].store (t < segnos.size() ? segnos[t].getIntValue() : -1);
        }
    }
}
