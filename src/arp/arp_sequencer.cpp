/* Taken from Corpuscular (a synthesizer based on Vital by Matt Tytel, GPLv3): src/common/arp_sequencer.cpp.
 * Modified for Wanderer, 2026, and for Lyserginum, 2026: JUCE names spelled out, the pattern kept as XML, no modulation of its length.
 *
 * This file is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "arp_sequencer.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace lyserginum
{
    namespace
    {
        constexpr int kArpDefaultLength = 16;
        constexpr int kArpDefaultRoot = 60;
    }

    juce::String ArpSequencer::rateName (int rate)
    {
        static const char* const names[] = { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4" };
        return names[juce::jlimit (0, (int) kNumRates - 1, rate)];
    }

    double ArpSequencer::rateFactor (int rate)
    {
        static const double factors[] = { 0.5, 2.0 / 3.0, 1.0, 4.0 / 3.0, 2.0, 4.0 };
        return factors[juce::jlimit (0, (int) kNumRates - 1, rate)];
    }

    ArpSequencer::ArpSequencer()
        : length_ (kArpDefaultLength), root_ (kArpDefaultRoot), enabled_ (false), latch_ (false), rate_ (k16th),
          octave_ (0), gate_ (0.85f), playhead_ (-1.0f), patternChanged_ (false), latchedTonic_ (-1),
          previousTranspose_ (0), wasActive_ (false), wasEnabled_ (false), freePosition_ (0.0),
          expectedHostPosition_ (-1.0)
    {
        output_.ensureSize (8192);
        held_.reserve (128);
        pendingOffs_.reserve (kMaxNotes);
        std::fill (std::begin (activeNotes_), std::end (activeNotes_), false);

        // Until something is generated: a plain tonic-fifth-octave figure
        std::vector<Note> notes;
        const int figure[] = { 0, 7, 12, 7 };
        for (int i = 0; i < 16; ++i)
            notes.push_back ({ kArpDefaultRoot + figure[i % 4], i, 1, 100 });
        setPattern (notes, kArpDefaultLength, kArpDefaultRoot);
    }

    void ArpSequencer::setPattern (const std::vector<Note>& notes, int length, int root)
    {
        const juce::ScopedLock lock (lock_);
        notes_.clear();
        for (const Note& note : notes)
        {
            if ((int) notes_.size() >= kMaxNotes)
                break;
            Note clean = note;
            clean.midi = juce::jlimit (0, 127, clean.midi);
            clean.start = juce::jlimit (0, kMaxSteps - 1, clean.start);
            clean.length = juce::jlimit (1, (int) kMaxSteps, clean.length);
            clean.velocity = juce::jlimit (1, 127, clean.velocity);
            notes_.push_back (clean);
        }
        length_ = juce::jlimit (1, (int) kMaxSteps, length);
        root_ = juce::jlimit (0, 127, root);
        rebuildSchedule();
        // Replaced while playing: the old pattern's sounding notes get their note offs on the next block
        patternChanged_.store (true);
    }

    std::vector<ArpSequencer::Note> ArpSequencer::getNotes() const
    {
        const juce::ScopedLock lock (lock_);
        return notes_;
    }

    int ArpSequencer::getLength() const
    {
        const juce::ScopedLock lock (lock_);
        return length_;
    }

    int ArpSequencer::getRoot() const
    {
        const juce::ScopedLock lock (lock_);
        return root_;
    }

    void ArpSequencer::setRate (int rate)
    {
        rate_.store (juce::jlimit (0, (int) kNumRates - 1, rate));
    }

    void ArpSequencer::setGate (float gate)
    {
        const juce::ScopedLock lock (lock_);
        gate_.store (juce::jlimit (0.05f, 1.0f, gate));
        rebuildSchedule();
    }

    void ArpSequencer::setUiState (const juce::StringPairArray& state)
    {
        const juce::ScopedLock lock (lock_);
        uiState_ = state;
    }

    juce::StringPairArray ArpSequencer::getUiState() const
    {
        const juce::ScopedLock lock (lock_);
        return uiState_;
    }

    // Called under lock_: note on/off times in steps; notes past the pattern's end are left out,
    // a note never overlaps the next note of the same pitch
    void ArpSequencer::rebuildSchedule()
    {
        schedule_.clear();
        const int length = length_;
        std::vector<Note> notes;
        for (const Note& note : notes_)
            if (note.start < length)
                notes.push_back (note);

        std::map<int, std::vector<int>> byPitch;
        for (int i = 0; i < (int) notes.size(); ++i)
            byPitch[notes[(size_t) i].midi].push_back (i);
        for (auto& pitch : byPitch)
        {
            std::vector<int>& indices = pitch.second;
            std::sort (indices.begin(), indices.end(), [&] (int a, int b) { return notes[(size_t) a].start < notes[(size_t) b].start; });
            for (size_t j = 0; j + 1 < indices.size(); ++j)
            {
                Note& current = notes[(size_t) indices[j]];
                const Note& next = notes[(size_t) indices[j + 1]];
                if (current.start + current.length > next.start)
                    current.length = std::max (1, next.start - current.start);
            }
        }

        const float gate = gate_.load();
        for (const Note& note : notes)
        {
            double end = note.start + std::max (0.05, std::min<double> (note.length, length - note.start) * gate);
            if (note.slide)
            {
                // a sliding note sounds until the next note of another pitch has begun: the synth then slides to it
                int next = length + 1;
                for (const Note& other : notes)
                    if (other.start > note.start && other.start < next && other.midi != note.midi)
                        next = other.start;
                if (next <= length)
                    end = std::max (end, next + kSlideOverlap);
            }
            schedule_.push_back ({ (double) note.start, true, note.midi, note.velocity, end - note.start });
            schedule_.push_back ({ end, false, note.midi, 0, 0.0 });
        }
        std::sort (schedule_.begin(), schedule_.end(), [] (const Event& a, const Event& b)
        {
            if (a.time != b.time)
                return a.time < b.time;
            return (a.on ? 1 : 0) < (b.on ? 1 : 0);
        });
    }

    bool ArpSequencer::writeMidiFile (const juce::File& file, const juce::String& trackName) const
    {
        static constexpr int kTicksPerQuarter = 960;

        juce::MidiMessageSequence track;
        int lengthTicks = 0;
        {
            const juce::ScopedLock lock (lock_);
            // A step is a sixteenth times the rate factor
            const double ticksPerStep = kTicksPerQuarter * rateFactor (rate_.load()) / 4.0;
            const int transpose = 12 * octave_.load();
            for (const Event& event : schedule_)
            {
                const int note = juce::jlimit (0, 127, event.note + transpose);
                const double time = std::round (event.time * ticksPerStep);
                if (event.on)
                    track.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::jlimit (1, 127, event.velocity)), time);
                else
                    track.addEvent (juce::MidiMessage::noteOff (1, note), time);
            }
            lengthTicks = juce::roundToInt (length_ * ticksPerStep);
        }

        track.addEvent (juce::MidiMessage::textMetaEvent (3, trackName), 0.0);
        track.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
        track.addEvent (juce::MidiMessage::endOfTrack(), lengthTicks);
        track.sort();
        track.updateMatchedPairs();

        juce::MidiFile midi;
        midi.setTicksPerQuarterNote (kTicksPerQuarter);
        midi.addTrack (track);

        file.deleteFile();
        juce::FileOutputStream stream (file);
        if (! stream.openedOk())
            return false;
        return midi.writeTo (stream, 1);
    }

    bool ArpSequencer::readMidiFile (const juce::File& file, int rate, std::vector<Note>& notes, int& length)
    {
        static constexpr int kStepsPerBar = 16;

        juce::FileInputStream stream (file);
        juce::MidiFile midi;
        if (! stream.openedOk() || ! midi.readFrom (stream) || midi.getTimeFormat() <= 0)
            return false;

        const double ticksPerStep = midi.getTimeFormat() * rateFactor (rate) / 4.0;
        double endTicks = 0.0;
        notes.clear();
        for (int t = 0; t < midi.getNumTracks(); ++t)
        {
            juce::MidiMessageSequence track (*midi.getTrack (t));
            track.updateMatchedPairs();
            for (int i = 0; i < track.getNumEvents(); ++i)
            {
                const juce::MidiMessage& message = track.getEventPointer (i)->message;
                const double time = message.getTimeStamp();
                if (message.isEndOfTrackMetaEvent())
                    endTicks = std::max (endTicks, time);
                if (! message.isNoteOn() || (int) notes.size() >= kMaxNotes)
                    continue;

                const double off = track.getTimeOfMatchingKeyUp (i);
                const int start = juce::roundToInt (time / ticksPerStep);
                const int steps = off > time ? std::max (1, juce::roundToInt ((off - time) / ticksPerStep)) : 1;
                if (start >= kMaxSteps)
                    continue;
                notes.push_back ({ message.getNoteNumber(), start, steps, (int) message.getVelocity() });
                endTicks = std::max (endTicks, off > time ? off : time + ticksPerStep);
            }
        }
        if (notes.empty())
            return false;

        // Whole bars that hold every note and the clip's own end
        const int endSteps = (int) std::ceil (endTicks / ticksPerStep - 1e-6);
        length = juce::jlimit (kStepsPerBar, (int) kMaxSteps, ((endSteps + kStepsPerBar - 1) / kStepsPerBar) * kStepsPerBar);
        return true;
    }

    std::unique_ptr<juce::XmlElement> ArpSequencer::toXml() const
    {
        const juce::ScopedLock lock (lock_);
        auto xml = std::make_unique<juce::XmlElement> (kXmlTag);
        xml->setAttribute ("enabled", enabled_.load() ? 1 : 0);
        xml->setAttribute ("latch", latch_.load() ? 1 : 0);
        xml->setAttribute ("rate", rate_.load());
        xml->setAttribute ("octave", octave_.load());
        xml->setAttribute ("gate", (double) gate_.load());
        xml->setAttribute ("length", length_);
        xml->setAttribute ("root", root_);

        // the notes as "pitch start length velocity" groups in one line of text
        juce::String text;
        for (const Note& note : notes_)
            text << note.midi << ' ' << note.start << ' ' << note.length << ' ' << note.velocity << ' ';
        xml->setAttribute ("notes", text.trimEnd());
        // which of the notes slide, by their place in the list above
        juce::String slides;
        for (size_t i = 0; i < notes_.size(); ++i)
            if (notes_[i].slide)
                slides << (int) i << ' ';
        xml->setAttribute ("slides", slides.trimEnd());

        auto* ui = xml->createNewChildElement ("ui");
        for (const auto& key : uiState_.getAllKeys())
            ui->setAttribute (key, uiState_[key]);
        return xml;
    }

    void ArpSequencer::fromXml (const juce::XmlElement& xml)
    {
        if (! xml.hasTagName (kXmlTag))
            return;

        std::vector<Note> notes;
        juce::StringArray numbers;
        numbers.addTokens (xml.getStringAttribute ("notes"), " ", "");
        numbers.removeEmptyStrings();
        for (int i = 0; i + 3 < numbers.size(); i += 4)
            notes.push_back ({ numbers[i].getIntValue(), numbers[i + 1].getIntValue(), numbers[i + 2].getIntValue(),
                               numbers[i + 3].getIntValue() });
        juce::StringArray slides;
        slides.addTokens (xml.getStringAttribute ("slides"), " ", "");
        slides.removeEmptyStrings();
        for (const auto& index : slides)
            if (index.getIntValue() >= 0 && index.getIntValue() < (int) notes.size())
                notes[(size_t) index.getIntValue()].slide = true;

        enabled_.store (xml.getIntAttribute ("enabled", enabled_.load() ? 1 : 0) != 0);
        latch_.store (xml.getIntAttribute ("latch", latch_.load() ? 1 : 0) != 0);
        setRate (xml.getIntAttribute ("rate", rate_.load()));
        setOctave (xml.getIntAttribute ("octave", octave_.load()));
        gate_.store (juce::jlimit (0.05f, 1.0f, (float) xml.getDoubleAttribute ("gate", gate_.load())));

        if (auto* ui = xml.getChildByName ("ui"))
        {
            juce::StringPairArray state;
            for (int i = 0; i < ui->getNumAttributes(); ++i)
                state.set (ui->getAttributeName (i), ui->getAttributeValue (i));
            setUiState (state);
        }

        setPattern (notes, xml.getIntAttribute ("length", kArpDefaultLength), xml.getIntAttribute ("root", kArpDefaultRoot));
    }

    void ArpSequencer::flush (juce::MidiBuffer& out, int sample)
    {
        pendingOffs_.clear();
        for (int note = 0; note < 128; ++note)
        {
            if (activeNotes_[note])
            {
                out.addEvent (juce::MidiMessage::noteOff (1, note), sample);
                activeNotes_[note] = false;
            }
        }
    }

    void ArpSequencer::process (juce::MidiBuffer& midi, int numSamples, double sampleRate, double bpm,
                                bool hostPlaying, double hostPpq)
    {
        const bool enabled = enabled_.load();
        if (! enabled)
        {
            if (wasEnabled_)
            {
                // Turned off: silence what the pattern still holds, then pass everything through as before
                output_.clear();
                flush (output_, 0);
                for (const juce::MidiMessageMetadata message : midi)
                    output_.addEvent (message.getMessage(), message.samplePosition);
                midi.swapWith (output_);
                held_.clear();
                latchedTonic_ = -1;
                wasActive_ = false;
                wasEnabled_ = false;
                playhead_.store (-1.0f);
            }
            return;
        }
        wasEnabled_ = true;

        // Notes in are the tonic; everything else goes on to the synth
        output_.clear();
        for (const juce::MidiMessageMetadata message : midi)
        {
            const juce::MidiMessage m = message.getMessage();
            if (m.isNoteOn())
            {
                held_.erase (std::remove (held_.begin(), held_.end(), m.getNoteNumber()), held_.end());
                held_.push_back (m.getNoteNumber());
                // Remembered at once: a short tap can press and release within one block
                latchedTonic_ = m.getNoteNumber();
            }
            else if (m.isNoteOff())
                held_.erase (std::remove (held_.begin(), held_.end(), m.getNoteNumber()), held_.end());
            else if (m.isAllNotesOff() || m.isAllSoundOff())
            {
                held_.clear();
                latchedTonic_ = -1;
                output_.addEvent (m, message.samplePosition);
            }
            else
                output_.addEvent (m, message.samplePosition);
        }

        if (! held_.empty())
            latchedTonic_ = held_.back();
        else if (! latch_.load())
            latchedTonic_ = -1;

        const juce::ScopedLock lock (lock_);
        const int tonic = held_.empty() ? latchedTonic_ : held_.back();
        const bool active = tonic >= 0 && ! schedule_.empty() && length_ > 0 && bpm > 0.0 && sampleRate > 0.0;
        if (! active)
        {
            if (wasActive_)
                flush (output_, 0);
            wasActive_ = false;
            expectedHostPosition_ = -1.0;
            playhead_.store (-1.0f);
            midi.swapWith (output_);
            return;
        }

        const int transpose = tonic - root_ + 12 * octave_.load();
        const bool patternChanged = patternChanged_.exchange (false);
        if (wasActive_ && (transpose != previousTranspose_ || patternChanged))
            flush (output_, 0);
        previousTranspose_ = transpose;

        const double factor = rateFactor (rate_.load());
        const double samplesPerStep = (60.0 / bpm / 4.0) * factor * sampleRate;
        const double blockSteps = numSamples / samplesPerStep;

        double blockStart;
        if (hostPlaying)
        {
            // Locked to the host's bar grid; a jump or loop in the host silences what was playing
            blockStart = hostPpq * 4.0 / factor;
            if (wasActive_ && expectedHostPosition_ >= 0.0 && std::abs (blockStart - expectedHostPosition_) > 0.01)
                flush (output_, 0);
            expectedHostPosition_ = blockStart + blockSteps;
        }
        else
        {
            if (! wasActive_)
                freePosition_ = 0.0;
            blockStart = freePosition_;
            expectedHostPosition_ = -1.0;
        }
        const double blockEnd = blockStart + blockSteps;
        const double length = length_;

        auto sampleAt = [&] (double time)
        {
            return (int) juce::jlimit (0.0, numSamples - 1.0, (time - blockStart) * samplesPerStep);
        };

        // Every note on knows when it ends (pendingOffs_), so a change of the pattern never leaves
        // a note hanging and never cuts the one that just began
        for (const Event& event : schedule_)
        {
            if (! event.on)
                continue;
            const int note = event.note + transpose;
            if (note < 0 || note > 127)
                continue;

            double cycle = std::ceil ((blockStart - event.time) / length);
            for (;; cycle += 1.0)
            {
                const double time = event.time + cycle * length;
                if (time >= blockEnd)
                    break;
                if (time < blockStart)
                    continue;

                const int sample = sampleAt (time);
                // The same pitch still sounding ends here, or earlier when its own end comes first
                bool ended = false;
                for (size_t i = 0; i < pendingOffs_.size(); ++i)
                {
                    if (pendingOffs_[i].note != note)
                        continue;
                    output_.addEvent (juce::MidiMessage::noteOff (1, note), sampleAt (std::min (pendingOffs_[i].time, time)));
                    pendingOffs_[i] = pendingOffs_.back();
                    pendingOffs_.pop_back();
                    ended = true;
                    break;
                }
                if (activeNotes_[note] && ! ended)
                    output_.addEvent (juce::MidiMessage::noteOff (1, note), sample);
                output_.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) event.velocity), sample);
                activeNotes_[note] = true;
                pendingOffs_.push_back ({ note, time + event.duration });
            }
        }

        for (size_t i = 0; i < pendingOffs_.size();)
        {
            if (pendingOffs_[i].time >= blockEnd)
            {
                ++i;
                continue;
            }
            const int note = pendingOffs_[i].note;
            if (activeNotes_[note])
            {
                output_.addEvent (juce::MidiMessage::noteOff (1, note), sampleAt (pendingOffs_[i].time));
                activeNotes_[note] = false;
            }
            pendingOffs_[i] = pendingOffs_.back();
            pendingOffs_.pop_back();
        }

        freePosition_ = blockEnd;
        wasActive_ = true;
        const double phase = std::fmod (blockStart, length);
        playhead_.store ((float) (phase < 0.0 ? phase + length : phase));
        midi.swapWith (output_);
    }
}
