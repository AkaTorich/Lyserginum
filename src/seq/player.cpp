#include "player.h"

#include "engine/calibration.h"

#include <cmath>

namespace lyserginum
{
    namespace
    {
        constexpr double kBendSemitones = 2.0;

        void push (std::vector<LineEvent>& events, int offset, LineEvent::Kind kind, double value)
        {
            LineEvent e;
            e.offset = offset;
            e.kind = kind;
            e.value = value;
            events.push_back (e);
        }
    }

    void Player::prepare (double sampleRate)
    {
        sampleRate_ = sampleRate;
        held_.reserve (128);
        reset();
    }

    void Player::reset()
    {
        held_.clear();
        bend_ = 0.0;
        sounding_ = -1;
        gate_ = false;
        wasRunning_ = wasMoving_ = previousSlide_ = false;
        position_ = 0.0;
        expectedPpq_ = -1e9;
    }

    void Player::release (int offset, std::vector<LineEvent>& events)
    {
        push (events, offset, LineEvent::kGate, 0.0);
        push (events, offset, LineEvent::kSlide, 0.0);
        push (events, offset, LineEvent::kAccent, 0.0);
        gate_ = false;
    }

    void Player::process (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, bool run, int accentVelocity,
                          Memory303& memory, SeqLink& link, int mode, int track, std::vector<LineEvent>& events,
                          std::vector<Click>& clicks)
    {
        if (run != wasRunning_)
        {
            release (0, events);
            held_.clear();
            sounding_ = -1;
            wasMoving_ = false;
            previousSlide_ = false;
            wasRunning_ = run;
        }
        if (run)
            sequence (midi, numSamples, clock, memory, link, mode, track, events, clicks);
        else
        {
            link.running.store (false, std::memory_order_relaxed);
            link.playingStep.store (-1, std::memory_order_relaxed);
            link.recording.store (false, std::memory_order_relaxed);
            keys (midi, accentVelocity, events);
        }
    }

    void Player::keys (const juce::MidiBuffer& midi, int accentVelocity, std::vector<LineEvent>& events)
    {
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const int at = meta.samplePosition;
            if (m.isNoteOn())
            {
                const int note = m.getNoteNumber();
                const bool legato = ! held_.empty() && gate_;
                held_.erase (std::remove (held_.begin(), held_.end(), note), held_.end());
                held_.push_back (note);
                sounding_ = note;
                push (events, at, LineEvent::kSlide, legato ? 1.0 : 0.0);
                push (events, at, LineEvent::kAccent, m.getVelocity() >= accentVelocity ? 1.0 : 0.0);
                push (events, at, LineEvent::kPitch, voltsOf (note + bend_));
                if (! legato)
                {
                    push (events, at, LineEvent::kGate, 1.0);
                    gate_ = true;
                }
            }
            else if (m.isNoteOff())
            {
                const int note = m.getNoteNumber();
                held_.erase (std::remove (held_.begin(), held_.end(), note), held_.end());
                if (note == sounding_)
                {
                    if (held_.empty())
                    {
                        push (events, at, LineEvent::kGate, 0.0);
                        gate_ = false;
                        sounding_ = -1;
                    }
                    else                          // back to the key still held, sliding
                    {
                        sounding_ = held_.back();
                        push (events, at, LineEvent::kSlide, 1.0);
                        push (events, at, LineEvent::kPitch, voltsOf (sounding_ + bend_));
                    }
                }
            }
            else if (m.isAllNotesOff() || m.isAllSoundOff())
            {
                held_.clear();
                sounding_ = -1;
                release (at, events);
            }
            else if (m.isPitchWheel())
            {
                bend_ = (m.getPitchWheelValue() - 8192) / 8192.0 * kBendSemitones;
                if (sounding_ >= 0)
                    push (events, at, LineEvent::kPitch, voltsOf (sounding_ + bend_));
            }
        }
    }

    // The measure that begins now: what the MODE selector and the panel ask for
    void Player::nextMeasure (bool first, Memory303& memory, SeqLink& link, int mode, int track)
    {
        const int start = Memory303::trackStart (track);
        auto takeChoice = [&]
        {
            section_ = juce::jlimit (0, 1, link.section.load());
            first_ = juce::jlimit (0, 7, link.first.load());
            last_ = juce::jlimit (first_, 7, link.last.load());
            at_ = first_;
            chosenSeen_ = link.chosenSerial.load();
        };
        auto chosenPattern = [&] (int group)
        {
            if (first || at_ > last_)                   // a change waits for the chain's end
            {
                if (first || link.chosenSerial.load() != chosenSeen_)
                    takeChoice();
                at_ = first_;
            }
            pattern_ = Memory303::patternOf (group, section_, at_++);
            shift_ = juce::jlimit (0, 12, link.shift.load());
        };

        if (mode == kPatternPlay || mode == kPatternWrite)
        {
            if (mode == kPatternWrite && link.chosenSerial.load() != chosenSeen_)
                at_ = last_ + 1;                        // writing: the newly chosen pattern at once
            chosenPattern (Memory303::groupOfTrack (track));
            if (mode == kPatternWrite)
                shift_ = 0;
            bar_ = -1;
        }
        else if (mode == kTrackWrite)
        {
            // the measure the panel stands at, over and over; a pattern chosen for it is heard instead
            pieceTrack_ = track;
            bar_ = link.bar.load() >= 0 ? link.bar.load() : start;
            if (link.audition.load())
            {
                if (link.chosenSerial.load() != chosenSeen_)
                    at_ = last_ + 1;
                chosenPattern (Memory303::groupOfTrack (track));
            }
            else
            {
                const Bar b = memory.bar (bar_);
                pattern_ = b.pattern < 0 ? -1 : Memory303::patternOf (Memory303::groupOfTrack (track), b.pattern / 8, b.pattern % 8);
                shift_ = b.shift;
                chosenSeen_ = link.chosenSerial.load();
                at_ = last_ + 1;
            }
        }
        else                                            // TRACK PLAY
        {
            if (first)
            {
                pieceTrack_ = track;
                bar_ = link.bar.load() >= 0 ? link.bar.load() : start;
                dsSeen_ = link.dsSerial.load();
            }
            else if (link.dsSerial.load() != dsSeen_ && memory.segno (pieceTrack_) >= 0)
            {
                dsSeen_ = link.dsSerial.load();
                bar_ = memory.segno (pieceTrack_);      // D.S.: on from the segno measure
            }
            else if (bar_ >= memory.lastBar (pieceTrack_))
            {
                pieceTrack_ = track;                    // D.C.: from the top, of the track the selector now names
                bar_ = start;
            }
            else
                ++bar_;
            dsSeen_ = link.dsSerial.load();
            const Bar b = memory.bar (bar_);
            const int group = Memory303::groupOfTrack (pieceTrack_);
            pattern_ = b.pattern < 0 ? -1 : Memory303::patternOf (group, b.pattern / 8, b.pattern % 8);
            shift_ = b.shift;
            link.bar.store (bar_, std::memory_order_relaxed);
        }

        memory.compile (pattern_, measure_);
        link.playingBar.store (bar_, std::memory_order_relaxed);
        link.playingPattern.store (pattern_, std::memory_order_relaxed);
        link.playingShift.store (shift_, std::memory_order_relaxed);
        link.playingCount.store (measure_.count, std::memory_order_relaxed);

        // a measure tapped full is written: the pattern plays
        if (link.recording.load())
        {
            link.recording.store (false);
            link.tapArmed.store (false);
        }
        lastTapStep_ = -1;
    }

    void Player::sequence (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, Memory303& memory, SeqLink& link,
                           int mode, int track, std::vector<LineEvent>& events, std::vector<Click>& clicks)
    {
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn())
                transpose_ = m.getNoteNumber() - 60;
        }

        // the position in beats at the block's start, and how far a sample moves it
        const bool followHost = clock.hostHasPosition && ! clock.internal;
        bool moving = true, jumped = false;
        double b0, perSample;
        if (followHost)
        {
            moving = clock.hostPlaying;
            b0 = clock.hostPpq;
            perSample = clock.hostBpm / 60.0 / sampleRate_;
            if (moving && wasMoving_ && std::abs (clock.hostPpq - expectedPpq_) > 0.01)
            {
                release (0, events);              // the host jumped (a loop, a click on its ruler)
                previousSlide_ = false;
                jumped = true;
            }
            expectedPpq_ = clock.hostPpq + numSamples * perSample;
        }
        else
        {
            if (! wasMoving_)
                position_ = 0.0;
            b0 = position_;
            perSample = clock.internalBpm / 60.0 / sampleRate_;
            position_ += numSamples * perSample;
        }

        if (! moving)
        {
            if (wasMoving_)
                release (0, events);
            wasMoving_ = false;
            link.running.store (false, std::memory_order_relaxed);
            link.playingStep.store (-1, std::memory_order_relaxed);
            return;
        }
        auto lengthOf = [&] { return measure_.count * (measure_.triplet ? 1.0 / 3.0 : 0.25); };
        if (! wasMoving_)
        {
            previousSlide_ = false;
            tapSeen_ = link.tapDowns.load();
            nextMeasure (true, memory, link, mode, track);
            measureStart_ = followHost ? std::floor (b0 / lengthOf()) * lengthOf() : b0;
        }
        else if (jumped)
            measureStart_ = std::floor (b0 / lengthOf()) * lengthOf();
        wasMoving_ = true;
        link.running.store (true, std::memory_order_relaxed);

        const double b1 = b0 + numSamples * perSample;
        auto offsetOf = [&] (double t) { return juce::jlimit (0, numSamples - 1, (int) ((t - b0) / perSample)); };
        const bool tapping = mode == kPatternWrite && link.tapArmed.load();

        // the time is being tapped: a tap writes "a note begins" at the step it falls nearest to
        if (tapping && pattern_ >= 0)
        {
            const double stepBeats = measure_.triplet ? 1.0 / 3.0 : 0.25;
            const int downs = link.tapDowns.load();
            if (downs != tapSeen_)
            {
                tapSeen_ = downs;
                const int step = juce::jlimit (0, measure_.count - 1, (int) std::floor ((b0 - measureStart_) / stepBeats + 0.5) % measure_.count);
                memory.setTime (pattern_, step, Step::kNote);
                // with sustain, every step since the tap before goes on
                if (link.sustain.load() && lastTapStep_ >= 0)
                    for (int s = lastTapStep_ + 1; s < step; ++s)
                        memory.setTime (pattern_, s, Step::kTie);
                lastTapStep_ = step;
                link.recording.store (true);
            }
            memory.compile (pattern_, measure_);
        }

        double t0 = b0;
        for (int guard = 0; guard < 64; ++guard)
        {
            const double stepBeats = measure_.triplet ? 1.0 / 3.0 : 0.25;
            const int length = measure_.count;
            const double end = measureStart_ + length * stepBeats;
            const double until = std::min (b1, end);

            for (long long k = std::max (0LL, (long long) std::floor ((t0 - measureStart_) / stepBeats)); k < length; ++k)
            {
                const double on = measureStart_ + (double) k * stepBeats, off = on + fit::kGateFraction * stepBeats;
                if (on >= until)
                    break;
                Step step = measure_.steps[(size_t) k];

                if (on >= t0)
                {
                    const int at = offsetOf (on);
                    if (tapping)
                    {
                        // the metronome: every eighth (every quarter with triplets), the first one lower
                        if (k % (measure_.triplet ? 3 : 2) == 0)
                            clicks.push_back ({ at, k == 0 });
                        // a tapped note lasts while TAP is held, or with sustain up to the next tap
                        const bool heldOn = link.sustain.load() || link.tapDowns.load() != link.tapUps.load();
                        if (lastTapStep_ >= 0 && k > lastTapStep_ && heldOn && pattern_ >= 0)
                        {
                            memory.setTime (pattern_, (int) k, Step::kTie);
                            memory.compile (pattern_, measure_);
                            step = measure_.steps[(size_t) k];
                        }
                    }
                    // SLIDE comes on with the note after a slid step and stays on until that note ends, however many
                    // steps it is tied over (R. Whittle's second rule, docs/sources/devilfish/303-slide.html)
                    if (step.gate != Step::kTie)
                        push (events, at, LineEvent::kSlide, previousSlide_ ? 1.0 : 0.0);
                    if (step.gate == Step::kNote)
                    {
                        push (events, at, LineEvent::kAccent, step.accent ? 1.0 : 0.0);
                        push (events, at, LineEvent::kPitch, 2.0 + (step.note + 12 * step.octave + shift_ + transpose_) / 12.0);
                        push (events, at, LineEvent::kGate, 1.0);
                        gate_ = true;
                    }
                    link.playingStep.store ((int) k, std::memory_order_relaxed);
                }
                if (off >= t0 && off < until)
                {
                    const int at = offsetOf (off);
                    const bool sounding = step.gate != Step::kRest;
                    const bool tied = k + 1 < length && measure_.steps[(size_t) (k + 1)].gate == Step::kTie;
                    if (! (sounding && (step.slide || tied)))
                    {
                        push (events, at, LineEvent::kGate, 0.0);
                        gate_ = false;
                    }
                    previousSlide_ = sounding && step.slide;
                }
            }

            if (b1 < end)
                break;
            measureStart_ = end;                    // the measure is over
            t0 = end;
            nextMeasure (false, memory, link, mode, track);
        }
    }
}
