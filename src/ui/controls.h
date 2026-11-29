// Lyserginum: the panel's moving parts. Each one is a part of the list in layout.h and a component of its own; it is
// opaque: it paints its own piece of the panel's still picture and its moving part over it, and repaints only when
// what it shows changed. A control follows its parameter when the window's timer asks (sync, 15 times a second), so
// an automated knob does not wake the window more often than that.
#pragma once

#include "art.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>

namespace lyserginum::ui
{
    // What the parts need from the window
    class Panel
    {
    public:
        virtual ~Panel() = default;
        virtual void paintBehind (juce::Graphics&, juce::Component&) = 0;   // the still picture under a component
        virtual const Art& art() const = 0;
        virtual void touched (int param) = 0;                               // the hand moved this control
    };

    class PartComponent : public juce::Component
    {
    public:
        PartComponent (Panel& p, const Part& part) : panel (p), info (part)
        {
            setOpaque (true);
            setRepaintsOnMouseActivity (false);
        }

        const Part& part() const { return info; }

    protected:
        Panel& panel;
        const Part info;
    };

    // A knob, a lever or RUN: what stands on a parameter
    class ParamControl : public PartComponent
    {
    public:
        ParamControl (Panel& panel, juce::AudioProcessorValueTreeState& state, const Part& part);

        void sync();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    private:
        bool isKnob() const { return info.kind == Kind::BigKnob || info.kind == Kind::Knob; }
        int position() const;                       // a lever's or the button's position
        void setPosition (int position);
        void setNormalised (float value);

        juce::RangedAudioParameter* parameter = nullptr;
        float shown = -1.0f, dragStart = 0.0f;
        bool dragging = false, turning = false;
    };

    // A button or a key
    class PushButton : public PartComponent
    {
    public:
        PushButton (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        // onClick: it went down; onRelease: it came up. A right click holds it down until it is clicked again, so
        // that two switches can be held together as on the instrument.
        std::function<void()> onClick, onRelease;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        bool down = false, latched = false;
    };

    class LampLight : public PartComponent
    {
    public:
        LampLight (Panel& panel, const Part& part) : PartComponent (panel, part) { setInterceptsMouseClicks (false, false); }

        void set (bool on);
        void paint (juce::Graphics&) override;

    private:
        bool lit = false;
    };

    // One of the sixteen steps: a click chooses it
    class StepButton : public PartComponent
    {
    public:
        StepButton (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        void set (int state, bool beyond);
        std::function<void()> onClick;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        int shownState = 0;
        bool shownBeyond = false;
    };

    // A window with a number in it, changed by dragging or the wheel: the pattern's length
    class NumberWindow : public PartComponent
    {
    public:
        NumberWindow (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        void set (int value);
        std::function<void (int)> onChange;         // the new value asked for
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    private:
        int shown = -1, dragStart = 0;
    };

    class Display : public PartComponent
    {
    public:
        Display (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        void setLines (const juce::String& upper, const juce::String& lower);
        std::function<void()> onClick;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        juce::String upperLine, lowerLine;
    };
}
