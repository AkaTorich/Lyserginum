// Lyserginum: ACCENT and SLIDE of the ARP tab: which notes of a melody are accented and which slide into the next.
// Not random: the choice follows the music.
// - ACCENT: the strongest notes (as VELOCITY laid them: downbeats, the peak of a phrase) are lifted to the synth's
//   accent velocity and above; every other note is kept under it.
// - SLIDE: a note may slide when the next note follows it without a gap and has another pitch. Small steps slide
//   first (a second before a fifth), notes off the beat before notes on it.
// `amount` 0..1 is the share of the notes that get it.
#pragma once

#include "arp_sequencer.h"

namespace lyserginum::arp_articulation
{
    void accents (std::vector<ArpSequencer::Note>& notes, float amount, int accentVelocity);
    void slides (std::vector<ArpSequencer::Note>& notes, float amount);
}
