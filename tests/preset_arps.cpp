// LyserginumTest --arps <bank>: gives every preset of a bank file an ARP pattern of its own, made by the ARP tab's
// own GENERATE (Code\Libraries\Arpeggiator: arp_generate.cpp, the Melody Atoms generators), and writes it into the
// preset as <Arp>. The patterns are in C minor (a held key moves them), four bars long. The generator's
// mode is PSY ARP for every preset; its other settings (COLOR NOTES, OCTAVES, STRUCTURE) are drawn by lot.
// The lot is seeded by the preset's name, so the same bank always gets the same patterns.
#include "plugin/presets.h"

#include "arpeggiator/arp_generate.h"
#include "arpeggiator/arp_sequencer.h"
#include "arpeggiator/melody_atoms/ArpGen.h"
#include "arpeggiator/melody_atoms/ArpTurnaround.h"
#include "arpeggiator/melody_atoms/ArpsyGen.h"
#include "arpeggiator/melody_atoms/BassGen.h"

#include <cstdio>

using namespace lyserginum;
using namespace arpeggiator;

int presetArps (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr)
    {
        std::printf ("cannot read %s\n", file.getFullPathName().toRawUTF8());
        return 1;
    }
    int scaleGroup = 0, scale = 0;
    if (! arp_generate::naturalMinor (scaleGroup, scale))
    {
        std::printf ("the scale library has no Natural minor\n");
        return 1;
    }

    int made = 0;
    for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
    {
        juce::Random random (e->getStringAttribute ("name").hashCode64());
        arp_generate::Request request;
        request.mode = arp_generate::kPsyArp;       // every factory preset's ARP tab is a PSY ARP
        request.key = std::max (0, mg::MusicData::tonalities().indexOf ("Cm"));     // in C minor
        request.scaleGroup = scaleGroup;
        request.scale = scale;
        request.accents = 25 + random.nextInt (26);
        request.slides = 15 + random.nextInt (26);

        arp_generate::Result result;
        bool ok = false;
        for (int attempt = 0; attempt < 8 && ! ok; ++attempt)
        {
            int* p = request.params;
            p[1] = 4;                                       // BARS
            if (request.mode == arp_generate::kPsyArp)
            {
                p[0] = 3 + random.nextInt (5);              // COLOR NOTES
                p[2] = 1 + random.nextInt (2);              // OCTAVES
                p[3] = random.nextInt (std::max (1, mg::arpsyStructureNames().size()));
            }
            else if (request.mode == arp_generate::kArpRiff)
            {
                p[0] = 3 + random.nextInt (4);              // NOTES
                p[2] = 1;                                   // REPEATS
                p[3] = random.nextInt (std::max (1, mg::arpEndingNames().size()));
            }
            else if (request.mode == arp_generate::kArpStyled)
            {
                p[0] = 1 + random.nextInt (2);              // OCTAVES
                p[2] = 1;
                p[3] = random.nextInt (std::max (1, mg::arpGenreNames().size()));
            }
            else
            {
                p[0] = 3 + random.nextInt (3);              // NOTES
                p[2] = 1;
                p[3] = random.nextInt (std::max (1, mg::bassPatternNames().size()));
            }
            ok = arp_generate::generate (request, random, result);
        }
        if (! ok)
        {
            std::printf ("no pattern for %s\n", e->getStringAttribute ("name").toRawUTF8());
            continue;
        }

        ArpSequencer sequencer;
        sequencer.setPattern (result.notes, result.length, result.root);
        sequencer.setUiState (arp_generate::uiState (request, result));
        while (auto* old = e->getChildByName (ArpSequencer::kXmlTag))
            e->removeChildElement (old, true);
        if (auto arp = juce::parseXML (arpForPreset (*sequencer.toXml())))
        {
            e->addChildElement (arp.release());
            ++made;
        }
    }
    const bool written = xml->writeTo (file);
    std::printf ("%d presets given a pattern, %s\n", made, written ? "written" : "NOT written");
    return written ? 0 : 1;
}
