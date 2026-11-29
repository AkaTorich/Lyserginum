#include "arp_generate.h"

#include "arp_articulation.h"
#include "arp_dynamics.h"
#include "melody_atoms/ArpGen.h"
#include "melody_atoms/ArpTurnaround.h"
#include "melody_atoms/ArpsyGen.h"
#include "melody_atoms/BassGen.h"
#include "melody_atoms/Generators.h"
#include "melody_atoms/Harmony.h"

namespace lyserginum::arp_generate
{
    mg::MusicData& musicData()
    {
        static mg::MusicData data;
        return data;
    }

    bool naturalMinor (int& scaleGroup, int& scale)
    {
        bool found = false;
        const auto& categories = musicData().categories();
        for (int c = 0; c < categories.size(); ++c)
        {
            const auto& scales = categories.getReference (c).scales;
            for (int s = 0; s < scales.size(); ++s)
                if (scales.getReference (s).name.startsWithIgnoreCase ("Natural minor"))
                {
                    scaleGroup = c;
                    scale = s;
                    found = true;
                }
        }
        return found;
    }

    bool generate (const Request& request, juce::Random& random, Result& result)
    {
        const auto& categories = musicData().categories();
        if (request.scaleGroup < 0 || request.scaleGroup >= categories.size() || request.scale < 0
            || request.scale >= categories.getReference (request.scaleGroup).scales.size())
            return false;
        const auto& tonalities = mg::MusicData::tonalities();
        if (request.key < 0 || request.key >= tonalities.size())
            return false;

        const mg::Scale& theScale = categories.getReference (request.scaleGroup).scales.getReference (request.scale);
        const juce::String tonality = tonalities[request.key];
        const int* params = request.params;
        juce::StringArray lines;
        mg::Clip clip;
        const int bars = std::max (1, params[1]);
        const int repeats = juce::jlimit (0, bars - 1, params[2]);

        if (request.mode == kPsyArp)
            clip = mg::generateArpsy (tonality, theScale.steps, params[0], bars, juce::jlimit (1, 3, params[2]), params[3], random, lines);
        else if (request.mode == kArpRiff)
            clip = mg::generateArpRiff (tonality, theScale.steps, params[0], 2, bars, repeats, random, lines, params[3]);
        else if (request.mode == kArpStyled)
        {
            const juce::String genre = mg::arpGenreNames()[params[3]];
            clip = mg::generateArpStyled (tonality, theScale.name, theScale.steps, genre, juce::jlimit (1, 3, params[0]), bars,
                                          repeats, random, lines);
        }
        else if (request.mode == kBass)
        {
            const juce::String pattern = mg::bassPatternNames()[params[3]];
            clip = mg::generateBass (tonality, theScale.name, theScale.steps, pattern, params[0], bars - repeats, repeats,
                                     random, lines);
        }
        else
        {
            mg::Scale padScale = theScale;
            lines = mg::generateProgression (tonality, padScale, params[0], params[1], random);
            clip = mg::renderClip (mg::Mode::Pad, lines);
        }

        // HARMONIC: the chords share the melody equally, the melody is bent onto them (PAD already plays chords)
        result.patternChords = 0;
        if (request.harmonic && request.mode != kPad && ! clip.isEmpty())
        {
            int clipEnd = 0;
            for (const mg::NoteEvent& event : clip)
                clipEnd = std::max (clipEnd, event.startSixteenth + std::max (1, event.lengthSixteenth));
            const int total = std::max (16, ((clipEnd + 15) / 16) * 16);
            const juce::StringArray chords = mg::harmonyProgression (tonality, theScale, request.chordCount, random);
            if (! chords.isEmpty())
            {
                clip = mg::fitToChords (clip, chords, total, request.mode == kBass);
                result.patternChords = chords.size();
                lines.insert (0, "Chords: " + chords.joinIntoString (" "));
            }
        }

        result.notes.clear();
        int end = 0;
        for (const mg::NoteEvent& event : clip)
        {
            result.notes.push_back ({ event.midi, event.startSixteenth, std::max (1, event.lengthSixteenth), 100 });
            end = std::max (end, event.startSixteenth + event.lengthSixteenth);
        }
        if (result.notes.empty())
            return false;

        result.length = std::max (16, ((end + 15) / 16) * 16);
        arp_dynamics::apply (result.notes, result.length, (float) request.dynamics / 100.0f, result.patternChords);
        arp_articulation::accents (result.notes, (float) request.accents / 100.0f, request.accentVelocity);
        arp_articulation::slides (result.notes, (float) request.slides / 100.0f);
        result.root = 60 + request.key % 12;
        result.info = lines.joinIntoString ("  ");
        return true;
    }

    juce::StringPairArray uiState (const Request& request, const Result& result)
    {
        juce::StringPairArray ui;
        ui.set ("mode", juce::String (request.mode));
        ui.set ("key", juce::String (request.key));
        ui.set ("group", juce::String (request.scaleGroup));
        ui.set ("scale", juce::String (request.scale));
        for (int i = 0; i < 4; ++i)
            ui.set ("p" + juce::String (i), juce::String (request.params[i]));
        ui.set ("harmonic", request.harmonic ? "1" : "0");
        ui.set ("chords", juce::String (request.chordCount));
        ui.set ("dynamics", juce::String (request.dynamics));
        ui.set ("accents", juce::String (request.accents));
        ui.set ("slides", juce::String (request.slides));
        ui.set ("patternChords", juce::String (result.patternChords));
        ui.set ("info", result.info);
        return ui;
    }
}
