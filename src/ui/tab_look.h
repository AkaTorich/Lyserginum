// Lyserginum: the colours of the ARP tab and of the strip that switches the tabs: the instrument's dark lower plate,
// pale lettering, the lamps' red for what is on.
#pragma once

#include "arpeggiator/arp_host.h"
#include "presetmenu/preset_host.h"

namespace lyserginum::ui::tab
{
    const juce::Colour kStrip (0xff141518), kPlate (0xff25272b), kCell (0xff131518), kText (0xffe9ebef),
                       kValue (0xffc9ced6), kActive (0xffd8362c);

    // the same colours as the libraries' tabs take them
    inline arpeggiator::TabColours arpColours()     { return { kStrip, kPlate, kCell, kText, kValue, kActive }; }
    inline presetmenu::TabColours presetColours()   { return { kStrip, kPlate, kCell, kText, kValue, kActive }; }
}
