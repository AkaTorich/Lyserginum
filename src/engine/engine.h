// Lyserginum: the engine the plugin talks to. It takes where the knobs stand (and glides to it, so a moved knob does
// not step), the sequencer's four lines as events inside a block (gate, accent, slide, pitch voltage), and renders.
#pragma once

#include "voice.h"

namespace lyserginum
{
    struct LineEvent
    {
        enum Kind { kGate, kAccent, kSlide, kPitch };
        int offset = 0;                 // samples into the block
        Kind kind = kGate;
        double value = 0.0;             // 0 / 1 for the lines, volts for the pitch (2.000 V is low C, 1 V an octave)
    };

    class Engine
    {
    public:
        void prepare (double sampleRate, int oversampling = 0);
        void reset();

        void setSettings (const Settings& target);
        // events must be in the order of their offsets
        void render (float* out, int numSamples, const LineEvent* events, int numEvents);

        bool silent() const                     { return voice_.silent() && voice_.lines().settled(); }
        const Voice& voice() const              { return voice_; }
        Voice& voice()                          { return voice_; }

    private:
        void glide();

        Voice voice_;
        Settings target_, current_;
        double glideStep_ = 1.0;
        bool gliding_ = false, first_ = true;
    };
}
