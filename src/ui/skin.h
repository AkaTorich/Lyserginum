// Acidum: a look made of pictures. A skin is a folder in Documents\Acidum\Skins with a skin.xml and PNG files.
// It is modular: the window is a list of parts (layout.h), and the skin may give every part, by its name, a place
// of its own, a size, pictures of its own, or hide it. So a skin can keep the built-in arrangement and only redraw
// it, or lay the whole instrument out anew. Draw the pictures in any program (or have them drawn), put them in the
// folder, choose the skin in the display's menu. "Export Skin" there writes the built-in look as such a folder,
// with every part listed, to start from. While a skin is on, the window reads its folder again whenever a file in
// it changes.
//
// skin.xml:
//   <skin name="My skin" width="1300" height="636">      the panel's size in the skin's own units; every place
//                                                         below is in these units, pictures may be larger
//     <panel image="panel.png"/>                          the panel without its moving parts
//   Pictures for a kind of part (each may be left out: the built-in drawing is used):
//     <knob image="knob.png" frames="1"/>                 the six knobs. frames="1": one picture, pointing straight
//                                                         up, turned by the program; more: a strip of frames, top
//                                                         to bottom, from the knob's left end to its right end
//     <bigknob image="knob_big.png"/>                     TEMPO and VOLUME
//     <modknob image="knob_mod.png"/>                     the additions' knobs
//     <lever positions="2" image="lever2.png"/>           a strip of frames, top to bottom, one for each position,
//     <lever positions="3" image="lever3.png"/>           the first frame being the lowest position
//     <button up="button_up.png" down="button_down.png"/> the buttons; the program draws an arrow over the four
//                                                         of the memory
//     <whitekey up=".." down=".."/>  <blackkey up=".." down=".."/>     the keys
//     <lamp off="lamp_off.png" on="lamp_on.png"/>
//     <step off=".." on=".." run=".."/>                   a step: plain, chosen, sounding; the program writes its number
//     <display ground="#150606" ink="#ff3b30"/>           the display's and the LENGTH window's colours
//   Any part, by its name (the names: Export Skin lists them all):
//     <part id="cutoff" x= y= w= h=                       its centre and size
//           sweep="300"                                   a knob's turn, degrees
//           image="" frames=""                            a knob's or lever's own picture
//           up="" down=""                                 a button's or key's own pictures
//           off="" on="" run=""                           a lamp's or step's own pictures
//           hidden="1"/>                                  the part is not shown
//   </skin>
// Anything left out keeps the built-in look's place or drawing.
#pragma once

#include "layout.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>

namespace acidum::ui
{
    class Art;

    struct Picture
    {
        juce::Image image;
        int frames = 1;

        bool valid() const { return image.isValid(); }
    };

    // What a skin says about one part
    struct PartLook
    {
        bool placed = false, hidden = false, hasSweep = false;
        Place place;
        float sweep = kSweepDegrees;
        Picture image;                              // a knob, a lever
        juce::Image first, second, third;           // up, down; off, on, run
    };

    struct Skin
    {
        juce::String name;
        juce::File folder;
        float width = (float) kWidth, height = (float) kHeight;

        juce::Image panel;
        Picture knob, bigKnob, modKnob, lever2, lever3;
        juce::Image buttonUp, buttonDown, whiteUp, whiteDown, blackUp, blackDown, lampOff, lampOn, stepOff, stepOn, stepRun;
        juce::Colour displayGround { 0xff150606 }, displayInk { 0xffff3b30 };
        std::map<juce::String, PartLook> looks;     // by a part's name

        const PartLook* lookOf (const Part& part) const;
        // The picture a knob or lever is drawn with (null: the built-in drawing)
        const Picture* pictureFor (const Part& part) const;

        // Reads a skin folder; null when it has no readable skin.xml
        static std::unique_ptr<Skin> load (const juce::File& folder);

        static juce::File skinsFolder();            // Documents\Acidum\Skins
        static juce::StringArray available();       // the folders there that hold a skin.xml
        // Changes when a file of the skin is written again: the window then reads the skin anew
        static juce::int64 stampOf (const juce::File& folder);
    };

    // Writes the built-in look as a skin folder: every picture and a skin.xml with every part
    bool exportSkin (const juce::File& folder);
}
