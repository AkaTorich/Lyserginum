// Lyserginum: the panel as a list of parts. Everything the window shows over its still picture is a part: a knob, a
// lever, a button, a key, a lamp, a step, the display. A part has a name, a kind, a place, and what it stands on
// (a parameter) or does (an action) or shows (a light). The window is built from this list alone, and a skin may
// move, resize, redraw or hide any part by its name (skin.h), so any arrangement is possible.
// The built-in arrangement follows the instrument: WAVEFORM and six knobs along the top, TEMPO at the left and
// VOLUME at the right of the middle, the additions between them as the well known modification places its own,
// and at the bottom the keys with their lamps, the step's buttons, BACK and NEXT.
// Places are in the panel's own units; the window scales them.
#pragma once

#include "plugin/parameters.h"

#include <juce_graphics/juce_graphics.h>

#include <vector>

namespace lyserginum::ui
{
    constexpr int kWidth = 1300, kHeight = 636;
    constexpr int kTabStrip = 24;                   // the strip over the panel that switches SYNTH and ARP
    constexpr float kSweepDegrees = 300.0f;         // a knob's turn from end to end

    using Place = juce::Rectangle<float>;

    // Selector: a rotary switch of several positions (MODE, TRACK / PATT. GROUP)
    enum class Kind { BigKnob, Knob, Lever, Toggle, Button, WhiteKey, BlackKey, Lamp, Step, Number, Display, Selector };

    // What a button does
    enum Action
    {
        kNoAction, kPresetPrevious, kPresetNext, kPatternPrevious, kPatternNext, kClearPattern, kBack, kNext,
        kStepDown, kStepUp, kStepAccent, kStepSlide, kStepNote, kStepTie, kStepRest, kKey, kSelectStep,
        kPitchMode, kFunction, kTimeMode
    };

    // What a lamp shows
    enum Light
    {
        kNoLight, kGateLight, kAccentLight, kSlideLight, kRunLight, kKeyLight, kDownLight, kUpLight, kStepAccentLight,
        kStepSlideLight, kNoteLight, kTieLight, kRestLight, kPitchModeLight, kNormalModeLight, kTimeModeLight
    };

    struct Part
    {
        juce::String id;                            // its name in skin.xml
        Kind kind = Kind::Button;
        Place place;
        int param = -1;                             // a knob, a lever, RUN: the parameter
        int action = kNoAction;                     // a button, a key, a step
        int light = kNoLight;                       // a lamp
        int index = 0;                              // which key (0 ... 12) or step (0 ... 15)
        juce::String label;                         // the built-in look's lettering beside it
        int sign = 0;                               // a button's sign: -1 an arrow back, +1 an arrow on
    };

    const std::vector<Part>& parts();
    const Part* partFor (const juce::String& id);
    int positionsOf (const Part& part);             // a lever's positions

    const char* noteName (int note);                // 0 ... 12

    // The built-in look's plates, for its drawing
    const Place kLogo (52.0f, 78.0f, 250.0f, 40.0f);
    const Place kLower (18.0f, 332.0f, 1264.0f, 290.0f);
}
