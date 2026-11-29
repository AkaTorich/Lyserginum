#include "arp_articulation.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace lyserginum::arp_articulation
{
    using Note = ArpSequencer::Note;

    void accents (std::vector<Note>& notes, float amount, int accentVelocity)
    {
        if (notes.empty())
            return;
        accentVelocity = juce::jlimit (2, 127, accentVelocity);
        std::vector<int> order (notes.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = (int) i;
        // the strongest first; of equal notes the earlier one
        std::stable_sort (order.begin(), order.end(), [&] (int a, int b)
        {
            if (notes[(size_t) a].velocity != notes[(size_t) b].velocity)
                return notes[(size_t) a].velocity > notes[(size_t) b].velocity;
            return notes[(size_t) a].start < notes[(size_t) b].start;
        });
        const int count = juce::jlimit (0, (int) notes.size(), juce::roundToInt (amount * (float) notes.size()));
        for (int rank = 0; rank < (int) order.size(); ++rank)
        {
            Note& note = notes[(size_t) order[(size_t) rank]];
            if (rank < count)
                note.velocity = juce::jlimit (accentVelocity, 127, std::max (note.velocity, accentVelocity));
            else
                note.velocity = juce::jlimit (1, accentVelocity - 1, note.velocity);
        }
    }

    void slides (std::vector<Note>& notes, float amount)
    {
        for (Note& note : notes)
            note.slide = false;
        if (notes.empty() || amount <= 0.0f)
            return;

        struct Candidate
        {
            int index;
            int cost;
        };
        std::vector<Candidate> candidates;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            const Note& note = notes[i];
            // the note that follows: the earliest one starting after this one
            int next = -1;
            for (size_t j = 0; j < notes.size(); ++j)
                if (notes[j].start > note.start && (next < 0 || notes[j].start < notes[(size_t) next].start))
                    next = (int) j;
            if (next < 0)
                continue;
            const Note& following = notes[(size_t) next];
            if (following.midi == note.midi || following.start > note.start + note.length)
                continue;
            const int interval = std::abs (following.midi - note.midi);
            const int onBeat = note.start % 4 == 0 ? 6 : note.start % 2 == 0 ? 2 : 0;
            candidates.push_back ({ (int) i, interval * 2 + onBeat });
        }
        std::stable_sort (candidates.begin(), candidates.end(), [] (const Candidate& a, const Candidate& b) { return a.cost < b.cost; });
        const int count = juce::jlimit (0, (int) candidates.size(), juce::roundToInt (amount * (float) notes.size()));
        for (int i = 0; i < count; ++i)
            notes[(size_t) candidates[(size_t) i].index].slide = true;
    }
}
