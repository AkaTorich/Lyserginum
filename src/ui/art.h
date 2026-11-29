// Lyserginum: how the window is drawn. The built-in look is drawn here after the instrument: a brushed silver plate
// with black lettering, silver knobs, a dark lower plate with the keys and red lamps. When a skin is set, its
// pictures and places are used instead, part by part (skin.h). The panel without its moving parts is one still
// picture; the moving parts are drawn over pieces of it.
#pragma once

#include "skin.h"

namespace lyserginum::ui
{
    class Art
    {
    public:
        Art();

        void setSkin (const Skin* skin)             { current = skin; }
        const Skin* skin() const                    { return current; }

        juce::Font panelFont (float height) const;      // the lettering
        juce::Font displayFont (float height) const;    // the display's segment letters

        // The panel's size and a part's place on it, in units: the skin's, or the built-in look's
        float width() const                         { return current != nullptr ? current->width : (float) kWidth; }
        float height() const                        { return current != nullptr ? current->height : (float) kHeight; }
        Place place (const Part& part) const;
        bool hidden (const Part& part) const;
        float sweep (const Part& part) const;
        static float selectorSweep (const Part& part);  // a selector's turn from its first position to its last

        // The panel without its moving parts, `pixels` to a unit
        juce::Image backdrop (float pixels) const;

        // The moving parts, drawn into `bounds` (in the graphics' own coordinates)
        void drawKnob (juce::Graphics&, Place bounds, const Part&, float position) const;       // position 0 ... 1
        void drawLever (juce::Graphics&, Place bounds, const Part&, int position) const;
        void drawButton (juce::Graphics&, Place bounds, const Part&, bool down) const;
        void drawLamp (juce::Graphics&, Place bounds, const Part&, bool on) const;
        enum StepState { kStepPlain, kStepChosen, kStepSounding };
        void drawStep (juce::Graphics&, Place bounds, const Part&, int state, bool beyond) const;
        void drawNumber (juce::Graphics&, Place bounds, const Part&, const juce::String& text) const;
        void drawDisplay (juce::Graphics&, Place bounds, const juce::String& upper, const juce::String& lower) const;

    private:
        void drawPlate (juce::Graphics&) const;         // in units

        const Skin* current = nullptr;
        juce::Typeface::Ptr panelFace, displayFace;
    };
}
