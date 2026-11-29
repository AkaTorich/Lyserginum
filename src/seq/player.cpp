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

        int wrap (long long k, int length)
        {
            const long long m = k % length;
            return (int) (m < 0 ? m + length : m);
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
        currentStep_.store (-1);
    }

    void Player::release (int offset, std::vector<LineEvent>& events)
    {
        push (events, offset, LineEvent::kGate, 0.0);
        push (events, offset, LineEvent::kSlide, 0.0);
        push (events, offset, LineEvent::kAccent, 0.0);
        gate_ = false;
    }

    void Player::process (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, bool run, int accentVelocity,
                          const Pattern& pattern, std::vector<LineEvent>& events)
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
            sequence (midi, numSamples, clock, pattern, events);
        else
        {
            currentStep_.store (-1, std::memory_order_relaxed);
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

    void Player::sequence (const juce::MidiBuffer& midi, int numSamples, const Clock& clock, const Pattern& pattern,
                           std::vector<LineEvent>& events)
    {
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn())
                transpose_ = m.getNoteNumber() - 60;
        }

        // the position in sixteenths at the block's start, and how far a sample moves it
        const bool followHost = clock.hostHasPosition && ! clock.internal;
        bool moving = true;
        double p0, perSample;
        if (followHost)
        {
            moving = clock.hostPlaying;
            p0 = clock.hostPpq * 4.0;
            perSample = clock.hostBpm / 60.0 * 4.0 / sampleRate_;
            if (moving && wasMoving_ && std::abs (clock.hostPpq - expectedPpq_) > 0.01)
            {
                release (0, events);              // the host jumped (a loop, a click on its ruler)
                previousSlide_ = false;
            }
            expectedPpq_ = clock.hostPpq + numSamples * clock.hostBpm / 60.0 / sampleRate_;
        }
        else
        {
            if (! wasMoving_)
                position_ = 0.0;
            p0 = position_;
            perSample = clock.internalBpm / 60.0 * 4.0 / sampleRate_;
            position_ += numSamples * perSample;
        }

        if (! moving)
        {
            if (wasMoving_)
                release (0, events);
            wasMoving_ = false;
            currentStep_.store (-1, std::memory_order_relaxed);
            return;
        }
        if (! wasMoving_)
            previousSlide_ = false;
        wasMoving_ = true;

        const double p1 = p0 + numSamples * perSample;
        const int length = pattern.length();
        auto offsetOf = [&] (double t) { return juce::jlimit (0, numSamples - 1, (int) ((t - p0) / perSample)); };

        for (long long k = (long long) std::floor (p0); k <= (long long) std::floor (p1); ++k)
        {
            const Step step = pattern.step (wrap (k, length));
            const double on = (double) k, off = (double) k + fit::kGateFraction;

            if (on >= p0 && on < p1)
            {
                const int at = offsetOf (on);
                // SLIDE comes on with the note after a slid step and stays on until that note ends, however many
                // steps it is tied over (R. Whittle's second rule, docs/sources/devilfish/303-slide.html)
                if (step.gate != Step::kTie)
                    push (events, at, LineEvent::kSlide, previousSlide_ ? 1.0 : 0.0);
                if (step.gate == Step::kNote)
                {
                    push (events, at, LineEvent::kAccent, step.accent ? 1.0 : 0.0);
                    push (events, at, LineEvent::kPitch, 2.0 + (step.note + 12 * step.octave + transpose_) / 12.0);
                    push (events, at, LineEvent::kGate, 1.0);
                    gate_ = true;
                }
                currentStep_.store (wrap (k, length), std::memory_order_relaxed);
            }
            if (off >= p0 && off < p1)
            {
                const int at = offsetOf (off);
                const Step next = pattern.step (wrap (k + 1, length));
                const bool sounding = step.gate != Step::kRest;
                const bool hold = sounding && (step.slide || next.gate == Step::kTie);
                if (! hold)
                {
                    push (events, at, LineEvent::kGate, 0.0);
                    gate_ = false;
                }
                previousSlide_ = sounding && step.slide;
            }
        }
    }
}
