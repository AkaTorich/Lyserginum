#include "console303.h"

namespace lyserginum
{
    namespace
    {
        const int kWhiteNotes[8] = { 0, 2, 4, 5, 7, 9, 11, 12 };
    }

    Console303::Console303 (Memory303& memory, SeqLink& link) : memory_ (memory), link_ (link) {}

    int Console303::numberOfKey (int note)
    {
        for (int i = 0; i < 8; ++i)
            if (kWhiteNotes[i] == note)
                return i;
        return -1;
    }

    void Console303::setKnobs (int mode, int track)
    {
        mode = juce::jlimit (0, 3, mode);
        track = juce::jlimit (0, Memory303::kTracks - 1, track);
        if (mode != mode_)
        {
            // another mode: everything half done is dropped
            sub_ = kNormal;
            dcPending_ = false;
            link_.audition.store (false);
            link_.tapArmed.store (false);
            link_.recording.store (false);
            link_.shift.store (0);
            if (! running())
                link_.bar.store (-1);
        }
        if (track != track_ && ! running())
            link_.bar.store (-1);
        mode_ = mode;
        track_ = track;
    }

    int Console303::selectedPattern() const
    {
        return Memory303::patternOf (group(), juce::jlimit (0, 1, link_.section.load()), juce::jlimit (0, 7, link_.first.load()));
    }

    int Console303::currentBar() const
    {
        const int bar = running() && mode_ == kTrackPlay ? link_.playingBar.load() : link_.bar.load();
        return bar >= start() && bar < Memory303::trackEnd (track_) ? bar : start();
    }

    bool Console303::whiteHeld (int except) const
    {
        for (int i = 0; i < 8; ++i)
            if (i != except && held_[kKey + kWhiteNotes[i]])
                return true;
        return false;
    }

    void Console303::choose (int number)
    {
        // two keys of one block (1 ... 4 or 5 ... 8) held together: a chain from the lower to the higher
        int first = number, last = number;
        if (mode_ != kPatternWrite)
            for (int i = 0; i < 8; ++i)
                if (i != number && i / 4 == number / 4 && held_[kKey + kWhiteNotes[i]])
                {
                    first = juce::jmin (first, i);
                    last = juce::jmax (last, i);
                }
        link_.first.store (first);
        link_.last.store (last);
        link_.shift.store (0);                          // another pattern: the shift is gone
        link_.chosenSerial.fetch_add (1);
    }

    void Console303::chooseSection (int section)
    {
        link_.section.store (section);
        link_.shift.store (0);
        link_.chosenSerial.fetch_add (1);
    }

    void Console303::sound (const Pitch& pitch)
    {
        if (noteOn && ! running())
            noteOn (36 + pitch.note + 12 * pitch.octave, pitch.accent);
    }

    void Console303::press (int sw)
    {
        if (sw < 0 || sw >= kNumSwitches)
            return;
        held_[sw] = true;
        if (mode_ == kPatternWrite)
            patternWrite (sw);
        else if (mode_ == kPatternPlay)
            patternPlay (sw);
        else
            track (sw);
    }

    void Console303::release (int sw)
    {
        if (sw < 0 || sw >= kNumSwitches)
            return;
        const bool was = held_[sw];
        held_[sw] = false;
        if (! was)
            return;
        if ((sw >= kKey || sw == kTap) && noteOff)
            noteOff();
        if (sw == kTap)
        {
            if (link_.tapArmed.load())
                link_.tapUps.store (link_.tapDowns.load());
            if (timeDone_)                              // the last step was looked at: NORMAL MODE
            {
                timeDone_ = false;
                sub_ = kNormal;
            }
        }
        // BAR let go: the track stands at the measure that was named
        if (sw == kFunction && (mode_ == kTrackWrite || mode_ == kTrackPlay) && barTyped_ && ! running())
        {
            const int number = barHundreds_ + barDigits_;
            const int last = memory_.lastBar (track_);
            link_.bar.store (juce::jlimit (start(), juce::jmax (start(), last), start() + number - 1));
            link_.audition.store (false);
        }
        if (sw == kFunction)
            barTyped_ = false;
    }

    // ---- PATTERN WRITE ----

    void Console303::patternWrite (int sw)
    {
        const int pattern = selectedPattern();
        const int note = sw - kKey, number = sw >= kKey ? numberOfKey (note) : -1;
        const bool function = held_[kFunction] && sw != kFunction;

        if (sw == kFunction)
        {
            sub_ = kNormal;
            stepCount_ = 0;
            return;
        }
        if (function && sw == kDown)                    // STEP: once for every step
        {
            memory_.setSteps (pattern, ++stepCount_);
            return;
        }
        if (function && sw == kUp)                      // the triplet sign: 3 steps to a beat, 12 steps
        {
            memory_.setTriplet (pattern, true);
            memory_.setSteps (pattern, 12);
            return;
        }
        if (sw == kPitch)
        {
            sub_ = kPitchSub;
            place_ = 0;
            shownPitch_ = -1;
            return;
        }
        if (sw == kTime)
        {
            sub_ = kTimeSub;
            place_ = 0;
            shownStep_ = -1;
            timeDone_ = false;
            return;
        }
        if (sw == kClear)
        {
            if (running())
            {
                // the time is tapped anew: the pitches stay, the metronome ticks
                memory_.clearTime (pattern);
                link_.tapUps.store (link_.tapDowns.load());
                link_.recording.store (false);
                link_.tapArmed.store (true);
                sub_ = kNormal;
            }
            else
                for (int i = 0; i < 8; ++i)
                    if (held_[kKey + kWhiteNotes[i]])       // the pattern's key held: that pattern is cleared
                        memory_.clear (Memory303::patternOf (group(), link_.section.load(), i));
            return;
        }

        if (sub_ == kPitchSub)
        {
            if (sw >= kKey)
            {
                Pitch pitch;
                pitch.note = note;
                pitch.octave = held_[kDown] ? -1 : held_[kUp] ? 1 : 0;
                memory_.setPitch (pattern, place_, pitch);      // a pitch written anew has no accent and no slide
                shownPitch_ = place_;
                sound (pitch);
                place_ = (place_ + 1) % Memory303::kPlaces;
            }
            else if (sw == kBack)
                place_ = juce::jmax (0, place_ - 1);
            else if (sw == kTap)
            {
                shownPitch_ = place_;
                sound (memory_.pitch (pattern, place_));
                place_ = (place_ + 1) % Memory303::kPlaces;
            }
            else if (held_[kTap] && shownPitch_ >= 0 && (sw == kAccent || sw == kSlide || sw == kDown || sw == kUp))
            {
                Pitch pitch = memory_.pitch (pattern, shownPitch_);
                if (sw == kAccent)      pitch.accent = ! pitch.accent;
                else if (sw == kSlide)  pitch.slide = ! pitch.slide;
                else if (sw == kDown)   pitch.octave = pitch.octave < 0 ? 0 : -1;
                else                    pitch.octave = pitch.octave > 0 ? 0 : 1;
                memory_.setPitch (pattern, shownPitch_, pitch);
            }
            return;
        }

        if (sub_ == kTimeSub)
        {
            const int count = memory_.steps (pattern);
            if (sw == kDown || sw == kUp || sw == kAccent)
            {
                // a note begins, the note goes on, rest; "goes on" at the very beginning is written as a note
                const int sign = sw == kDown ? Step::kNote : sw == kUp ? (place_ == 0 ? Step::kNote : Step::kTie) : Step::kRest;
                memory_.setTime (pattern, place_, sign);
                shownStep_ = place_;
                if (++place_ >= count)
                    sub_ = kNormal;
            }
            else if (sw == kTap)
            {
                shownStep_ = place_;
                if (++place_ >= count)
                    timeDone_ = true;
            }
            else if (sw == kBack)
                place_ = juce::jmax (0, place_ - 1);
            return;
        }

        // NORMAL MODE
        if (sw == kTap && running() && link_.tapArmed.load())
        {
            link_.sustain.store (whiteHeld());
            link_.tapDowns.fetch_add (1);
        }
        else if (number >= 0 && ! link_.tapArmed.load())
            choose (number);
        else if ((sw == kAccent || sw == kSlide) && ! function)
            chooseSection (sw == kSlide ? 1 : 0);
    }

    // ---- PATTERN PLAY ----

    void Console303::patternPlay (int sw)
    {
        const int note = sw - kKey, number = sw >= kKey ? numberOfKey (note) : -1;
        if (sw >= kKey && held_[kPitch])
        {
            // the shift (C: none); stopped, also the pitch TAP sounds for tuning
            link_.shift.store (note);
            link_.shiftSerial.fetch_add (1);
            tuneNote_ = note;
        }
        else if (number >= 0)
            choose (number);
        else if (sw == kAccent || sw == kSlide)
            chooseSection (sw == kSlide ? 1 : 0);
        else if (sw == kTap && ! running())
        {
            Pitch pitch;
            pitch.note = tuneNote_;
            sound (pitch);
        }
    }

    // ---- TRACK WRITE and TRACK PLAY ----

    void Console303::barDigit (int sw)
    {
        const int number = sw >= kKey ? numberOfKey (sw - kKey) : -1;
        if (sw == kAccent)          barHundreds_ = 100;
        else if (sw == kSlide)      barHundreds_ = 200;
        else
        {
            const int digit = number >= 0 ? number + 1 : sw == kDown ? 9 : sw == kUp ? 0 : -1;
            if (digit < 0)
                return;
            barDigits_ = (barDigits_ % 10) * 10 + digit;
        }
        barTyped_ = true;
    }

    void Console303::track (int sw)
    {
        const int note = sw - kKey, number = sw >= kKey ? numberOfKey (note) : -1;
        const bool function = held_[kFunction] && sw != kFunction;
        const int end = Memory303::trackEnd (track_);

        if (sw == kFunction)
        {
            barHundreds_ = barDigits_ = 0;
            barTyped_ = false;
            return;
        }
        if (function)
        {
            if (running())
                return;
            if (mode_ == kTrackWrite && sw == kKey + 1)         // DEL
                memory_.deleteBar (track_, currentBar());
            else if (mode_ == kTrackWrite && sw == kKey + 3)    // INS
                memory_.insertBar (track_, currentBar());
            else
                barDigit (sw);
            return;
        }
        if (sw == kClear)
        {
            if (running() && mode_ == kTrackWrite)
                dcPending_ = true;                              // D.C.: the measure written next is the last
            else if (! running())
            {
                link_.bar.store (start());                      // BAR RESET
                link_.audition.store (false);
            }
            return;
        }

        if (mode_ == kTrackPlay)
        {
            if (sw == kTap && running())
                link_.dsSerial.fetch_add (1);                   // D.S.
            return;
        }

        // TRACK WRITE
        if (sw >= kKey && held_[kPitch])
        {
            if (! link_.audition.load())
            {
                // the shift of what stands in the measure
                const Bar b = memory_.bar (currentBar());
                if (b.pattern >= 0)
                {
                    link_.section.store (b.pattern / 8);
                    link_.first.store (b.pattern % 8);
                    link_.last.store (b.pattern % 8);
                    link_.chosenSerial.fetch_add (1);
                }
            }
            link_.shift.store (note);
            link_.shiftSerial.fetch_add (1);
            link_.audition.store (true);
        }
        else if (number >= 0)
        {
            choose (number);
            link_.audition.store (true);
        }
        else if (sw == kAccent || sw == kSlide)
        {
            chooseSection (sw == kSlide ? 1 : 0);
            link_.audition.store (true);
        }
        else if (sw == kBack && running())
            memory_.setSegno (track_, currentBar());
        else if (sw == kTap)
        {
            // WRITE/NEXT: what was chosen goes into the measure (a chain: a measure for every pattern), then on
            int bar = currentBar(), written = bar;
            if (link_.audition.load())
            {
                const int section = link_.section.load(), shift = link_.shift.load();
                for (int k = link_.first.load(); k <= link_.last.load() && bar < end; ++k)
                {
                    memory_.setBar (bar, { section * 8 + k, shift });
                    written = bar++;
                }
            }
            else
                ++bar;
            if (dcPending_)
            {
                memory_.setDc (track_, written);
                dcPending_ = false;
            }
            link_.bar.store (juce::jmin (end - 1, bar));
            link_.shift.store (0);
            link_.audition.store (false);
        }
    }

    // ---- the lamps ----

    Console303::Lamps Console303::lamps (bool blink) const
    {
        Lamps l;
        const bool pitchHeld = held_[kPitch];
        l.pitch = (mode_ == kPatternWrite && sub_ == kPitchSub) || (mode_ != kPatternWrite && pitchHeld);
        l.time = mode_ == kPatternWrite && sub_ == kTimeSub;
        l.normal = ! l.pitch && ! l.time;
        auto digit = [&] (int d, bool on)
        {
            if (d >= 1 && d <= 8)   l.key[kWhiteNotes[d - 1]] = on;
            else if (d == 9)        l.down = on;
            else if (d == 0)        l.up = on;
        };

        const bool trackMode = mode_ == kTrackWrite || mode_ == kTrackPlay;
        if (trackMode && held_[kFunction])
        {
            // BAR: the measure's number; the last figure flashes
            const int number = barTyped_ ? barHundreds_ + barDigits_ : currentBar() - start() + 1;
            l.accent = number / 100 == 1;
            l.slide = number / 100 == 2;
            if (number % 100 >= 10)
                digit ((number / 10) % 10, true);
            digit (number % 10, blink);
            return l;
        }
        if (mode_ == kPatternWrite && sub_ == kPitchSub)
        {
            if (shownPitch_ >= 0)
            {
                const Pitch p = memory_.pitch (selectedPattern(), shownPitch_);
                l.key[p.note] = true;
                l.down = p.octave < 0;
                l.up = p.octave > 0;
                l.accent = p.accent;
                l.slide = p.slide;
            }
            return l;
        }
        if (mode_ == kPatternWrite && sub_ == kTimeSub)
        {
            if (shownStep_ >= 0)
            {
                const int sign = memory_.time (selectedPattern(), shownStep_);
                l.down = sign == Step::kNote;
                l.up = sign == Step::kTie;
                l.accent = sign == Step::kRest;
            }
            return l;
        }
        if (mode_ == kPatternWrite && held_[kFunction])
        {
            l.down = stepCount_ > 0;
            l.up = memory_.triplet (selectedPattern());
            return l;
        }
        if (pitchHeld && mode_ != kPatternWrite)
        {
            // the shift: the key it was given by
            const int shift = running() ? link_.playingShift.load() : (mode_ == kTrackWrite ? memory_.bar (currentBar()).shift : link_.shift.load());
            l.key[juce::jlimit (0, 12, link_.audition.load() || mode_ == kPatternPlay ? link_.shift.load() : shift)] = true;
            return l;
        }

        // the pattern: the chosen one flashes, the rest of its chain are lit; the section's lamp is lit
        int section = link_.section.load(), first = link_.first.load(), last = link_.last.load(), flashing = first;
        const int playing = link_.playingPattern.load();
        if (running() && playing >= 0)
        {
            flashing = playing % 8;
            if (trackMode && ! link_.audition.load())
            {
                section = (playing / 8) % 2;
                first = last = flashing;
            }
        }
        else if (trackMode && ! link_.audition.load())
        {
            const Bar b = memory_.bar (currentBar());
            if (b.pattern < 0)
                return l;
            section = b.pattern / 8;
            first = last = flashing = b.pattern % 8;
        }
        for (int k = first; k <= last; ++k)
            l.key[kWhiteNotes[k]] = true;
        l.key[kWhiteNotes[juce::jlimit (0, 7, flashing)]] = blink;
        l.accent = section == 0;
        l.slide = section == 1;
        return l;
    }

    juce::String Console303::status() const
    {
        static const char* const groups[4] = { "I", "II", "III", "IV" };
        static const char* const modes[4] = { "TRACK WRITE", "TRACK PLAY", "PATT PLAY", "PATT WRITE" };
        juce::String text (modes[mode_]);
        if (mode_ == kTrackWrite || mode_ == kTrackPlay)
        {
            text << "  T" << (track_ + 1) << "  BAR " << (currentBar() - start() + 1) << " OF " << (memory_.lastBar (track_) - start() + 1);
            return text;
        }
        const int first = link_.first.load(), last = link_.last.load();
        text << "  " << groups[group()] << (link_.section.load() == 0 ? " A" : " B") << (first + 1);
        if (last > first)
            text << "-" << (last + 1);
        if (mode_ == kPatternWrite)
        {
            text << "  " << steps() << (memory_.triplet (selectedPattern()) ? " ST 3" : " ST");
            if (sub_ == kPitchSub)      text << "  PITCH " << (place_ + 1);
            else if (sub_ == kTimeSub)  text << "  TIME " << (place_ + 1);
            else if (link_.tapArmed.load()) text << "  TAP";
        }
        else if (link_.shift.load() > 0)
            text << "  +" << link_.shift.load();
        return text;
    }
}
