// Acidum: the two linear networks of coupling capacitors around the filter's core. They are what gives the
// instrument its loss of bass and the low hump of its resonance, so they are kept whole.
#pragma once

#include "circuit_math.h"

namespace acidum
{
    // Around the RESONANCE pot: C14, C15, C21, C20 with VR4a, R67, Q18's input, R121, R122, R124, and Q18's base
    // bias (R99 to C22 || R66). Input: Q19's emitter. Outputs: [0] Q18's base, [1] the VCA's input.
    // States: the voltages of C14, C15, C21, C20, C22.
    Network tapNetwork (double resonance, double r97);

    // Q12's two bases: the oscillator through R62 and C17, the feedback from Q18's emitter through C23 and R97, both
    // returning through R70 and R98 to the bias node (C16 || R68). Inputs: [0] the oscillator, [1] Q18's emitter.
    // Output: Q12's differential input. States: the voltages of C17, C16, C23.
    Network inputNetwork (double r62, double r97);
}
