// Acidum: where the panel's knobs and switches stand, as the circuit model reads them. Knobs are 0 ... 1 of their
// rotation.
#pragma once

namespace acidum
{
    struct Settings
    {
        // the instrument's own panel
        double tune = 0.5, cutoff = 0.5, resonance = 0.5, envMod = 0.5, decay = 0.5, accent = 0.5, volume = 0.75;
        bool square = false;

        // the additions (mod:: in calibration.h); these values are the stock circuit
        double overdrive = 0.25;        // mod::kOverdriveStock
        double accentDecay = 0.0;
        double softAttack = 0.0;
        double ampDecay = 0.5;
        double slideTime = 0.0;
        double tracking = 0.0;
        double filterFm = 0.0;
        int sweepSpeed = 1;             // 0 fast, 1 normal, 2 slow
        bool accentSweep = true;
        bool hiResonance = false;
        int muffler = 0;                // 0 off, 1 soft, 2 hard
        bool wide = false;
    };
}
