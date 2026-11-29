// Lyserginum: where the panel's knobs and the waveform switch stand, as the circuit model reads them. Knobs are 0 ... 1
// of their rotation.
#pragma once

namespace lyserginum
{
    struct Settings
    {
        double tune = 0.5, cutoff = 0.5, resonance = 0.5, envMod = 0.5, decay = 0.5, accent = 0.5, volume = 0.75;
        bool square = false;
    };
}
