#include "engine.h"

namespace acidum
{
    namespace
    {
        constexpr int kChunk = 32;                         // the knobs are read this often, in samples
        constexpr double kGlideSeconds = 0.004;

        // the knobs that glide; the switches jump
        double Settings::* const kKnobs[] = {
            &Settings::tune, &Settings::cutoff, &Settings::resonance, &Settings::envMod, &Settings::decay,
            &Settings::accent, &Settings::volume, &Settings::overdrive, &Settings::accentDecay, &Settings::softAttack,
            &Settings::ampDecay, &Settings::slideTime, &Settings::tracking, &Settings::filterFm };
    }

    void Engine::prepare (double sampleRate, int oversampling)
    {
        glideStep_ = 1.0 - std::exp (-kChunk / (kGlideSeconds * sampleRate));
        voice_.prepare (sampleRate, oversampling);
        first_ = true;
    }

    void Engine::reset()
    {
        voice_.reset();
    }

    void Engine::setSettings (const Settings& target)
    {
        target_ = target;
        if (first_)
        {
            first_ = false;
            current_ = target;
            voice_.setSettings (current_);
            gliding_ = false;
            return;
        }
        gliding_ = true;
    }

    void Engine::glide()
    {
        bool moving = false;
        const Settings before = current_;
        Settings next = target_;                           // the switches at once
        for (auto knob : kKnobs)
        {
            const double from = before.*knob, to = target_.*knob;
            double value = from + (to - from) * glideStep_;
            if (std::abs (to - value) < 1e-5)
                value = to;
            else
                moving = true;
            next.*knob = value;
        }
        current_ = next;
        voice_.setSettings (current_);
        gliding_ = moving;
    }

    void Engine::render (float* out, int numSamples, const LineEvent* events, int numEvents)
    {
        int position = 0, nextEvent = 0;
        while (position < numSamples)
        {
            while (nextEvent < numEvents && events[nextEvent].offset <= position)
            {
                const auto& e = events[nextEvent++];
                auto& lines = voice_.lines();
                switch (e.kind)
                {
                    case LineEvent::kGate:      lines.setGate (e.value > 0.5); break;
                    case LineEvent::kAccent:    lines.setAccent (e.value > 0.5); break;
                    case LineEvent::kSlide:     lines.setSlide (e.value > 0.5); break;
                    case LineEvent::kPitch:     lines.setPitchVolts (e.value); break;
                }
            }
            if (gliding_)
                glide();

            int length = std::min (kChunk, numSamples - position);
            if (nextEvent < numEvents)
                length = std::min (length, std::max (1, events[nextEvent].offset - position));
            voice_.render (out + position, length);
            position += length;
        }
        // events at or past the block's end still take effect
        while (nextEvent < numEvents)
        {
            const auto& e = events[nextEvent++];
            auto& lines = voice_.lines();
            switch (e.kind)
            {
                case LineEvent::kGate:      lines.setGate (e.value > 0.5); break;
                case LineEvent::kAccent:    lines.setAccent (e.value > 0.5); break;
                case LineEvent::kSlide:     lines.setSlide (e.value > 0.5); break;
                case LineEvent::kPitch:     lines.setPitchVolts (e.value); break;
            }
        }
    }
}
