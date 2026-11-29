// Lyserginum: the colours of the ARP tab and of the strip that switches the tabs: the instrument's dark lower plate,
// pale lettering, the lamps' red for what is on.
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace lyserginum::ui::tab
{
    const juce::Colour kStrip (0xff141518), kPlate (0xff25272b), kCell (0xff131518), kText (0xffe9ebef),
                       kValue (0xffc9ced6), kActive (0xffd8362c);
}
